# 野火「指南者」STM32 嵌入式实验工程

基于野火指南者开发板（STM32F103VET6，72MHz）的 Keil uVision5 实验代码，涵盖蜂鸣器 SOS 求救信号、RGB 全彩 LED 七色循环、按键控制等实验。全部采用 STM32 标准外设库（StdPeriph Library）编写，不使用 HAL 库。

## 硬件平台与引脚

| 外设 | 引脚 | 有效电平 | 说明 |
|------|------|----------|------|
| 有源蜂鸣器 | PA8 | 高电平响 | Q4(S8050) 低边驱动 |
| RGB LED（共阳极） | PB1=红, PB0=绿, PB5=蓝 | 低电平亮 | 分别串 100Ω/330Ω/470Ω |
| 按键 KEY1 | PA0 | 高电平有效 | 经 4.7K 下拉到 GND，按键接 3V3 |
| 按键 KEY2 | PC13 | 高电平有效 | 同上 |
| DHT11 数据 | PE6 | 单总线双向 | 供电 3.3V，数据需 4.7K 上拉到 3.3V |
| MPU6050 SCL | PB13 | 软件 I2C 时钟 | 模块板载上拉，VCC 接 3.3V |
| MPU6050 SDA | PB12 | 软件 I2C 数据 | 开漏输出，模块板载 4.7K 上拉 |

按键与蜂鸣器、LED 三者极性不同，修改代码时请注意：蜂鸣器高电平响，LED 低电平亮，按键按下为高电平。

## 目录结构

```
Demo_Code/
├── README.md                     本说明文件
├── .gitignore                    Git 忽略规则（编译产物不入库）
├── Libraries/                    STM32 标准外设库 + CMSIS 内核文件
│   ├── CMSIS/                    core_cm3、system_stm32f10x、stm32f10x.h
│   └── FWlib/                    GPIO、RCC、misc 等外设库源码与头文件
├── Project/RVMDK（uv4）/          Keil uVision5 工程文件
│   ├── iSO-STM32.uvprojx         【主工程】FreeRTOS 任务版（输出 Hex_ZH.hex，mcuisp 直接下载）
│   ├── FreeRTOS.uvprojx          FreeRTOS 任务版副本（输出 Hex_FreeRTOS.hex）
│   ├── BareMetal.uvprojx         裸机版（输出 Hex_BareMetal.hex）
│   ├── KEY.uvprojx               裸机版副本（输出 KEY_FW.hex）
│   ├── LED.uvprojx               七色 LED 单独演示工程（早期实验）
│   ├── SOS.uvprojx               蜂鸣器 SOS 单独演示工程（早期实验）
│   └── RTE/                      Keil Run-Time Environment 配置
├── User/                         用户代码（按模块分目录，见下方说明）
│   ├── keyctrl/                  【按键控制模块】按键检测与主程序调度
│   │   ├── main_key.c            主程序：初始化 + 按键扫描 + 状态机调度
│   │   ├── bsp_key.c/.h          按键驱动：PA0/PC13 + EXTI/NVIC 中断、自动极性识别、20ms 消抖
│   │   └── bsp_delay.c/.h        纯软件毫秒延时（无定时器），供按键消抖与主循环节拍使用
│   ├── led/                      【LED 模块】RGB LED 所有底层与应用代码
│   │   ├── bsp_rgbled.c/.h       RGB LED 底层驱动：PB0/PB1/PB5、7 色设置、熄灭
│   │   ├── app_led.c/.h          LED 应用层：7 色非阻塞状态机（启停 + 1s 换色）
│   │   └── bsp_led.c/.h          早期 LED 实验驱动：7 色循环（SysTick 延时版）
│   ├── beep/                     【蜂鸣器模块】蜂鸣器所有底层与应用代码
│   │   ├── bsp_buzzer.c/.h       蜂鸣器底层驱动：PA8 开/关
│   │   ├── app_beep.c/.h         蜂鸣器应用层：SOS 非阻塞状态机（启停 + 节奏表）
│   │   └── bsp_beep.c/.h         早期蜂鸣器实验驱动：两短一长、SOS（阻塞延时版）
│   ├── usart/                    【串口模块】USART1 收发所有代码
│   │   ├── bsp_usart.c/.h        USART1 底层驱动：PA9/PA10、115200-8-N-1、RX 中断 + 环形缓冲
│   │   └── app_usart.c/.h        串口应用层：复位上报 "reset" + 命令 1/2/3/4 控制 LED/蜂鸣器
│   ├── systick/                  【精准时基模块】SysTick 定时器 1ms 精准计时
│   │   └── bsp_systick.c/.h      SysTick 初始化、毫秒计数、精准延时（LED 500ms 换色时基）
│   ├── dht11/                    【温湿度模块】DHT11 单总线驱动与串口上报
│   │   ├── bsp_dht11.c/.h        PE6 单总线时序、40bit 读取、校验和验证（DWT 微秒计时）
│   │   └── app_dht11.c/.h        每 2s 读取一次，温度/湿度经 USART1 发送到串口助手
│   ├── lcd/                      【液晶模块】ILI9341 屏幕 + 触摸按钮显示
│   │   ├── bsp_ili9341_lcd.c/.h  FSMC 8080 并口驱动：初始化、画点、填充、字符/图片显示
│   │   ├── font_16x16.c/.h       16x16 点阵字库（温湿度/小猫/按钮文字等）
│   │   ├── cat_image.c/.h        32x32 像素小猫 RGB565 点阵
│   │   └── task_lcd.c/.h         显示任务：两个触摸按钮切换「温湿度」/「小猫」页面
│   ├── touch/                    【触摸模块】XPT2046 电阻触摸（软件模拟 SPI）
│   │   └── bsp_xpt2046.c/.h      PE0/PE2/PE3/PD13/PE4 触摸检测、12位坐标、校准映射
│   └── mpu6050/                  【六轴模块】MPU6050 软件 I2C + 晃动计步
│       ├── bsp_i2c.c/.h          PB13=SCL / PB12=SDA，开漏 SDA + 模块上拉
│       ├── bsp_mpu6050.c/.h      WHO_AM_I 校验、±2g 加速度原始值读取
│       └── task_mpu6050.c/.h     20ms 采样、加速度平方和阈值计步、串口 STEP 输出
│   ├── esp8266/                  【WiFi模块】板载 ESP8266 联网（USART3，AT 直连模式）
│   │   ├── bsp_esp8266.c/.h      PB10/PB11 USART3 115200 + PB8(EN)/PB9(RST) 控制（野火指南者板载）
│   │   ├── esp_at.c/.h           AT 驱动：复位/连 2.4G WiFi/TCP 透传（不拆跳帽、不烧模组）
│   │   ├── task_esp8266.c/.h     轻量 MQTT 客户端：2s 上报温湿度+步数、订阅 cmd、PING/LWT
│   │   └── wifi_config.h.example WiFi 名称/密码模板（复制为 wifi_config.h，已 gitignore）
│   ├── main.c                    早期主程序（蜂鸣器 SOS 单次播放）
│   ├── main_led.c                独立 LED 演示主程序
│   ├── main_sos.c                独立 SOS 演示主程序
│   ├── stm32f10x_it.c/.h         中断服务函数
│   └── stm32f10x_conf.h          标准外设库配置文件
├── Output/                       编译输出（hex/axf/o 等，已忽略，不入库）
└── Listing/                      链接 map / 汇编 lst（已忽略，不入库）
```

## 模块设计说明（按键控制版）

采用「底层驱动 bsp → 应用层 app → 主程序调度」三层模块化设计，文件按职责分在五个目录：
- `User/keyctrl/`：按键检测 + 软件延时 + 主程序调度
- `User/led/`：RGB LED 底层驱动 + LED 应用状态机
- `User/beep/`：蜂鸣器底层驱动 + 蜂鸣器应用状态机
- `User/usart/`：USART1 串口底层驱动 + 串口应用层
- `User/systick/`：SysTick 定时器精准时基（**本版起启用定时器**）
- `User/dht11/`：DHT11 单总线驱动 + 温湿度串口上报应用
- `User/lcd/`：ILI9341 液晶驱动 + 点阵字库 + 显示任务（FreeRTOS 版）

按键由 **EXTI 外部中断 + NVIC** 触发；**时序由 SysTick 硬件定时器精准驱动**：
72MHz / 72000 = 1ms 中断，`SysTick_GetTick()` 提供毫秒时间戳，
LED 每 500ms 换一色、SOS 节奏均基于它，精准不受主循环负载影响。

按键中断设计（内聚在 `bsp_key.c`）：K1=PA0→EXTI0→`EXTI0_IRQn`，K2=PC13→EXTI13→`EXTI15_10_IRQn`，
双边沿触发以兼容自动极性识别；中断服务函数只置事件标志并清挂起位，
主循环 `KEY_Scan()` 读标志后做 20ms 软件消抖 + 电平复核，长按只触发一次。
FWLB 组已加入 `stm32f10x_exti.c` 提供 EXTI 库支持。

| 目录 | 层级 | 文件 | 作用 |
|------|------|------|------|
| keyctrl | 底层 | bsp_delay | volatile 空循环实现 ms 延时，供按键消抖与主循环节拍使用 |
| keyctrl | 底层 | bsp_key | 按键 GPIO + EXTI/NVIC 中断初始化；上电采样空闲电平自动适配高/低有效；中断置事件标志，主循环 20ms 软件消抖 + 电平复核；长按只触发一次 |
| led | 底层 | bsp_rgbled | PB0/PB1/PB5 推挽输出；共阳极低电平点亮；7 色枚举与设置 |
| beep | 底层 | bsp_buzzer | PA8 推挽输出控制有源蜂鸣器 |
| usart | 底层 | bsp_usart | PA9/PA10 USART1，115200-8-N-1；RX 中断写环形缓冲，主循环取用 |
| systick | 底层 | bsp_systick | SysTick 定时器 1ms 精准中断；毫秒计数 + 精准延时，供 LED/蜂鸣器计时 |
| dht11 | 底层 | bsp_dht11 | PE6 单总线：20ms 起始信号、响应检测、40bit 位读取、校验和验证 |
| led | 应用层 | app_led | 7 色循环状态机：每 **500ms**（SysTick）换一色，红→绿→蓝→黄→品红→青→白；启停由串口 1/2 或 K1 控制 |
| beep | 应用层 | app_beep | SOS 状态机：三短·三长·三短，步骤表驱动（含 500ms 间隔），SysTick 精准计时；启停由串口 3/4 或 K2 控制 |
| usart | 应用层 | app_usart | 复位上报 "reset"；命令 1=灯亮循环 / 2=灯灭 / 3=蜂鸣器响 / 4=蜂鸣器停；非命令字符只回显 |
| dht11 | 应用层 | app_dht11 | 每 2s 调用一次 DHT11_Read()，成功后经 USART1 发送 `DHT11 Temp:xxC Humi:xx%` |
| keyctrl | 主程序 | main_key | 模块初始化、扫描按键、调用各 Process 函数、SysTick 1ms 节拍 |

串口设计（野火多功能调试助手）：USART1 挂在 PA9(TX)/PA10(RX)，**波特率 115200**、8 数据位、1 停止位、无校验。
程序每次上电/按 RESET 键复位后，初始化完立即向电脑发送 `reset\r\n`；
之后电脑发命令字符（收到一串只取最后一个字符），板子执行并回发该字符确认：

| 输入 | 动作 |
|------|------|
| `1` | LED 七色循环开启，每色精准 500ms，一直循环 |
| `2` | LED 熄灭 |
| `3` | 蜂鸣器开启（SOS 节奏），一直响 |
| `4` | 蜂鸣器关闭 |

非命令字符（如 `123456` 取最后字符 `6`）只回显、不动作。接收用 USART1 中断（`USART1_IRQn`）+ 环形缓冲，
FWLB 组已加入 `stm32f10x_usart.c`。K1/K2 按键仍可独立翻转 LED/蜂鸣器。

DHT11 每 2s 读取一次，成功时串口输出：
```
DHT11 Temp:25C Humi:50%
```
校验失败或传感器无响应时输出 `DHT11 Error`。读取过程会阻塞约 25ms，不影响 LED/蜂鸣器的秒级状态机。

Keil 主工程 `iSO-STM32.uvprojx` 左侧分为 STARTUP / CMSIS / FWLB / USER / BSP 五个文件组：
- **USER 组**：各模块的应用层与主程序——main_key.c、bsp_key.c/.h、app_led.c/.h、app_beep.c/.h、app_usart.c/.h、app_dht11.c/.h。
- **BSP 组**：各模块的底层驱动——bsp_delay.c/.h、bsp_rgbled.c/.h、bsp_buzzer.c/.h、bsp_usart.c/.h、bsp_systick.c/.h、bsp_dht11.c/.h。
  底层驱动必须留在工程里参与编译（应用层调用了它们的函数），因此单独归到 BSP 组，不混在 USER 里。
磁盘上按 `User/keyctrl`、`User/led`、`User/beep`、`User/usart`、`User/systick`、`User/dht11` 六个目录模块化存放，与 Keil 分组是两种组织维度。
编译器 IncludePath 已包含 `..\..\User\keyctrl`、`..\..\User\led`、`..\..\User\beep`、`..\..\User\dht11`，
跨模块头文件（如 main_key.c 引用 app_led.h）可直接按文件名包含。

两个应用状态机相互独立，可同时运行；按 K1 只影响 LED，按 K2 只影响蜂鸣器。

## 功能说明

按键控制工程（iSO-STM32.uvprojx / KEY.uvprojx，两者功能相同）：
- 上电默认：LED 熄灭、蜂鸣器静音。
- 按 K1(PA0)：LED 启动七色循环（立刻亮红灯）；再按一次熄灭。
- 按 K2(PC13)：蜂鸣器播放 SOS；再按一次停止。
- 两者互不影响，可同时工作。

串口功能（野火多功能调试助手）：
- 串口参数：COM 口按设备管理器实际号（本机 COM4），**115200**、8 数据位、1 停止位、无校验、无流控。
- 每次上电/按板子 RESET 键复位后，调试助手接收区会收到一行 `reset`，表示程序已启动。
- 在发送区输入命令并发送（收到一串只取最后一个字符）：
  `1` 灯亮（七色循环，每色精准 500ms，一直亮）、`2` 灯灭、`3` 蜂鸣器响（一直响）、`4` 蜂鸣器停；
  板子会回发该字符确认。输入非命令字符（如 `123456` 取 `6`）只回显、不动作。
- DHT11：PE6 单总线，3.3V 供电，每 2s 通过串口上报一次温度/湿度，带校验。

## DHT11 接线与调试要点

接线（DHT11 模块按常见 3 脚/4 脚模块）：

| DHT11 | 指南者开发板 |
|-------|--------------|
| VCC | 3.3V |
| GND | GND |
| DATA | PE6 |
| NC（4 脚模块） | 悬空 |

DATA 与 VCC 之间必须接 **4.7K 上拉电阻**（多数 DHT11 模块已板载；若用裸传感器需外接）。
驱动代码在起始信号后把 PE6 切为内部上拉输入读取，内部上拉仅作辅助，不能替代外部 4.7K 上拉。

调试要点：
- 串口助手设置 115200-8-N-1，复位后先收到 `reset`，最多 2s 后收到温湿度行。
- 一直收到 `DHT11 Error`：先查 VCC/GND/DATA 是否接反、上拉电阻是否焊接、PE6 是否被其它外设占用。
- 读数跳动或校验失败：缩短杜邦线、DATA 远离 PWM/蜂鸣器走线，必要时在 DATA 与 GND 间并 100nF 滤波电容。
- 温湿度小数位固定显示整数：DHT11 分辨率本身为 1℃，小数字节通常为 0，代码只取整数字节。
- 微秒时序基于 Cortex-M3 的 DWT->CYCCNT 32 位周期计数器（DHT11_Init 中使能 TRCENA/CYCCNTENA），不依赖 SysTick，避免与 FreeRTOS 的 1ms tick 重载边界冲突导致延时死循环；72MHz 下不受编译优化影响。

## ILI9341 液晶显示（新增）

屏幕为野火指南者配套 3.2 寸 ILI9341（240x320），走 **FSMC Bank1 NE1** 16 位并口，无需额外 SPI 接线，直接插开发板液晶排座即可：

| 信号 | FSMC/引脚 | 说明 |
|------|-----------|------|
| D0~D15 | FSMC 数据线（PD/PE） | 16 位并口数据 |
| RS (A16) | PD11 | 命令/数据选择 |
| CS (NE1) | PD7 | 片选 |
| RD / WR | PD4 / PD5 | 读/写控制 |
| RST | PE1 | 复位 |
| BL | PD12 | 背光（初始化时点亮） |

显示内容：蓝底白字标题「当前环境」，下方两个触摸按钮「温湿度」和「小猫」：
- 点「温湿度」→ 青色「温度：」「湿度：」+ 黄色实时数值与单位（℃ / %），DHT11 每 2s 更新，数值变化时刷新。
- 点「小猫」→ 32×32 像素小猫头像放大 3 倍显示（橙色猫脸）。
- 当前选中的按钮高亮（蓝底白字），未选中为灰底黑字。串口上报照常保留。

触摸接线（电阻屏 XPT2046，与屏共用排座，软件模拟 SPI，不占硬件 SPI）：
| 触摸信号 | 指南者引脚 |
|---|---|
| DCLK | PE0 |
| DIN | PE2 |
| DOUT | PE3 |
| CS# | PD13 |
| PENIRQ | PE4 |

触摸校准（重要）：`bsp_xpt2046.h` 里的 `TP_X_MIN/MAX`、`TP_Y_MIN/MAX` 是原始 AD 范围（默认 300~3900），`TP_SWAP_XY`/`TP_MIRROR_X`/`TP_MIRROR_Y` 是方向。若点按钮无反应或错位，用 `XPT2046_ReadRaw()` 读原始值调整范围，翻转对应镜像宏即可。

注意事项：
- 屏幕需插在 **FSMC 液晶接口**（不是 SPI 屏），方向由 `LCD_CMD_ADDR/DATA_ADDR`（0x60000000 / 0x60020000）决定。
- 显示方向由 `bsp_ili9341_lcd.h` 的 `LCD_MADCTL` 宏控制（写入 0x36 寄存器），当前逐个排查中：**`0x68`（D:1，仅 MX 翻转）**。位含义：位7 MY=行镜像、位6 MX=列镜像、位5 MV=横竖屏互换、位3 BGR=颜色顺序；四档轮换值：D:0=`0x28`、D:1=`0x68`、D:2=`0xE8`、D:3=`0xA8`，已排除 D:0。红蓝反去掉 `0x08`、横竖反去掉 `0x20`。
- 字符写入用 16×16 区域窗口（`LCD_SetWindow`），必须先设窗口再连续写 GRAM，否则字符会错乱。
- 字库为 16x16 点阵，仅含界面用到的汉字/数字/符号；显示新字符需在 `User/lcd/font_16x16.c` 补充字模。

## FreeRTOS 版本（新增）

工程 `Project/RVMDK（uv4）/FreeRTOS.uvprojx` 是 RTOS 管理版本，输出 `Output/Hex_FreeRTOS.hex`。
用 FreeRTOS V10.5.1 内核（源码在 `FreeRTOS/`，port 为 `portable/RVDS/ARM_CM3`，堆管理 `heap_4.c`）。
**主工程 `iSO-STM32.uvprojx` 已切换为 FreeRTOS 版本**（左侧组：STARTUP / CMSIS / FWLB / FreeRTOS / BSP / USER；内核、移植层和全部任务已融合在同一个 `FreeRTOS` 组下），
编译输出 `Output/Hex_ZH.hex`，mcuisp 指向它，可直接下载。
独立的 `FreeRTOS.uvprojx` 内容相同，输出 `Hex_FreeRTOS.hex`。

裸机（无 OS）版本另存为 `BareMetal.uvprojx`，输出 `Output/Hex_BareMetal.hex`；
`KEY.uvprojx` 也是裸机版副本。四者互不覆盖，按需选用。

任务划分（源码在 `User/freertos/tasks/`）：

| 任务 | 优先级 | 功能 |
|------|--------|------|
| Task_LED | 2 | 事件位 `EVT_LED_RUN` 置位时七色循环，每色 500ms |
| Task_BEEP | 2 | 事件位 `EVT_BEEP_RUN` 置位时循环播放 SOS |
| Task_KEY | 3 | 5ms 周期扫描 K1/K2，翻转对应事件位 |
| Task_USART | 3 | 复位上报，命令 1/2/3/4 设置/清除事件位，回发字符 |
| Task_DHT11 | 2 | 每 2s 读取温湿度，经串口互斥锁上报，并写入全局 `g_dht11Data` |
| Task_LCD | 2 | 轮询 XPT2046 触摸，两个按钮切换「温湿度」/「小猫」页面，值变化时刷新显示 |

任务间通过事件组 `g_events` 同步；串口由互斥锁 `g_uartMutex` 保护，避免多任务同时发送时字符交错。
DHT11 与 LCD 任务通过全局 `g_dht11Data`（temp/humi/valid，见 `rtos_common.h`）共享数据。
SysTick 由 FreeRTOS 内核接管（1ms tick），裸机的 `bsp_systick.c` 不参与本工程编译；
`bsp_dht11.c` 的微秒延时用 `DWT->CYCCNT` 硬件周期计数器，不再依赖 `bsp_systick.c` 或 SysTick（避免与 RTOS tick 冲突）；`Task_DHT11` 读取时进入临界区保护单总线时序，启动打印 `DHT11 Task Start`，失败打印 `DHT11 Error:N`（N 为失败步骤码）。

启动后串口先收到 `reset` 和 `FreeRTOS Ready`，之后每 2s 上报温湿度；
K1/K2 和命令 1/2/3/4 的功能与裸机版本一致。

编译：用 Keil 打开 `FreeRTOS.uvprojx`，F7 编译；下载时在 mcuisp 里选择 `Output/Hex_FreeRTOS.hex`。

## 编译与下载

1. 用 Keil uVision5 打开 `Project/RVMDK（uv4）/iSO-STM32.uvprojx`（路径含中文全角括号，注意编码）。
2. 按 F7 编译，确认 0 Error / 0 Warning；hex 输出到 `Output/Hex_ZH.hex`（KEY.uvprojx 则输出 KEY_FW.hex，两者内容相同）。
3. 开发板 USB-MINI 口接电脑，在设备管理器中确认串口号（本机为 COM4）。
4. 用 mcuisp / FlyMcu 选择 hex 文件，波特率 115200，DTR/RTS 选择
   「DTR 低电平复位，RTS 高电平进 BootLoader」，点击开始编程。
   - mcuisp 配置已指向 `Output/Hex_ZH.hex`，直接用主工程编译即可，无需手动复制文件。
5. 下载成功后程序自动从 0x08000000 开始运行。

## MPU6050 接线与计步说明

接线（GY-521 模块，AD0 接 GND）：

| MPU6050 | 指南者开发板 |
|---|---|
| VCC | 3.3V（**不要接 5V**） |
| GND | GND |
| SCL | PB13 |
| SDA | PB12 |
| AD0 | GND（地址 0x68；接 3.3V 则为 0x69） |
| INT | 悬空（当前用轮询） |

- 不用 PB6/PB7：那是硬件 I2C1，PB7 与 FSMC_NADV 复用，会和 LCD 冲突。
- 软件 I2C 引脚集中在 `bsp_i2c.h` 顶部 4 个宏，换接口只改宏定义。
- 计步为基础效果：20ms 采样三轴加速度，平方和偏离 1g 超过阈值算一次晃动，回到静止区间计一步，最小间隔 220ms；**不做步态识别**，晃开发板即可计步。
- 步数在 LCD「温湿度」页底部横条显示（`STEP:` + 数字），每次计步串口也输出 `STEP:n`。
- 启动串口应打印 `FreeRTOS Ready STEP-v1`，随后 `MPU6050 Ready`；若打印 `MPU6050 Init FAIL`，检查接线和上拉。

## MQTT 实时看板（`tools/mqtt/`）

两条上网路径任选其一，**主题、JSON、看板完全一致**：

1. **板载 ESP8266 直接联网（当前默认，推荐，脱机）**：不拆跳帽、不烧 ESP8266。STM32 通过 USART3 直接驱动模组出厂 AT 固件连 2.4GHz WiFi 和 `broker.emqx.io:1883`，并内置轻量 MQTT 客户端（上报温湿度/步数、订阅命令、ACK、LWT）。STM32 关键词：`AT+CWMODE=1`→`AT+CWJAP`→`AT+CIPMODE=1`→`AT+CIPSTART`→`AT+CIPSEND`，之后透传 MQTT 报文。WiFi 凭据放在本地 `User/esp8266/wifi_config.h`（已 gitignore，参考 `wifi_config.h.example`）。说明见 `tools/esp8266/README.md`。
2. **USB 串口 + 电脑网关（备用）**：板子 USB 接电脑，`gateway.py` 把串口数据转发到 Broker。使用板载联网时请关闭 `gateway.py`，避免同一主题重复发布；ESP8266 采用 AT 直连模式时不能再给它烧 Arduino 固件（两者互斥）。

| 文件 | 说明 |
|---|---|
| `gateway.py` | 读板子串口（`DHT11 Temp:..` / `STEP:..`），发到 `smartband/bracelet01/data`；订阅 `.../cmd` 把 1/2/3/4 写回串口控制 LED/蜂鸣器，并回 ack |
| `dashboard.html` | 单文件网页看板（零依赖），显示温度/湿度/步数与趋势图，区分 Broker 连接与设备在线状态 |
| `serve.py` | 本机 HTTP 服务，供手机通过局域网访问看板 |
| `run_all.py` | 一键启动网关 + HTTP 服务并打开浏览器 |
| `virtual_device.py` | 无板子时模拟设备数据，用于测试看板 |

- Broker：`broker.emqx.io`（TCP 1883 / WebSocket `wss://broker.emqx.io:8084/mqtt`）
- 在线看板（电脑/手机）：`https://smartband-dashboard.app.workbuddy.host/?sharecode=3SHCWTRBRE`
- 局域网看板：`http://<电脑当前IP>:8000/dashboard.html`（手机与电脑同一 WiFi；电脑 IP 随网络变化，以 `serve.py` 打印为准）
- 主题：`smartband/<device-id>/data|cmd|status|ack`（默认 device-id=`bracelet01`）
- 详细方案见 `docs/MQTT接入方案.md`。

### ESP8266 联网实现（STM32 内置 AT + 轻量 MQTT）

| 阶段 | 内容 | 说明 |
|---|---|---|
| AT 初始化 | `AT`→`ATE0`→`AT+GMR`→`AT+CWMODE=1`→`AT+CWJAP="SSID","PWD"` | 每阶段失败在串口打印 `ESP: [AT]/[WiFi] ...` 原因 |
| TCP 透传 | `AT+CIPMUX=0`→`AT+CIPMODE=1`→`AT+CIPSTART="TCP","broker.emqx.io",1883`→`AT+CIPSEND` | 等到 `>` 后 USART3 即 MQTT 原始字节流 |
| MQTT 上行 | 每 2s 发 `smartband/bracelet01/data`：`{"temp":..,"humi":..,"steps":..}` | DHT11 无效时不上报 |
| MQTT 下行 | 订阅 `smartband/bracelet01/cmd`，收到 1/2/3/4 控制 LED/蜂鸣器并回 `.../ack` | 串口打印 `ESP CMD:x` |
| 在线保持 | 连接带 LWT（`status=offline`），连上发 `online`(retain)；每 20s PINGREQ，8s 无响应自动复位 ESP 重连 | 重置后串口有 `ESP: [WiFi] connected` / `[MQTT] connected` 等日志 |

## 备注

- 蜂鸣器驱动为有源蜂鸣器，只需给电即响，无需 PWM。
- RGB LED 为共阳极，GPIO 输出低电平点亮。
- 按键电路：节点经 4.7K 下拉到地，按键另一端接 3V3，因此按下为高电平；104 电容用于硬件消抖。
- 早期 `beep/`、`led/` 目录下的驱动使用阻塞延时或 SysTick，保留了从简单到模块化的演进过程，供学习对比。
