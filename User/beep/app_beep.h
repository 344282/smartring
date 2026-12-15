/**
  ******************************************************************************
  * @file    app_beep.h
  * @brief   蜂鸣器应用层模块头文件（非阻塞状态机：SOS 节奏 + 启停控制）
  * @note    启动后按 SOS 节奏（系统化 500ms 级间隔）循环，直到收到关闭命令。
  *          计时基于 SysTick 硬件定时器，精准不受主循环影响。
  ******************************************************************************
  */
#ifndef __APP_BEEP_H
#define __APP_BEEP_H

#include "stm32f10x.h"

void APP_BEEP_Init(void);      /* 初始化：静音、停止 */
void APP_BEEP_On(void);        /* 启动蜂鸣器（串口输入 3） */
void APP_BEEP_Off(void);       /* 关闭蜂鸣器静音（串口输入 4） */
void APP_BEEP_Toggle(void);    /* K2：翻转启动/停止 */
void APP_BEEP_Process(void);   /* 主循环调用：按 SysTick 节拍推进 SOS 节奏 */

#endif /* __APP_BEEP_H */
