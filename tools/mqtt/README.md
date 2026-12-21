# 智能手环 MQTT 实时互联（板子 + 电脑/手机看板）

链路：

```
STM32 板子 ──USB串口──> 电脑网关 gateway.py ──MQTT──> broker.emqx.io（公网）
                                                        ↑
                               电脑/手机浏览器看板 dashboard.html ──MQTT over WebSocket──┘
```

不用 ESP8266，STM32 端代码一行不改——网关直接读现有固件的串口输出：

| 串口输出 | 含义 |
|---|---|
| `DHT11 Temp:29C Humi:20%` | 温度、湿度 |
| `STEP:42` | 步数 |
| 串口收到 `1/2/3/4` | LED 七色循环开 / LED 灭 / 蜂鸣器开 / 蜂鸣器停 |

## 访问网址（电脑 / 手机都能看）

**公网地址（任意网络，推荐）**：

```
https://smartband-dashboard.app.workbuddy.host/?sharecode=3SHCWTRBRE
```

电脑、手机流量/WiFi 均可打开，页面自动连接公网 Broker。`site/index.html` 是发布用的静态副本，
修改 `dashboard.html` 后需要同步复制到 `site/index.html` 再重新发布。

**局域网地址（同一 WiFi，本地调试）**：

```
电脑：http://127.0.0.1:8000/dashboard.html
手机：http://172.26.126.206:8000/dashboard.html
```

## 快速开始

1. **插上板子**（USB 线接电脑），烧好现有固件 `Output/Hex_ZH.hex`。
2. **关掉野火调试助手 / mcuisp**（串口只能被一个程序占用）。
3. 安装依赖（只需一次）：
   ```
   python -m pip install paho-mqtt pyserial
   ```
4. 一键启动：
   ```
   python D:\GC\GC\Demo_Code\tools\mqtt\run_all.py
   ```
   会做三件事：起网关（读串口→MQTT）、起本机 HTTP 服务、自动打开电脑浏览器看板。
   终端会打印手机访问地址，例如：
   ```
   手机: http://172.26.126.206:8000/dashboard.html  (同一 WiFi)
   ```
   手机连同一个 WiFi，浏览器打开该地址即可。Windows 首次可能弹防火墙，选"允许专用网络"。

没插板子想先看效果：`python run_all.py --virtual`（虚拟设备模拟数据）。

## 各文件作用

| 文件 | 作用 |
|---|---|
| `gateway.py` | 读板子串口 → 发公网 Broker；订阅命令写回串口；带在线状态（遗嘱消息） |
| `dashboard.html` | 网页看板（电脑/手机）：美化版仪表盘界面，两个状态灯（Broker 在线 / 开发板已连接/未连接），实时显示温湿度/步数/趋势，4 个按钮下发控制，断线 3 秒自动重连 |
| `site/index.html` | 公网发布用的静态入口（`dashboard.html` 的副本） |
| `serve.py` | 本机 HTTP 服务，把看板页面提供给手机（同一 WiFi） |
| `run_all.py` | 一键启动网关 + HTTP 服务 + 浏览器 |
| `virtual_device.py` | 虚拟设备，没板子时测试看板/链路 |

单独运行也可以：
```
python gateway.py --port auto --device-id bracelet01
python serve.py --port 8000
python virtual_device.py
```

## MQTT 主题（设备 ID 默认 bracelet01）

| 方向 | 主题 | 载荷 |
|---|---|---|
| 设备上行 | `smartband/bracelet01/data` | `{"temp":29,"humi":20,"steps":42}` |
| 云端下行 | `smartband/bracelet01/cmd` | `1` / `2` / `3` / `4` |
| 在线状态 | `smartband/bracelet01/status` | `online` / `offline`（retain + 遗嘱） |
| 命令回显 | `smartband/bracelet01/ack` | `{"cmd":"1","action":"LED 七色循环开"}` |

公共 Broker 谁都能订阅，多台设备/多人测试时请换不同 `--device-id`（同时看板里的"设备 ID"也要改成相同的值）。

## 手机看数据的两种方式

1. **浏览器看板（推荐）**：用上面 `serve.py`/`run_all.py` 打印的手机地址打开。
2. **MQTTX App**：连 `broker.emqx.io:1883`（或 WebSocket `wss://broker.emqx.io:8084/mqtt`），
   订阅 `smartband/bracelet01/data` 即可看到 JSON。

## 常见问题

- **串口打开失败**：先关掉野火调试助手 / mcuisp 等串口程序；再确认板子已插、固件已烧。
- **看板一直"未连接"**：换网络（如手机热点）重试，或把看板顶部 WebSocket 地址换成
  `wss://broker.emqx.io:8084/mqtt`（默认就是这个）；也可换公共 Broker，网关 `--broker` 和看板地址需一致。
- **手机打不开网页**：确认手机和电脑在同一 WiFi；电脑防火墙放行 8000 端口。

## 将来换成 ESP8266 独立联网

主题、JSON 格式、控制命令都不变，只需把 `gateway.py` 的活交给 ESP8266（见 `docs/MQTT接入方案.md`），
看板无需修改。
