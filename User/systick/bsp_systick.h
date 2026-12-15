/**
  ******************************************************************************
  * @file    bsp_systick.h
  * @brief   SysTick 精准时基驱动头文件
  * @note    用 Cortex-M3 内核 SysTick 定时器产生 1ms 中断，硬件精准计时。
  *          系统时钟 72MHz（SYSCLK_FREQ_72MHz），重装载值 = 72MHz/1000 - 1。
  *          提供毫秒计数与基于毫秒的延时，供 LED 500ms 换色、蜂鸣器节奏使用。
  ******************************************************************************
  */
#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"

void     SysTick_Init(void);              /* 初始化 SysTick：1ms 中断 */
uint32_t SysTick_GetTick(void);           /* 返回上电以来经过的毫秒数 */
void     SysTick_Delay_ms(uint32_t ms);   /* 基于 SysTick 的精准毫秒延时 */

#endif /* __BSP_SYSTICK_H */
