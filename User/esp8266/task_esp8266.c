/**
  ******************************************************************************
  * @file    task_esp8266.c
  * @brief   ESP8266 数据上报/命令接收任务
 * @note    USART3 与板载 ESP8266 通信（ESP 端运行 Arduino MQTT 固件）：
 *            上行：每 2 秒发一帧 "D,<temp>,<humi>,<steps>\r\n"
 *            下行：ESP 收到云端命令后发帧 "C,<1-4>\r\n"，本任务解析后
 *                  置位/清除事件组，控制 LED / 蜂鸣器；
 *                  调试日志帧 "L,<text>\r\n" 转发到 USART1，显示为 "ESP: <text>"
 *                  （WiFi/MQTT 连接状态、云端命令）
 *          使用行缓冲解析，必须整行匹配 "C," 才执行命令，避免日志数字误触发。
 ******************************************************************************
 */

#include "task_esp8266.h"
#include "rtos_common.h"
#include "bsp_esp8266.h"
#include "FreeRTOS.h"
#include "task.h"

#define ESP8266_SEND_PERIOD_MS  2000UL
#define ESP8266_LINE_MAX        96          /* 单行接收缓冲（含 '\0'） */

static char    s_lineBuf[ESP8266_LINE_MAX];
static uint8_t s_lineLen = 0;
static char    s_logOut[ESP8266_LINE_MAX + 8];   /* "ESP: " + 内容 + "\r\n" */

/**
 * @brief  向 buf 追加无符号十进制数，返回新的写入位置
 */
static uint8_t ESP8266_AppendU32(char *buf, uint8_t pos, uint32_t val)
{
    char tmp[10];
    uint8_t n = 0;

    if (val == 0)
    {
        tmp[n++] = '0';
    }
    else
    {
        while (val > 0)
        {
            tmp[n++] = (char)('0' + (val % 10));
            val /= 10;
        }
    }
    while (n > 0)
    {
        buf[pos++] = tmp[--n];
    }
    return pos;
}

/**
 * @brief  发一帧温湿度+步数给 ESP8266（DHT11 数据无效时不发）
 */
static void ESP8266_SendDataFrame(void)
{
    char     buf[32];
    uint8_t  n = 0;
    uint8_t  temp;
    uint8_t  humi;
    uint32_t steps;

    if (!g_dht11Data.valid)
    {
        return;
    }
    temp  = g_dht11Data.temp;
    humi  = g_dht11Data.humi;
    steps = g_stepCount;

    buf[n++] = 'D';
    buf[n++] = ',';
    n = ESP8266_AppendU32(buf, n, temp);
    buf[n++] = ',';
    n = ESP8266_AppendU32(buf, n, humi);
    buf[n++] = ',';
    n = ESP8266_AppendU32(buf, n, steps);
    buf[n++] = '\r';
    buf[n++] = '\n';

    ESP8266_SendData(buf, n);
}

/**
 * @brief  执行云端下发的命令（语义与本地串口命令一致）
 */
static void ESP8266_HandleCmd(char cmd)
{
    switch (cmd)
    {
        case '1': xEventGroupSetBits(g_events, EVT_LED_RUN);     break;
        case '2': xEventGroupClearBits(g_events, EVT_LED_RUN);   break;
        case '3': xEventGroupSetBits(g_events, EVT_BEEP_RUN);    break;
        case '4': xEventGroupClearBits(g_events, EVT_BEEP_RUN);  break;
        default:  return;
    }

    RTOS_UART_SendString("ESP CMD:");
    RTOS_UART_SendByte(cmd);
    RTOS_UART_SendString("\r\n");
}

/**
 * @brief  把 ESP8266 日志帧内容转发到 USART1，格式 "ESP: <text>\r\n"
 */
static void ESP8266_ForwardLog(const char *text)
{
    const char *prefix = "ESP: ";
    uint8_t     n = 0;

    while (*prefix != '\0')
    {
        s_logOut[n++] = *prefix++;
    }
    while ((*text != '\0') && (n < (sizeof(s_logOut) - 3)))
    {
        s_logOut[n++] = *text++;
    }
    s_logOut[n++] = '\r';
    s_logOut[n++] = '\n';
    s_logOut[n]   = '\0';

    RTOS_UART_SendString(s_logOut);
}

/**
 * @brief  处理 ESP8266 发来的一整行：C,<1-4> 为命令，L,<text> 为调试日志
 */
static void ESP8266_HandleLine(const char *line)
{
    if ((line[0] == 'C') && (line[1] == ',') &&
        (line[2] >= '1') && (line[2] <= '4') && (line[3] == '\0'))
    {
        ESP8266_HandleCmd(line[2]);
    }
    else if ((line[0] == 'L') && (line[1] == ','))
    {
        ESP8266_ForwardLog(line + 2);
    }
}

void Task_ESP8266(void *pvParameters)
{
    char     ch;
    TickType_t lastSend;

    (void)pvParameters;

    s_lineLen = 0;

    /* 复位板载 ESP8266，等待其 Arduino 固件启动 */
    ESP8266_HardReset();
    vTaskDelay(pdMS_TO_TICKS(1000));

    /* 清掉模组启动阶段的乱码，避免误触发命令 */
    while (ESP8266_GetRxByte(&ch))
    {
    }

    RTOS_UART_SendString("ESP8266 Task Start\r\n");

    lastSend = xTaskGetTickCount();

    for (;;)
    {
        /* 按行接收 ESP 发来的命令帧/日志帧 */
        while (ESP8266_GetRxByte(&ch))
        {
            if ((ch == '\r') || (ch == '\n'))
            {
                if (s_lineLen > 0)
                {
                    s_lineBuf[s_lineLen] = '\0';
                    ESP8266_HandleLine(s_lineBuf);
                    s_lineLen = 0;
                }
            }
            else if (s_lineLen < (ESP8266_LINE_MAX - 1))
            {
                s_lineBuf[s_lineLen++] = ch;
            }
            else
            {
                s_lineLen = 0;   /* 超长行丢弃，等下一个换行重新同步 */
            }
        }

        /* 每 2 秒发送一帧温湿度+步数 */
        if ((xTaskGetTickCount() - lastSend) >= pdMS_TO_TICKS(ESP8266_SEND_PERIOD_MS))
        {
            lastSend = xTaskGetTickCount();
            ESP8266_SendDataFrame();
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
