/**
  ******************************************************************************
  * @file    task_esp8266.c
  * @brief   板载 ESP8266（AT 直连模式）MQTT 任务
  * @note    不拆跳帽、不烧录 ESP8266：STM32 通过 USART3 直接驱动模组出厂 AT 固件，
  *          AT 透传 TCP 后由本任务实现最小 MQTT 客户端：
  *            - 连 2.4GHz WiFi -> 连 broker.emqx.io:1883 -> MQTT CONNECT（带 LWT）
  *            - 每 2s 上报 {"temp":..,"humi":..,"steps":..} 到 .../data
  *            - 订阅 .../cmd，收到 1/2/3/4 控制 LED/蜂鸣器并回 .../ack
  *            - 每 20s 发 PINGREQ，8s 无 PINGRESP 自动复位 ESP 重连
  *          WiFi 名称/密码在 User/esp8266/wifi_config.h（已 gitignore）。
  ******************************************************************************
  */

#include "task_esp8266.h"
#include "rtos_common.h"
#include "bsp_esp8266.h"
#include "esp_at.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <string.h>

/* 本机 WiFi 配置：读同目录 wifi_config.h（已 gitignore，不提交 GitHub）
 * ARMCC5 不支持 __has_include，因此走 #else 分支直接包含；
 * 克隆仓库后需复制 wifi_config.h.example 为 wifi_config.h 再编译。 */
#if defined(__has_include)
#if __has_include("wifi_config.h")
#include "wifi_config.h"
#endif
#else
#include "wifi_config.h"
#endif
#ifndef ESP_WIFI_SSID
#define ESP_WIFI_SSID       "YOUR_WIFI_SSID"
#endif
#ifndef ESP_WIFI_PASSWORD
#define ESP_WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"
#endif

/* MQTT 参数 */
#define MQTT_HOST               "broker.emqx.io"
#define MQTT_PORT               1883U
#define MQTT_DEVICE_ID          "bracelet01"
#define MQTT_KEEPALIVE_S        40U

/* 任务节奏 */
#define DATA_PERIOD_MS          2000U
#define PING_PERIOD_MS          20000U
#define PING_TIMEOUT_MS         8000U
#define CONNACK_TIMEOUT_MS      5000U
#define RETRY_DELAY_MS          3000U

#define MQTT_RX_BUF_SIZE        256
#define MQTT_TX_BUF_SIZE        384

/* 主题与客户端 ID */
static char s_topicData[48];
static char s_topicCmd[48];
static char s_topicStatus[48];
static char s_topicAck[48];
static char s_clientId[40];

/* 收发缓冲 */
static uint8_t  s_txPkt[MQTT_TX_BUF_SIZE];
static uint8_t  s_body[MQTT_TX_BUF_SIZE];
static uint8_t  s_rxBuf[MQTT_RX_BUF_SIZE];
static uint16_t s_rxLen = 0;

/* MQTT 会话状态 */
static uint8_t s_connackGot = 0;
static uint8_t s_connackRc  = 0xFF;
static uint8_t s_pingResp   = 0;

/* ==================== MQTT 报文封装 ==================== */

static uint16_t Mqtt_AppendRaw(uint8_t *dst, uint16_t pos, const void *src, uint16_t len)
{
    memcpy(dst + pos, src, len);
    return (uint16_t)(pos + len);
}

static uint16_t Mqtt_AppendStr(uint8_t *dst, uint16_t pos, const char *s)
{
    uint16_t len = (uint16_t)strlen(s);

    dst[pos++] = (uint8_t)(len >> 8);
    dst[pos++] = (uint8_t)(len & 0xFF);
    memcpy(dst + pos, s, len);
    return (uint16_t)(pos + len);
}

/* 加固定头与剩余长度到 out，返回整包长度 */
static uint16_t Mqtt_Wrap(uint8_t header, const uint8_t *body, uint16_t bodyLen, uint8_t *out)
{
    uint16_t i = 0;
    uint32_t len = bodyLen;

    out[i++] = header;
    do
    {
        uint8_t b = (uint8_t)(len % 128);
        len /= 128;
        if (len > 0)
        {
            b |= 0x80;
        }
        out[i++] = b;
    } while (len > 0);

    memcpy(out + i, body, bodyLen);
    return (uint16_t)(i + bodyLen);
}

static void Mqtt_SendPublish(const char *topic, const char *payload, uint8_t retain)
{
    uint16_t n = 0;
    uint16_t total;

    n = Mqtt_AppendStr(s_body, n, topic);
    n = Mqtt_AppendRaw(s_body, n, payload, (uint16_t)strlen(payload));
    total = Mqtt_Wrap((uint8_t)(0x30 | (retain ? 0x01 : 0x00)), s_body, n, s_txPkt);
    ESP8266_SendData((const char *)s_txPkt, total);
}

static uint16_t Mqtt_BuildConnect(void)
{
    uint16_t n = 0;

    n = Mqtt_AppendStr(s_body, n, "MQTT");   /* 协议名 */
    s_body[n++] = 0x04;                       /* 协议级别 4 */
    s_body[n++] = 0x26;                       /* will retain + will flag + clean session */
    s_body[n++] = (uint8_t)(MQTT_KEEPALIVE_S >> 8);
    s_body[n++] = (uint8_t)(MQTT_KEEPALIVE_S & 0xFF);
    n = Mqtt_AppendStr(s_body, n, s_clientId);
    n = Mqtt_AppendStr(s_body, n, s_topicStatus);
    n = Mqtt_AppendStr(s_body, n, "offline");
    return Mqtt_Wrap(0x10, s_body, n, s_txPkt);
}

static uint16_t Mqtt_BuildSubscribe(void)
{
    uint16_t n = 0;

    s_body[n++] = 0x00;
    s_body[n++] = 0x01;                       /* packet id */
    n = Mqtt_AppendStr(s_body, n, s_topicCmd);
    s_body[n++] = 0x00;                       /* QoS 0 */
    return Mqtt_Wrap(0x82, s_body, n, s_txPkt);
}

/* ==================== 命令处理 ==================== */

static void ESP8266_HandleCmd(char cmd)
{
    const char *action;
    char        json[96];

    switch (cmd)
    {
        case '1': xEventGroupSetBits(g_events, EVT_LED_RUN);     action = "LED cycle on"; break;
        case '2': xEventGroupClearBits(g_events, EVT_LED_RUN);   action = "LED off";      break;
        case '3': xEventGroupSetBits(g_events, EVT_BEEP_RUN);    action = "Buzzer on";    break;
        case '4': xEventGroupClearBits(g_events, EVT_BEEP_RUN);  action = "Buzzer off";   break;
        default:  return;
    }

    RTOS_UART_SendString("ESP CMD:");
    RTOS_UART_SendByte(cmd);
    RTOS_UART_SendString("\r\n");

    sprintf(json, "{\"cmd\":\"%c\",\"action\":\"%s\"}", cmd, action);
    Mqtt_SendPublish(s_topicAck, json, 0);
}

static void Mqtt_HandlePublish(const uint8_t *body, uint16_t len)
{
    uint16_t tlen;
    uint16_t plen;
    const uint8_t *payload;
    uint16_t i;

    if (len < 2)
    {
        return;
    }
    tlen = (uint16_t)(((uint16_t)body[0] << 8) | body[1]);
    if ((uint16_t)(2 + tlen) > len)
    {
        return;
    }
    payload = body + 2 + tlen;
    plen = (uint16_t)(len - 2 - tlen);

    if ((tlen == strlen(s_topicCmd)) && (memcmp(body + 2, s_topicCmd, tlen) == 0))
    {
        for (i = 0; i < plen; i++)
        {
            if ((payload[i] >= '1') && (payload[i] <= '4'))
            {
                ESP8266_HandleCmd((char)payload[i]);
            }
        }
    }
}

static void Mqtt_Dispatch(uint8_t header, const uint8_t *body, uint16_t len)
{
    switch (header & 0xF0)
    {
        case 0x20:   /* CONNACK */
            if (len >= 2)
            {
                s_connackRc  = body[1];
                s_connackGot = 1;
            }
            break;
        case 0x30:   /* PUBLISH */
            Mqtt_HandlePublish(body, len);
            break;
        case 0xD0:   /* PINGRESP */
            s_pingResp = 1;
            break;
        default:
            break;
    }
}

/* 从接收缓冲中解析完整 MQTT 包（支持分包/粘包） */
static void Mqtt_ProcessRx(void)
{
    for (;;)
    {
        uint8_t  header;
        uint32_t rem = 0;
        uint32_t mult = 1;
        uint16_t idx = 1;
        uint16_t total;
        uint8_t  gotLen = 0;

        if (s_rxLen < 2)
        {
            return;
        }

        header = s_rxBuf[0];
        switch (header & 0xF0)
        {
            case 0x20: case 0x30: case 0x40: case 0x90: case 0xD0:
                break;
            default:
                /* 非 MQTT 字节（例如模组提示文本）逐字节丢弃 */
                {
                    uint16_t remain = (uint16_t)(s_rxLen - 1);
                    memmove(s_rxBuf, s_rxBuf + 1, remain);
                    s_rxLen = remain;
                }
                continue;
        }

        while ((idx < s_rxLen) && (idx <= 4))
        {
            uint8_t b = s_rxBuf[idx++];
            rem += (uint32_t)(b & 0x7F) * mult;
            if ((b & 0x80) == 0)
            {
                gotLen = 1;
                break;
            }
            mult *= 128;
        }
        if (!gotLen)
        {
            if (s_rxLen > 5)
            {
                uint16_t remain = (uint16_t)(s_rxLen - 1);
                memmove(s_rxBuf, s_rxBuf + 1, remain);
                s_rxLen = remain;
                continue;
            }
            return;
        }
        if ((uint32_t)idx + rem > sizeof(s_rxBuf))
        {
            uint16_t remain = (uint16_t)(s_rxLen - 1);
            memmove(s_rxBuf, s_rxBuf + 1, remain);
            s_rxLen = remain;
            continue;
        }
        total = (uint16_t)(idx + rem);
        if (s_rxLen < total)
        {
            return;   /* 等待后续字节 */
        }

        Mqtt_Dispatch(header, s_rxBuf + idx, (uint16_t)rem);
        {
            uint16_t remain = (uint16_t)(s_rxLen - total);
            memmove(s_rxBuf, s_rxBuf + total, remain);
            s_rxLen = remain;
        }
    }
}

static void Mqtt_RxPump(void)
{
    char ch;

    while (ESP8266_GetRxByte(&ch))
    {
        if (s_rxLen < sizeof(s_rxBuf))
        {
            s_rxBuf[s_rxLen++] = (uint8_t)ch;
        }
        else
        {
            s_rxLen = 0;   /* 缓冲满仍未成包：清空重同步 */
        }
    }
    Mqtt_ProcessRx();
}

/* ==================== 会话流程 ==================== */

static void ESP8266_InitTopics(void)
{
    sprintf(s_topicData,   "smartband/%s/data",   MQTT_DEVICE_ID);
    sprintf(s_topicCmd,    "smartband/%s/cmd",    MQTT_DEVICE_ID);
    sprintf(s_topicStatus, "smartband/%s/status", MQTT_DEVICE_ID);
    sprintf(s_topicAck,    "smartband/%s/ack",    MQTT_DEVICE_ID);
    sprintf(s_clientId,    "smartband-stm32-%s",  MQTT_DEVICE_ID);
}

static uint8_t Mqtt_ConnectBroker(void)
{
    TickType_t start;
    uint16_t   len;

    s_rxLen      = 0;
    s_connackGot = 0;
    s_connackRc  = 0xFF;
    s_pingResp   = 0;

    len = Mqtt_BuildConnect();
    ESP8266_SendData((const char *)s_txPkt, len);

    start = xTaskGetTickCount();
    while ((xTaskGetTickCount() - start) < pdMS_TO_TICKS(CONNACK_TIMEOUT_MS))
    {
        Mqtt_RxPump();
        if (s_connackGot)
        {
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    if (!s_connackGot || (s_connackRc != 0))
    {
        return 0;
    }

    /* 在线状态（retain）+ 订阅命令主题 */
    Mqtt_SendPublish(s_topicStatus, "online", 1);
    len = Mqtt_BuildSubscribe();
    ESP8266_SendData((const char *)s_txPkt, len);
    return 1;
}

static void ESP8266_PublishData(void)
{
    char json[80];

    if (!g_dht11Data.valid)
    {
        return;
    }
    sprintf(json, "{\"temp\":%u,\"humi\":%u,\"steps\":%lu}",
            (unsigned int)g_dht11Data.temp,
            (unsigned int)g_dht11Data.humi,
            (unsigned long)g_stepCount);
    Mqtt_SendPublish(s_topicData, json, 0);
}

void Task_ESP8266(void *pvParameters)
{
    int8_t rc;

    (void)pvParameters;

    ESP8266_InitTopics();

    for (;;)
    {
        rc = ESP_AT_Start(ESP_WIFI_SSID, ESP_WIFI_PASSWORD, MQTT_HOST, MQTT_PORT);
        if (rc == 0)
        {
            if (Mqtt_ConnectBroker())
            {
                TickType_t lastData;
                TickType_t lastPing;
                TickType_t pingSent = 0;
                uint8_t    pingWaiting = 0;

                s_rxLen = 0;
                RTOS_UART_SendString("ESP: [MQTT] connected broker.emqx.io:1883\r\n");

                lastData = xTaskGetTickCount();
                lastPing = lastData;

                for (;;)
                {
                    TickType_t now;

                    Mqtt_RxPump();
                    now = xTaskGetTickCount();

                    if ((now - lastData) >= pdMS_TO_TICKS(DATA_PERIOD_MS))
                    {
                        lastData = now;
                        ESP8266_PublishData();
                    }

                    if ((now - lastPing) >= pdMS_TO_TICKS(PING_PERIOD_MS))
                    {
                        lastPing = now;
                        s_pingResp = 0;
                        s_txPkt[0] = 0xC0;
                        s_txPkt[1] = 0x00;
                        ESP8266_SendData((const char *)s_txPkt, 2);
                        pingSent = now;
                        pingWaiting = 1;
                    }

                    if (pingWaiting)
                    {
                        if (s_pingResp)
                        {
                            pingWaiting = 0;
                        }
                        else if ((now - pingSent) >= pdMS_TO_TICKS(PING_TIMEOUT_MS))
                        {
                            RTOS_UART_SendString("ESP: [MQTT] ping timeout, reconnect\r\n");
                            break;
                        }
                    }

                    vTaskDelay(pdMS_TO_TICKS(10));
                }
            }
            else
            {
                RTOS_UART_SendString("ESP: [MQTT] CONNACK failed\r\n");
            }
        }
        else
        {
            switch (rc)
            {
                case -1: RTOS_UART_SendString("ESP: [AT] no response\r\n");      break;
                case -2: RTOS_UART_SendString("ESP: [AT] CWMODE failed\r\n");    break;
                case -3: RTOS_UART_SendString("ESP: [WiFi] join failed\r\n");    break;
                case -4: RTOS_UART_SendString("ESP: [AT] CIPMUX failed\r\n");    break;
                case -5: RTOS_UART_SendString("ESP: [AT] CIPMODE failed\r\n");   break;
                case -6: RTOS_UART_SendString("ESP: [TCP] connect failed\r\n");  break;
                case -7: RTOS_UART_SendString("ESP: [TCP] CIPSEND failed\r\n");  break;
                default: RTOS_UART_SendString("ESP: [NET] init failed\r\n");      break;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(RETRY_DELAY_MS));
    }
}
