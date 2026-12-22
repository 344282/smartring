/*
 * 智能手环 ESP8266 MQTT 固件（Arduino + PubSubClient）
 * 适配：野火指南者开发板 板载 ESP8266 模组（USART3：PB10/PB11）
 *
 * 功能：
 *   1. 连接 WiFi 与公网 MQTT Broker（broker.emqx.io:1883）
 *   2. 接收 STM32 每 2 秒发来的数据帧 "D,<temp>,<humi>,<steps>\r\n"
 *      -> 发布 JSON 到 smartband/<DEVICE_ID>/data
 *   3. 订阅 smartband/<DEVICE_ID>/cmd，收到 '1'/'2'/'3'/'4'
 *      -> 原样经串口发给 STM32，并回发 ack 到 smartband/<DEVICE_ID>/ack
 *   4. 遗嘱消息（LWT）：掉线时 Broker 自动发布 status=offline
 *
 * 使用前请修改下面第 2 节的 WiFi 名称和密码，然后按 README 烧录。
 */

#include <ESP8266WiFi.h>
#include <PubSubClient.h>

/* ==================== 1. 可配置参数 ==================== */
#define WIFI_SSID       "666 4"              /* 改成你的 WiFi / 手机热点名称 */
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD" /* 改成你的 WiFi 密码 */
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

/* ==================== 3. 辅助函数 ==================== */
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

    (void)topic;
    for (i = 0; i < length; i++)
    {
        c = (char)payload[i];
        if ((c >= '1') && (c <= '4'))
        {
            Serial.write(c);
            PublishAck(c);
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
    Serial.begin(115200);          /* 必须与 STM32 USART3 一致：115200-8-N-1 */
    Serial.setTimeout(20);

    snprintf(topicData,   sizeof(topicData),   "smartband/%s/data",   DEVICE_ID);
    snprintf(topicCmd,    sizeof(topicCmd),    "smartband/%s/cmd",    DEVICE_ID);
    snprintf(topicStatus, sizeof(topicStatus), "smartband/%s/status", DEVICE_ID);
    snprintf(topicAck,    sizeof(topicAck),    "smartband/%s/ack",    DEVICE_ID);

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setCallback(MqttCallback);
    mqtt.setKeepAlive(30);
}

void loop()
{
    static uint32_t lastMqttTry = 0;

    /* 处理 STM32 数据帧（无论是否连上云端都读走，避免串口缓冲堆积） */
    HandleSerial();

    /* WiFi 未连接时定期重试 */
    if (WiFi.status() != WL_CONNECTED)
    {
        if ((millis() - lastMqttTry) > 5000)
        {
            lastMqttTry = millis();
            WiFi.disconnect();
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        }
        return;
    }

    /* MQTT 断开时每 3 秒重连一次 */
    if (!mqtt.connected())
    {
        if ((millis() - lastMqttTry) > 3000)
        {
            lastMqttTry = millis();
            ConnectMqtt();
        }
        return;
    }

    mqtt.loop();
}
