# 智能手环 MQTT 接入方案

> 目标：把温湿度、步数等数据通过 MQTT 上云，并支持云端下发命令控制 LED / 蜂鸣器。
> 选型（用户确认）：**ESP8266 自己跑 MQTT 客户端** + **公共 Broker** + 本次先出方案文档、不改代码。
> 说明：STM32F103 无网络能力，必须外接联网模块；ESP8266 作为 MQTT 客户端，STM32 只负责采集/显示/执行，两者用串口透传。

---

## 1. 系统架构

```
[STM32F103 + FreeRTOS]  --USART3(PB10/PB11)-->  [ESP8266 (Arduino+PubSubClient)]  --WiFi-->  [公共 MQTT Broker]  <--WiFi/MQTT-->  [手机 App / MQTTX / Node-RED]
        采集/显示/执行                              连 WiFi、连 Broker、收发消息              消息中转                     订阅数据 / 下发控制
```

- **STM32 端**：采集 DHT11 温湿度、MPU6050 步数，显示在 LCD；收到命令控制 LED / 蜂鸣器。
- **ESP8266 端**：运行 Arduino 程序，连接 WiFi 和 Broker，定时把 STM32 发来的数据发布到 MQTT，把订阅到的命令透传给 STM32。
- **Broker**：公共服务器，负责消息转发，免搭建。
- **订阅端**：手机或电脑上用 MQTT 客户端订阅主题看数据、发布主题发命令。

---

## 2. 硬件接线

ESP8266 推荐 **NodeMCU / Wemos D1 mini**（自带 3.3V 稳压和 USB 下载，比裸 ESP-01S 省事）。

| ESP8266 (NodeMCU) | STM32 指南者 | 说明 |
|---|---|---|
| TX (D1/UART_TX) | **PB11** (USART3_RX) | ESP8266 的 TX 接 STM32 的 RX |
| RX (D2/UART_RX) | **PB10** (USART3_TX) | ESP8266 的 RX 接 STM32 的 TX |
| GND | GND | **必须共地** |
| VIN / 3V3 | 3.3V 或 5V | NodeMCU 的 VIN 可接 5V，板载稳压；裸 ESP-01S 只能 3.3V |

关键注意：
1. **电平**：ESP8266 是 **3.3V 电平**，STM32 也是 3.3V TTL，串口直连安全；不要接 5V 到 ESP8266 的 RX。
2. **供电电流**：ESP8266 发射瞬间峰值可达 **300mA+**。如果从指南者板载 3.3V 取电，建议旁边加一个 **1000µF 电容**稳压；供电不足会导致 WiFi 频繁掉线或重启。用独立 5V 充电器给 NodeMCU 供电最稳（记得和 STM32 共地）。
3. **USART3 引脚**：PB10=TX / PB11=RX（默认复用，无需重映射），当前完全空闲，不冲突。
4. **USART1（PA9/PA10）保留**给你原来的调试和 `1/2/3/4` 串口命令，不要动。

---

## 3. 通信协议设计（STM32 ↔ ESP8266 串口透传）

两层串口各司其职：
- **USART1**（PA9/PA10）：调试口，保留现有的 `reset`、`DHT11 Temp:...`、`STEP:n` 打印和本地命令。
- **USART3**（PB10/PB11）：和 ESP8266 之间的透传通道。

### 3.1 上行（STM32 → ESP8266 → MQTT）

STM32 每 **2 秒**发一帧固定格式文本（简单、好调试、STM32 不用拼 JSON）：

```
D,29,20,42\n
```

字段含义：`D` = 数据帧标志，`29` = 温度，`20` = 湿度，`42` = 步数，`\n` = 帧结束。

ESP8266 收到后组装成 JSON 发布：

```json
{"temp":29,"humi":20,"steps":42}
```

### 3.2 下行（MQTT → ESP8266 → STM32）

云端发布控制命令，载荷就是一个字符（**直接复用你现有的命令语义**）：

| 载荷 | 含义 |
|---|---|
| `1` | LED 七色循环开 |
| `2` | LED 灭 |
| `3` | 蜂鸣器开 |
| `4` | 蜂鸣器停 |

ESP8266 收到订阅消息后，把载荷原样通过串口发给 STM32（USART3），STM32 解析后设置对应的事件组位（`EVT_LED_RUN` / `EVT_BEEP_RUN`），**业务逻辑和现在完全一样**。

---

## 4. MQTT 主题设计

假设设备 ID 为 `bracelet01`（实际用 ESP8266 的 ChipID 拼出来，避免多设备主题撞车）。

| 方向 | 主题 | 载荷 | QoS |
|---|---|---|---|
| 设备上行 | `smartband/bracelet01/data` | `{"temp":29,"humi":20,"steps":42}` | 0 |
| 云端下行 | `smartband/bracelet01/cmd` | `1` / `2` / `3` / `4` | 0 |
| 在线状态 | `smartband/bracelet01/status` | `online` / `offline`（遗嘱消息） | 0，retain |

建议：
- **遗嘱消息（LWT）**：ESP8266 连接时设置 `willTopic=.../status`、`willMessage="offline"`。掉线时 Broker 自动发 `offline`，手机端能判断设备是否在线。
- **QoS 0**：传感器数据和简单命令够用，公共 broker 上不必追求高可靠；若要保证命令必达可改 QoS 1。
- **主题加唯一 ID**：公共 broker 谁都能订阅，主题名一定要带设备唯一标识，否则会收到别人的数据。

---

## 5. 公共 Broker 配置

推荐几个免注册的公共 Broker（选一个即可）：

| Broker 地址 | 端口 | 备注 |
|---|---|---|
| `broker.hivemq.com` | 1883 | 稳定，推荐先验证 |
| `broker.emqx.io` | 1883 | 国内速度快 |
| `test.mosquitto.org` | 1883 | 老牌测试服务器 |

注意：
- 公共 Broker **无认证、数据不加密**，只适合学习和原型验证，真实产品要用云 IoT 平台或自建 Broker。
- 测试时主题名尽量独特（如带 ChipID），避免和别人冲突。

---

## 6. ESP8266 端程序框架（Arduino）

开发环境：Arduino IDE 安装 ESP8266 开发板包，装库 **PubSubClient**（MQTT 客户端）。

```cpp
#include <ESP8266WiFi.h>
#include <PubSubClient.h>

const char* ssid     = "你的WiFi名";
const char* password = "你的WiFi密码";
const char* mqtt_server = "broker.hivemq.com";
const char* deviceId = "bracelet01";   // 实际可用 ESP.getChipId() 拼

char topicData[64], topicCmd[64], topicStatus[64];
WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
}

void callback(char* topic, byte* payload, unsigned int len) {
  // 收到云端命令 -> 原样透传给 STM32 (USART3)
  for (unsigned int i = 0; i < len; i++) {
    Serial.write(payload[i]);
  }
}

void reconnect() {
  while (!client.connected()) {
    if (client.connect(deviceId, topicStatus, 0, 1, "offline")) {
      client.publish(topicStatus, "online", true);   // retain
      client.subscribe(topicCmd);
    } else {
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);              // 和 STM32 USART3 同波特率
  snprintf(topicData, sizeof(topicData), "smartband/%s/data", deviceId);
  snprintf(topicCmd,  sizeof(topicCmd),  "smartband/%s/cmd",  deviceId);
  snprintf(topicStatus, sizeof(topicStatus), "smartband/%s/status", deviceId);
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  // 读 STM32 发来的数据帧 "D,temp,humi,steps\n"
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    if (line.startsWith("D,")) {
      int t, h, s;
      sscanf(line.c_str(), "D,%d,%d,%d", &t, &h, &s);
      char json[96];
      snprintf(json, sizeof(json), "{\"temp\":%d,\"humi\":%d,\"steps\":%d}", t, h, s);
      client.publish(topicData, json);
    }
  }
}
```

要点：
- ESP8266 的 `Serial` 就是和 STM32 相连的 UART，波特率必须和 STM32 USART3 一致（115200）。
- `reconnect()` 里断线重连，并重新订阅命令主题、发布在线状态。
- 数据帧解析用 `sscanf`，简单可靠；实际项目可加校验和。

---

## 7. STM32 端改造点（等硬件到货后实施）

按你的模块化习惯，新建 `User/mqtt/` 模块：

| 文件 | 职责 |
|---|---|
| `bsp_esp8266.c/.h` | USART3（PB10/PB11）初始化、AT/透传收发底层，115200-8-N-1 |
| `task_mqtt.c/.h` | FreeRTOS 任务：每 2s 读 `g_dht11Data` + `g_stepCount`，发 `D,t,h,s\n`；监听 USART3 下发的 `1/2/3/4`，设置事件组控制 LED/蜂鸣器 |

主程序 `main_freertos.c` 增加：
- 初始化 `ESP8266_UART_Config()`（USART3）
- 创建任务 `xTaskCreate(Task_MQTT, "MQTT", STACK_SIZE, NULL, TASK_MQTT_PRIO, NULL)`

工程配置：
- IncludePath 增加 `..\..\User\mqtt`
- BSP 组加 `bsp_esp8266.c/.h`，USER 组加 `task_mqtt.c/.h`
- `stm32f10x_usart.c` 已在 FWLB 组，无需再加

**复用现有资源**：`g_dht11Data`（温湿度）、`g_stepCount`（步数）、`g_events`（LED/蜂鸣器事件组）都是全局变量，新任务直接读/写，不用改传感器和执行器代码。

---

## 8. 验证步骤（硬件到货后）

1. **ESP8266 单独验证**：NodeMCU 接电脑，烧录上面的程序，串口助手看是否连上 WiFi 和 Broker。
2. **MQTTX 订阅测试**：电脑装 MQTTX，连 `broker.hivemq.com:1883`，订阅 `smartband/bracelet01/data`，应收到 JSON 数据。
3. **命令下发测试**：MQTTX 向 `smartband/bracelet01/cmd` 发布 `1`，看 STM32 的 LED 是否开始七色循环。
4. **联调**：STM32 和 ESP8266 串口接好，上电，LCD 显示温湿度/步数，手机端同步看到数据。

---

## 9. 风险与后续

- **公共 Broker 风险**：无认证、数据明文、可能被他人订阅——只用于学习验证；正式产品换云 IoT（阿里云/腾讯云 IoT Core）或自建 Mosquitto + TLS。
- **WiFi 掉线**：ESP8266 要处理断线重连（框架里已含 `reconnect()`）。
- **供电不足**：ESP8266 峰值电流大，供电不稳会反复重启，务必加电容或独立供电。
- **数据频率**：2 秒一次足够，别太快，公共 broker 和 ESP8266 都吃不消。
- **后续可扩展**：手机 App / 微信小程序订阅数据、云端存历史曲线、OTA 升级、加更多传感器（如心率）等。

---

## 10. 本次状态

- 2026-12-22：已按本方案落地实现两端代码——STM32 `User/esp8266/bsp_esp8266.c/.h` + `task_esp8266.c/.h`（USART3 + PB8 EN/PB9 RST），ESP8266 固件 `tools/esp8266/smartband_esp8266/smartband_esp8266.ino`；接线/烧录/验证见 `tools/esp8266/README.md`。
- 2026-12-22 调试增强：ESP8266 固件通过 `L,<text>` 帧输出 WiFi/MQTT 连接状态（连接/断开/失败/每 10s 状态/云端命令），STM32 行缓冲解析并转发到 USART1 显示为 `ESP: <text>`；控制命令改为带帧头 `C,<1-4>`，避免日志数字被误触发。USART3 接收环形缓冲扩至 256 字节。
- 2026-12-22 架构调整（现场条件：无多余杜邦线、不能拔跳帽，无法给 ESP8266 单独烧录）：
  - 改为 **AT 直连模式**：保持板载跳帽不动，STM32 通过 USART3 直接驱动 ESP8266 出厂 AT 固件 (`AT+CWMODE=1`→`AT+CWJAP`→`AT+CIPMODE=1`→`AT+CIPSTART`→`AT+CIPSEND` 透传)，在 STM32 上实现轻量 MQTT 客户端（CONNECT+LWT、SUBSCRIBE cmd、每 2s PUBLISH data、PUB cloud ack、每 20s PINGREQ、8s 超时复位重连）。
  - 新增 `User/esp8266/esp_at.c/.h`（AT 驱动）、重写 `task_esp8266.c/.h`；`bsp_esp8266` 环形缓冲 512 字节并加 `ESP8266_RxClear()`；`User/esp8266/wifi_config.h` 存 WiFi 凭据（已 gitignore，模板 `wifi_config.h.example`）。
  - 与 Arduino 固件方案互斥：AT 模式下不要给 ESP8266 烧 `.ino`；`tools/esp8266/` 的 `.ino`/烧录说明保留为可选方案。
  - 两个 Keil 工程均编译通过 0 Error / 0 Warning（`Output/Hex_ZH.hex` 更新，内嵌 SSID=666 与密码）。需要重新烧录 STM32 后观察串口 `ESP: [AT]/[WiFi]/[TCP]/[MQTT]` 日志验证。
- 早期版本只输出方案文档；原 USB 串口电脑网关脚本（`gateway.py`/`run_all.py`）已于 2026-12-22 删除，当前统一使用板载 ESP8266 AT 直连方案（`User/esp8266/esp_at.c/.h` + `task_esp8266.c`），电脑无需运行网关。
