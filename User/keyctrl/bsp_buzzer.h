/**
  ******************************************************************************
  * @file    bsp_buzzer.h
  * @brief   蜂鸣器底层驱动模块头文件（野火指南者，PA8）
  * @note    原理图：BEEP -> PA8 -> R19(1K) -> Q4(S8050,NPN) 基极，
  *          Q4 发射极接地，集电极接蜂鸣器到 3V3。
  *          故 PA8 高电平 -> Q4 导通 -> 响；低电平 -> 不响。
  * @note    本模块只负责"响/不响"底层动作，SOS 节奏由应用层 app_beep.c 管理。
  ******************************************************************************
  */
#ifndef __BSP_BUZZER_H
#define __BSP_BUZZER_H

#include "stm32f10x.h"

/*==================== 第 1 步：引脚宏 ====================*/
#define BUZZER_GPIO_PORT   GPIOA
#define BUZZER_GPIO_CLK    RCC_APB2Periph_GPIOA
#define BUZZER_GPIO_PIN    GPIO_Pin_8    /* PA8 */

/*==================== 第 2 步：响/不响底层宏（高电平响） ====================*/
#define BUZZER_ON()        GPIO_SetBits(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN)
#define BUZZER_OFF()       GPIO_ResetBits(BUZZER_GPIO_PORT, BUZZER_GPIO_PIN)

/*==================== 第 3 步：对外函数声明 ====================*/
void BUZZER_GPIO_Config(void);   /* 初始化 PA8，默认不响 */
void BUZZER_On(void);            /* 响 */
void BUZZER_Off(void);           /* 不响 */

#endif /* __BSP_BUZZER_H */
