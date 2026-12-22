# 智能手环 MQTT 实时互联（板载 ESP8266 + 电脑/手机看板）

链路：

```
STM32 板子 ──USART3──> 板载 ESP8266（出厂 AT 固件）──WiFi 2.4GHz──> broker.emqx.io:1883（公网）
                                                                        ↑
                                       电脑/手机浏览器看板 dashboard.html ──MQTT over WebSocket──┘
```

**电脑不需要运行任何网关脚本**：板子通过板载 ESP8266 直接联网上报数据、接收控制命令。
STM32 端实现在 `User/esp8266/`（`esp_at.c/.h` + `task_esp8266.c`），WiFi 凭据在 `User/esp8266/wifi_config.h`（已 gitignore）。

| 串口日志 | 含义 |
|---|---|
| `DHT11 Temp:29C Humi:20%` | 温度、湿度（同时上报） |
| `STEP:42` | 步数（同时上报） |
| 看板点击 1/2/3/4 | LED 七色循环开 / LED 灭 / 蜂鸣器开 / 蜂鸣器停 |

> 早期"USB 串口 + 电脑网关 `gateway.py`"备用方案已于 2026-12-22 删除（连同依赖它的 `run_all.py`）。

## 访问网址（电脑 / 手机都能看）

**公网地址（任意网络，推荐）**：

```
https://smartband-dashboard.app.workbuddy.host/?sharecode=3SHCWTRBRE
```

电脑、手机流量/WiFi 均可打开，页面自动连接公网 Broker。`site/index.html` 是发布用的静态副本，
修改 `dashboard.html` 后需要同步复制到 `site/index.html` 再重新发布。

**局域网地址（可选，同一 WiFi 本地调试）**：

```
python serve.py --port 8000
电脑：http://127.0.0.1:8000/dashboard.html
手机：http://<电脑当前IP>:8000/dashboard.html
```

## 文件作用

| 文件 | 作用 |
|---|---|
| `dashboard.html` | 网页看板（电脑/手机）：美化版仪表盘界面，两个状态灯（Broker 连接 / 开发板已连接/未连接），实时显示温湿度/步数/趋势，4 个按钮下发控制，断线 3 秒自动重连 |
| `site/index.html` | 公网发布用的静态入口（`dashboard.html` 的副本，修改后需同步） |
| `serve.py` | 可选：本机 HTTP 服务，供电脑/手机通过局域网查看看板 |
| `virtual_device.py` | 可选：虚拟设备，没插板子时测试看板（会向 `smartband/bracelet01/data` 发布模拟数据，真实板子在线时不要同时运行） |

## 使用步骤

1. 板子烧好最新 `Output/Hex_ZH.hex`，手机开 **2.4GHz** 热点（`666`，密码 `12345666`，热点名称/密码与 `User/esp8266/wifi_config.h` 一致）。
2. 板子上电，串口（COM4，115200）依次出现：
   `ESP: [AT] OK` → `ESP: [WiFi] connected` → `ESP: [TCP] connected` → `ESP: [MQTT] connected broker.emqx.io:1883`
3. 电脑和手机浏览器打开上面的公网看板地址：
   两个指示灯变绿，温湿度/步数每 2 秒刷新；点击按钮可控制板子 LED/蜂鸣器，并显示 ACK 日志。

## MQTT 主题（设备 ID 默认 bracelet01）

| 方向 | 主题 | 载荷 |
|---|---|---|
| 设备上行 | `smartband/bracelet01/data` | `{"temp":29,"humi":20,"steps":42}` |
| 云端下行 | `smartband/bracelet01/cmd` | `1` / `2` / `3` / `4` |
| 在线状态 | `smartband/bracelet01/status` | `online` / `offline`（retain + 遗嘱） |
| 命令回显 | `smartband/bracelet01/ack` | `{"cmd":"1","action":"LED cycle on"}` |

公共 Broker 谁都能订阅，多台设备/多人测试时请换不同设备 ID（固件 `MQTT_DEVICE_ID` 与看板中的设备 ID 需一致）。

## 手机看数据的两种方式

1. **浏览器看板（推荐）**：打开公网地址即可（手机流量或任意 WiFi 都可）。
2. **MQTTX App**：连 `broker.emqx.io:1883`（或 WebSocket `wss://broker.emqx.io:8084/mqtt`），
   订阅 `smartband/bracelet01/data` 即可看到 JSON。

## 常见问题

- **看板一直"开发板未连接"**：先看串口是否有 `[WiFi] connected` / `[TCP] connected` / `[MQTT] connected`；确认热点是 2.4GHz、SSID/密码与 `wifi_config.h` 一致、手机有移动数据。
- **手机看板收不到但串口正常**：确认手机能访问外网；看板设备 ID 与固件 `MQTT_DEVICE_ID` 是否一致。
- **局域网页面打不开**：确认手机与电脑同一 WiFi、电脑防火墙放行 8000 端口；因 IP 会变，优先用公网地址。
