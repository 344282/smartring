# ESP8266（野火指南者板载）接入说明

> **重要（当前默认方案已变更）**：由于现场没有多余杜邦线且不能拔跳帽，当前 STM32 固件改为 **AT 直连模式**：
> 不烧录 ESP8266，STM32 通过 USART3 直接发 AT 指令让模组连 WiFi/TCP，并在 STM32 内部实现 MQTT 客户端。
> 此模式代码在 `User/esp8266/esp_at.c`、`task_esp8266.c`，WiFi 凭据在本地 `User/esp8266/wifi_config.h`（gitignore，模板 `wifi_config.h.example`）。
> **AT 直连模式与下面 Arduino 固件互斥**：如果保持出厂 AT 固件，请勿按本目录烧录 `.ino`；本目录步骤仅在以后能拆跳帽/有杜邦线、想改回 ESP 端跑 MQTT 时参考。

本目录是 ESP8266 端的 Arduino 固件与烧录说明；STM32 端代码在 `User/esp8266/`。

## 1. 系统链路

```
STM32（FreeRTOS）
   │ USART3：PB10(TX)→ESP URXD，PB11(RX)←ESP UTXD，115200
   ▼
板载 ESP8266（Arduino + PubSubClient，本目录 .ino）
   │ WiFi
   ▼
broker.emqx.io:1883
   ▲
手机/电脑看板（WebSocket 直连 Broker）
```

当前采用 **AT 直连模式**：STM32 直接通过 USART3 驱动板载 ESP8266 出厂 AT 固件联网，**电脑不需要运行任何网关脚本**。看板直接使用公网地址即可；也可用 `serve.py` 局域网打开页面。

## 2. 板载接线（野火指南者）

| ESP8266 模组引脚 | STM32 引脚 | 说明 |
|---|---|---|
| URXD | PB10 | USART3_TX，跳帽「URX ↔ PB10」默认已连接 |
| UTXD | PB11 | USART3_RX，跳帽「UTX ↔ PB11」默认已连接 |
| CH_PD (EN) | PB8 | 高电平使能，代码已控制 |
| RST | PB9 | 低电平复位，代码已控制 |

- 板子右下方两对跳帽 `URX↔PB10`、`UTX↔PB11` 出厂默认插着，不用杜邦线。
- **不要**拔掉 ESP 那两颗跳帽，否则 STM32 与模组断开。
- 模组由板载 3.3V 供电。若 WiFi 频繁掉线，检查 USB 供电是否足够。

## 3. 烧录 ESP8266 固件（板载模组）

板载 ESP8266 没有独立 USB 口，需要借板子的 CH340 串口烧录。

### 3.1 准备

1. 电脑装 **Arduino IDE**（1.8.x 或 2.x）。
2. Arduino IDE → 开发板管理器安装 **esp8266** 开发板包（Boards Manager 搜索 `esp8266` by ESP8266 Community）。
3. 库管理器安装 **PubSubClient**（Nick O'Leary）。
4. 打开 `smartband_esp8266/smartband_esp8266.ino`，在**同目录**创建 `wifi_config.h`（可复制 `wifi_config.h.example` 改名），填入 2.4GHz WiFi/热点信息：
   ```cpp
   #define WIFI_SSID       "你的WiFi名"
   #define WIFI_PASSWORD   "你的WiFi密码"
   ```
   `wifi_config.h` 已加入 `.gitignore`，密码不会提交到 GitHub；若该文件不存在，`.ino` 会回退到占位符并在日志打印 WARN。
   热点名/密码注意大小写；`DEVICE_ID` 在 `.ino` 中默认 `bracelet01`（要和看板里的设备 ID 一致）。

### 3.2 接线进入下载模式

1. **断电**（拔 USB）。
2. 拔掉板子上**两组跳帽**：
   - `CH340 RXD ↔ PA9`、`CH340 TXD ↔ PA10`（USB 转串口跳帽）
   - `ESP URX ↔ PB10`、`ESP UTX ↔ PB11`（ESP8266 跳帽）
3. 用杜邦线交叉连接 USB 转串口的排针与 ESP8266 的排针：
   - CH340 **RXD** ↔ ESP8266 **UTXD**
   - CH340 **TXD** ↔ ESP8266 **URXD**
4. ESP8266 的 **EN (CH_PD) 接 3.3V**，**IO0 (GPIO0) 接 GND**（进入下载模式）。
5. 给 ESP8266 的 **RST 接地再断开**一次（复位进入 Bootloader）。

> 不同批次模组焊盘位置略有差异，以板子丝印 `URX/UTX/EN/IO0/RST` 为准；找不到 IO0 时先查野火《如何烧写 F103-指南者上的 ESP8266 WIFI 固件》帖。

### 3.3 用 Arduino IDE 烧录

Arduino IDE 选择：
- 开发板：**Generic ESP8266 Module**（或 NodeMCU 1.0，视模组 Flash 大小；选 Generic 即可）
- Upload Speed：115200 或 460800
- 端口：选 CH340 对应的 COM 口（你的板子是 **COM4**）

点击「上传」。由于手动进入下载模式、没有 DTR/RTS 自动复位，**如果上传停在 “Connecting...”**：
1. 再次把 ESP8266 的 RST 接地再断开；
2. 或改用 `esptool`（Arduino IDE 编译后「项目 → 导出已编译的二进制文件」得到 `.bin`），运行：
   ```
   esptool.py --port COM4 --baud 115200 --before no_reset --after hard_reset write_flash 0x00000 smartband_esp8266.ino.bin
   ```
   运行前同样保持 IO0 接 GND。

### 3.4 烧录完成后恢复

1. 断开 IO0 与 GND。
2. 拔掉临时杜邦线，插回原来的跳帽：
   - `CH340 RXD ↔ PA9`、`CH340 TXD ↔ PA10`
   - `ESP URX ↔ PB10`、`ESP UTX ↔ PB11`
3. 重新上电。

## 4. 验证

1. **先确认 DHT11 正常**：串口能看到 `DHT11 Temp:..C Humi:..%`。若一直 `DHT11 Error:1`，STM32 不会发出有效数据帧，看板仍会显示未连接——先修 DHT11 接线。
2. 用手机/电脑打开看板（公网地址：`https://smartband-dashboard.app.workbuddy.host/?sharecode=3SHCWTRBRE`）。
3. 看板顶部 **开发板** 指示灯 9 秒内变绿、温湿度/步数刷新 → ESP8266 链路成功。
4. 点看板上的 LED / 蜂鸣器按钮，板子执行，且看板日志出现 `ACK ← ...`。

串口（USART1/COM4，115200，野火调试助手 / mcuisp 之外的串口工具）日志（AT 直连模式下由 STM32 直接打印）：
- 启动：`ESP8266 Task Start`
- AT 应答与版本：`ESP: [AT] module responded`、`ESP: [AT] AT version:...`、`ESP: [AT] SDK version:...`
- 阶段日志：`ESP: [WiFi] connecting ...` → `ESP: [WiFi] connected` → `ESP: [TCP] connected` → `ESP: [MQTT] connected broker.emqx.io:1883`
- 失败原因：`ESP: [AT] no response` / `[WiFi] join failed` / `[TCP] connect failed` / `[TCP] CIPSEND failed` / `[MQTT] CONNACK failed` / `[MQTT] ping timeout, reconnect`
- 云端命令：`ESP CMD:1`（点击看板按钮时才出现一次）
- 重连：每 20s 发一次 MQTT PING；8s 无响应或 TCP 异常会自动硬复位 ESP8266 重新连 WiFi/TCP/MQTT

> 看板“开发板”灯变绿需要：WiFi 热点为 **2.4GHz** 且 SSID/密码与 `User/esp8266/wifi_config.h` 一致、手机热点有移动数据、串口出现 `[WiFi] connected` / `[TCP] connected` / `[MQTT] connected`。

## 5. 常见问题

| 现象 | 排查 |
|---|---|
| 看板一直“未连接” | 先看串口有没有 `DHT11 Temp:`；再看 ESP8266 有没有真正烧录/连上 WiFi（手机热点 2.4GHz，ESP8266 不支持 5GHz） |
| 热点是 5GHz | ESP8266 只支持 **2.4GHz WiFi**，把手机热点设为 2.4GHz 或开启“最大兼容性” |
| `ESP CMD:` 没打印 | ESP 没连上 Broker 或没订阅 cmd；检查 WiFi 密码、主题/设备 ID 是否和看板一致 |
| 数据刷一次就不动 | 供电不足导致 ESP 重启，换 USB 口/线，或给模组 3V3 加电容 |
| 手机看板收不到但串口正常 | 看板设备 ID 与固件 `DEVICE_ID` 不一致；或电脑/手机当前没有外网连接 |

## 6. 当前采用的方案（AT 直连）

当前固件不需要给 ESP8266 烧录：STM32 通过 USART3 直接发送 AT 指令完成联网，并在 STM32 内实现轻量 MQTT 客户端（上报 data、订阅 cmd、回 ACK、LWT 上下线）。串口日志见第 4 节，看板与主题不变。Arduino `.ino` 与烧录步骤仅保留作为后备参考，与 AT 直连模式互斥，不要同时使用。
