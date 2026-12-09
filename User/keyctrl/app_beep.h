/**
  ******************************************************************************
  * @file    app_beep.h
  * @brief   蜂鸣器应用层模块头文件（非阻塞状态机：SOS 求救信号 + 启停控制）
  * @note    K2 controls start/stop.  Every 1ms the main loop calls APP_BEEP_Process();
  *          the module counts ticks internally and never blocks the main loop.
  ******************************************************************************
  */
#ifndef __APP_BEEP_H
#define __APP_BEEP_H

#include "stm32f10x.h"

void APP_BEEP_Init(void);      /* 初始化：静音、停止 */
void APP_BEEP_Toggle(void);    /* K2：翻转启动/停止 */
void APP_BEEP_Process(void);   /* 每 1ms 调用一次，推进 SOS 节奏 */

#endif /* __APP_BEEP_H */
