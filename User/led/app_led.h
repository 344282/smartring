/**
  ******************************************************************************
  * @file    app_led.h
  * @brief   LED 应用层模块头文件（非阻塞状态机：7 色循环 + 启停控制）
  * @note    启动后按 500ms 精准节拍循环 7 色，直到收到关闭命令。
  *          计时基于 SysTick 硬件定时器，不用阻塞延时。
  ******************************************************************************
  */
#ifndef __APP_LED_H
#define __APP_LED_H

#include "stm32f10x.h"

/* 每种颜色持续时间（毫秒），SysTick 精准计时 */
#define APP_LED_COLOR_INTERVAL_MS   500

void APP_LED_Init(void);      /* 初始化：熄灭、停止 */
void APP_LED_On(void);        /* 启动 LED 七色循环（串口输入 1） */
void APP_LED_Off(void);       /* 关闭 LED 熄灭（串口输入 2） */
void APP_LED_Toggle(void);    /* K1：翻转启动/停止 */
void APP_LED_Process(void);   /* 主循环调用：按 SysTick 节拍推进 7 色循环 */

#endif /* __APP_LED_H */
