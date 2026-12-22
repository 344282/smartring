/**
  ******************************************************************************
  * @file    esp_at.c
  * @brief   板载 ESP8266 出厂 AT 固件驱动（不拆跳帽、不烧录模组，直接 USART3 驱动）
  * @note    流程：硬复位 -> AT 探测 -> ATE0 关回显 -> AT+GMR 打印版本
  *                -> AT+CWMODE=1 -> AT+CWJAP -> AT+CIPMUX=0 -> AT+CIPMODE=1
  *                -> AT+CIPSTART -> AT+CIPSEND（进入透传）
  *          进入透传后 UART 上就是 MQTT TCP 原始字节流，由 task_esp8266.c 收发。
  ******************************************************************************
  */

#include "esp_at.h"
#include "bsp_esp8266.h"
#include "rtos_common.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <string.h>

#define ESP_AT_WIN_SIZE   32

static char s_cmd[128];
static char s_line[96];

/**
 * @brief  向 USART1 打印一行日志：ESP: <msg>\r\n
 */
static void ESP_AT_Log(const char *msg)
{
    RTOS_UART_SendString("ESP: ");
    RTOS_UART_SendString(msg);
    RTOS_UART_SendString("\r\n");
}

/**
 * @brief  等待 tokens 中任意一个字符串出现
 * @retval 命中的 token 下标；超时返回 -1
 */
static int8_t ESP_AT_WaitAny(const char *const *tokens, uint8_t count, uint32_t timeout_ms)
{
    char       win[ESP_AT_WIN_SIZE];
    uint8_t    wlen = 0;
    uint8_t    i;
    TickType_t start = xTaskGetTickCount();

    while ((xTaskGetTickCount() - start) < pdMS_TO_TICKS(timeout_ms))
    {
        char ch;

        while (ESP8266_GetRxByte(&ch))
        {
            if (wlen < ESP_AT_WIN_SIZE)
            {
                win[wlen++] = ch;
            }
            else
            {
                memmove(win, win + 1, ESP_AT_WIN_SIZE - 1);
                win[ESP_AT_WIN_SIZE - 1] = ch;
            }

            for (i = 0; i < count; i++)
            {
                uint16_t len = (uint16_t)strlen(tokens[i]);
                if ((wlen >= len) && (memcmp(win + wlen - len, tokens[i], len) == 0))
                {
                    return (int8_t)i;
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    return -1;
}

/**
 * @brief  发送一条 AT 指令并等待期望响应
 * @retval 命中的 token 下标；超时返回 -1
 */
static int8_t ESP_AT_Send(const char *cmd, const char *const *tokens, uint8_t count, uint32_t timeout_ms)
{
    ESP8266_RxClear();
    ESP8266_SendString(cmd);
    ESP8266_SendString("\r\n");
    return ESP_AT_WaitAny(tokens, count, timeout_ms);
}

/**
 * @brief  发送 AT+GMR 并把固件版本行打印到 USART1，便于确认 AT 固件版本
 */
static void ESP_AT_LogVersion(void)
{
    char       ch;
    uint8_t    n = 0;
    TickType_t start;

    ESP8266_RxClear();
    ESP8266_SendString("AT+GMR\r\n");
    start = xTaskGetTickCount();

    while ((xTaskGetTickCount() - start) < pdMS_TO_TICKS(800))
    {
        while (ESP8266_GetRxByte(&ch))
        {
            if (ch == '\r')
            {
                continue;
            }
            if (ch == '\n')
            {
                if (n > 0)
                {
                    s_line[n] = '\0';
                    if (strncmp(s_line, "AT", 2) != 0)
                    {
                        RTOS_UART_SendString("ESP: [AT] ");
                        RTOS_UART_SendString(s_line);
                        RTOS_UART_SendString("\r\n");
                    }
                    n = 0;
                }
            }
            else if (n < (sizeof(s_line) - 1))
            {
                s_line[n++] = ch;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

int8_t ESP_AT_Start(const char *ssid, const char *pwd, const char *host, uint16_t port)
{
    static const char *const tok_ok[]    = {"OK"};
    static const char *const tok_ok_err[] = {"OK", "ERROR", "FAIL"};
    static const char *const tok_join[]  = {"OK", "FAIL", "ERROR"};
    static const char *const tok_tcp[]   = {"OK", "ERROR", "FAIL", "CLOSED"};
    static const char *const tok_send[]  = {">", "ERROR", "FAIL", "link is not valid"};
    int8_t  rc;
    uint8_t i;

    /* 1. 硬复位模组并等待 AT 固件启动 */
    ESP8266_HardReset();
    vTaskDelay(pdMS_TO_TICKS(900));
    ESP8266_RxClear();

    /* 2. AT 探测（最多 4 次，兼容上电启动慢） */
    rc = -1;
    for (i = 0; i < 4; i++)
    {
        if (ESP_AT_Send("AT", tok_ok, 1, 1000) == 0)
        {
            rc = 0;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(150));
    }
    if (rc != 0)
    {
        return -1;
    }

    ESP_AT_Log("[AT] module responded");
    ESP_AT_LogVersion();
    (void)ESP_AT_Send("ATE0", tok_ok_err, 3, 1000);

    /* 3. Station 模式 */
    if (ESP_AT_Send("AT+CWMODE=1", tok_ok_err, 3, 2000) != 0)
    {
        return -2;
    }

    /* 4. 连接 2.4GHz WiFi / 热点 */
    ESP_AT_Log("[WiFi] connecting ...");
    sprintf(s_cmd, "AT+CWJAP=\"%s\",\"%s\"", ssid, pwd);
    rc = ESP_AT_Send(s_cmd, tok_join, 3, 20000);
    if (rc != 0)
    {
        return -3;
    }
    ESP_AT_Log("[WiFi] connected");

    /* 5. 单连接 + 透传模式 */
    if (ESP_AT_Send("AT+CIPMUX=0", tok_ok_err, 3, 2000) != 0)
    {
        return -4;
    }
    if (ESP_AT_Send("AT+CIPMODE=1", tok_ok_err, 3, 2000) != 0)
    {
        return -5;
    }

    /* 6. 连接 MQTT Broker 的 TCP 端口 */
    ESP_AT_Log("[TCP] connecting broker ...");
    sprintf(s_cmd, "AT+CIPSTART=\"TCP\",\"%s\",%u", host, (unsigned int)port);
    if (ESP_AT_Send(s_cmd, tok_tcp, 4, 15000) != 0)
    {
        return -6;
    }
    ESP_AT_Log("[TCP] connected");

    /* 7. CIPSEND 进入透传：收到 '>' 后 UART 即为 TCP 原始数据流 */
    if (ESP_AT_Send("AT+CIPSEND", tok_send, 4, 3000) != 0)
    {
        return -7;
    }
    return 0;
}
