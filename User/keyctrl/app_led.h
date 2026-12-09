/**
  ******************************************************************************
  * @file    app_led.h
  * @brief   LED 应用层模块头文件（非阻塞状态机：7 色循环 + 启停控制）
  * @note    K1 controls start/stop.  Every 1ms the main loop calls APP_LED_Process();
  *          the module counts ticks internally and never blocks the main loop.
  ******************************************************************************
  */
#ifndef __APP_LED_H
#define __APP_LED_H

#include "stm32f10x.h"

/* 每种颜色持续时间（毫秒），改这里调整变色快慢 */
#define APP_LED_COLOR_INTERVAL_MS   1000

void APP_LED_Init(void);      /* 初始化：熄灭、停止 */
void APP_LED_Toggle(void);    /* K1：翻转启动/停止 */
void APP_LED_Process(void);   /* 每 1ms 调用一次，推进 7 色循环 */

#endif /* __APP_LED_H */
