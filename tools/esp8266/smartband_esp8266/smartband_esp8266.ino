/*
 * 智能手环 ESP8266 MQTT 固件（Arduino + PubSubClient）
 * 适配：野火指南者开发板 板载 ESP8266 模组（USART3：PB10/PB11）
 *
 * 功能：
 *   1. 连接 WiFi 与公网 MQTT Broker（broker.emqx.io:1883）
 *   2. 接收 STM32 每 2 秒发来的数据帧 "D,<temp>,<humi>,<steps>\r\n"
 *      -> 发布 JSON 到 smartband/<DEVICE_ID>/data
 *   3. 订阅 smartband/<DEVICE_ID>/cmd，收到 '1'/'2'/'3'/'4'
 *      -> 以 "C,<cmd>\r\n" 帧发给 STM32，并回发 ack 到 smartband/<DEVICE_ID>/ack
 *   4. 遗嘱消息（LWT）：掉线时 Broker 自动发布 status=offline
 *   5. 调试日志：以 "L,<text>\r\n" 帧发给 STM32，STM32 转发到 USART1 显示为
 *      "ESP: <text>"；涵盖 WiFi 连接/断开、MQTT 连接/断开、每 10 秒状态、
 *      云端命令。日志带 "L," 帧头，避免日志里的数字被 STM32 误当成控制命令。
 *
 * 使用前请修改下面第 2 节的 WiFi 名称和密码，然后按 README 烧录。
 */

#include <ESP8266WiFi.h>
#include <PubSubClient.h>

/* ==================== 1. 可配置参数 ==================== */
/* WiFi 配置放在同目录 wifi_config.h（已加入 .gitignore，密码不会提交到 GitHub）
 * 复制 wifi_config.h.example 为 wifi_config.h 并填入自己的 2.4GHz WiFi 名称/密码；
 * 若文件不存在则使用下面的占位符（连不上 WiFi，日志会提示 WARN）。 */
#if defined(__has_include)
#if __has_include("wifi_config.h")
#include "wifi_config.h"
#endif
#endif
#ifndef WIFI_SSID
#define WIFI_SSID       "YOUR_WIFI_SSID"
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"
#endif

#define MQTT_HOST       "broker.emqx.io"
#define MQTT_PORT       1883
#define DEVICE_ID       "bracelet01"         /* 看板默认订阅的设备 ID */

/* ==================== 2. 主题与全局对象 ==================== */
static char topicData[64];
static char topicCmd[64];
static char topicStatus[64];
static char topicAck[64];

WiFiClient   wifiClient;
PubSubClient mqtt(wifiClient);

/* 连接状态跟踪（只在状态变化/定时打印时输出日志，避免刷屏） */
static bool     s_wifiUp = false;
static bool     s_mqttUp = false;
static bool     s_mqttTried = false;
static uint32_t s_lastWifiTry = 0;
static uint32_t s_lastMqttTry = 0;
static uint32_t s_lastStat = 0;
static uint32_t s_lastFailLog = 0;

/* ==================== 3. 辅助函数 ==================== */

/* 串口调试日志：帧格式 "L,<text>\r\n"（STM32 会转发为 "ESP: <text>"） */
static void EspLog(const char *msg)
{
    char buf[128];

    snprintf(buf, sizeof(buf), "L,%s\r\n", msg);
    Serial.print(buf);
}

static const char *CmdAction(char c)
{
    switch (c)
    {
        case '1': return "LED 七色循环开";
        case '2': return "LED 灭";
        case '3': return "蜂鸣器开";
        case '4': return "蜂鸣器停";
        default:  return "";
    }
}

static void PublishAck(char c)
{
    char buf[96];
    if (!mqtt.connected()) return;
    snprintf(buf, sizeof(buf), "{\"cmd\":\"%c\",\"action\":\"%s\"}", c, CmdAction(c));
    mqtt.publish(topicAck, buf);
}

/* MQTT 收到云端命令：透传给 STM32（USART3），并回 ack */
static void MqttCallback(char *topic, byte *payload, unsigned int length)
{
    unsigned int i;
    char c;
    char logBuf[48];

    (void)topic;
    for (i = 0; i < length; i++)
    {
        c = (char)payload[i];
        if ((c >= '1') && (c <= '4'))
        {
            /* 必须带 "C," 帧头：日志里的数字不会被 STM32 误判为命令 */
            Serial.print("C,");
            Serial.print(c);
            Serial.print("\r\n");
            PublishAck(c);
            snprintf(logBuf, sizeof(logBuf), "[CMD] cloud -> STM32 : %c", c);
            EspLog(logBuf);
        }
    }
}

/* 连接 MQTT（带遗嘱消息 LWT + 在线状态 + 订阅命令主题） */
static bool ConnectMqtt(void)
{
    char clientId[40];
    String mac = WiFi.macAddress();

    /* 客户端 ID 用 MAC 保证唯一，避免公共 Broker 上相互踢下线 */
    mac.replace(":", "");
    snprintf(clientId, sizeof(clientId), "smartband-%s", mac.c_str());

    if (mqtt.connect(clientId, topicStatus, 0, true, "offline"))
    {
        mqtt.publish(topicStatus, "online", true);
        mqtt.subscribe(topicCmd, 0);
        return true;
    }
    return false;
}

/* 解析 STM32 发来的 "D,<temp>,<humi>,<steps>" 并发布 JSON */
static void HandleStm32Line(const char *line)
{
    int  temp = 0;
    int  humi = 0;
    unsigned long steps = 0;
    char json[96];

    if (!((line[0] == 'D') && (line[1] == ',')))
    {
        return;
    }
    if (sscanf(line, "D,%d,%d,%lu", &temp, &humi, &steps) != 3)
    {
        return;
    }
    if (!mqtt.connected())
    {
        return;
    }
    snprintf(json, sizeof(json),
             "{\"temp\":%d,\"humi\":%d,\"steps\":%lu}", temp, humi, steps);
    mqtt.publish(topicData, json);
}

/* 读取串口行（USART3 与 STM32 相连） */
static void HandleSerial(void)
{
    static char    line[64];
    static uint8_t idx = 0;
    char c;

    while (Serial.available() > 0)
    {
        c = (char)Serial.read();
        if ((c == '\n') || (c == '\r'))
        {
            if (idx > 0)
            {
                line[idx] = '\0';
                HandleStm32Line(line);
                idx = 0;
            }
        }
        else if (idx < (sizeof(line) - 1))
        {
            line[idx++] = c;
        }
    }
}

/* ==================== 4. setup / loop ==================== */
void setup()
{
    char buf[128];

    Serial.begin(115200);          /* 必须与 STM32 USART3 一致：115200-8-N-1 */
    Serial.setTimeout(20);

    EspLog("[BOOT] SmartBand ESP8266 MQTT firmware");

    snprintf(topicData,   sizeof(topicData),   "smartband/%s/data",   DEVICE_ID);
    snprintf(topicCmd,    sizeof(topicCmd),    "smartband/%s/cmd",    DEVICE_ID);
    snprintf(topicStatus, sizeof(topicStatus), "smartband/%s/status", DEVICE_ID);
    snprintf(topicAck,    sizeof(topicAck),    "smartband/%s/ack",    DEVICE_ID);

    snprintf(buf, sizeof(buf), "[CFG] SSID=%s broker=%s:%d device=%s",
             WIFI_SSID, MQTT_HOST, MQTT_PORT, DEVICE_ID);
    EspLog(buf);
    if (strcmp(WIFI_PASSWORD, "YOUR_WIFI_PASSWORD") == 0)
    {
        EspLog("[CFG] WARN: WIFI_PASSWORD is still the placeholder!");
    }

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    snprintf(buf, sizeof(buf), "[WiFi] connecting SSID=%s ...", WIFI_SSID);
    EspLog(buf);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    s_lastWifiTry = millis();

    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setCallback(MqttCallback);
    mqtt.setKeepAlive(30);
}

void loop()
{
    uint32_t now = millis();
    char     buf[128];

    /* 处理 STM32 数据帧（无论是否连上云端都读走，避免串口缓冲堆积） */
    HandleSerial();

    if (WiFi.status() != WL_CONNECTED)
    {
        /* WiFi 掉线/未连上：状态变化时打印一次，每 5 秒重试连接 */
        if (s_wifiUp)
        {
            s_wifiUp = false;
            if (mqtt.connected())
            {
                mqtt.disconnect();
            }
            snprintf(buf, sizeof(buf), "[WiFi] disconnected status=%d", (int)WiFi.status());
            EspLog(buf);
        }
        s_mqttUp = false;

        if ((now - s_lastWifiTry) > 5000)
        {
            s_lastWifiTry = now;
            WiFi.disconnect();
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        }
        if ((now - s_lastStat) >= 10000)
        {
            s_lastStat = now;
            snprintf(buf, sizeof(buf), "[STAT] WiFi=DOWN status=%d MQTT=DOWN", (int)WiFi.status());
            EspLog(buf);
        }
        return;
    }

    if (!s_wifiUp)
    {
        s_wifiUp = true;
        snprintf(buf, sizeof(buf), "[WiFi] connected IP=%s RSSI=%ddBm",
                 WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
        EspLog(buf);
    }

    /* MQTT 断开时每 3 秒重连一次；失败日志最多每 10 秒一条 */
    if (!mqtt.connected())
    {
        if (s_mqttUp)
        {
            s_mqttUp = false;
            snprintf(buf, sizeof(buf), "[MQTT] disconnected rc=%d", (int)mqtt.state());
            EspLog(buf);
        }
        if (!s_mqttTried || ((now - s_lastMqttTry) >= 3000))
        {
            s_mqttTried = true;
            s_lastMqttTry = now;
            if (ConnectMqtt())
            {
                s_mqttUp = true;
                snprintf(buf, sizeof(buf), "[MQTT] connected %s:%d topic=smartband/%s/#",
                         MQTT_HOST, MQTT_PORT, DEVICE_ID);
                EspLog(buf);
            }
            else if ((now - s_lastFailLog) >= 10000)
            {
                s_lastFailLog = now;
                snprintf(buf, sizeof(buf), "[MQTT] connect failed rc=%d", (int)mqtt.state());
                EspLog(buf);
            }
        }
    }
    else
    {
        s_mqttUp = true;
        mqtt.loop();
    }

    /* 每 10 秒输出一次 WiFi/MQTT 当前状态 */
    if ((now - s_lastStat) >= 10000)
    {
        s_lastStat = now;
        snprintf(buf, sizeof(buf), "[STAT] WiFi=OK IP=%s RSSI=%ddBm MQTT=%s",
                 WiFi.localIP().toString().c_str(), (int)WiFi.RSSI(),
                 mqtt.connected() ? "OK" : "DOWN");
        EspLog(buf);
    }
}
