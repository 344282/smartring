/**
  ******************************************************************************
  * @file    bsp_beep.h
  * @brief   野火「指南者」开发板蜂鸣器驱动头文件
  * @note    原理图依据：野火_指南者原理图_2020-05-06.pdf 第 3 页
  *          BEEP 网络 -> PA8 -> R19(1K) -> Q4(S8050,NPN) 基极
  *          Q4 发射极 -> GND，集电极 -> BEEP1 蜂鸣器 -> 3V3（D6 续流保护，R12 10K 下拉）
  *          因此：PA8 输出高电平 -> Q4 导通 -> 蜂鸣器响；低电平 -> 不响。
  ******************************************************************************
  */

#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/*==================== 第 1 步：硬件引脚宏定义 ====================*/
/* 只需改这 3 个宏即可把蜂鸣器移植到其他引脚 */
#define BEEP_GPIO_PORT        GPIOA
#define BEEP_GPIO_CLK         RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN         GPIO_Pin_8

/*==================== 第 2 步：响 / 不响 底层宏 ====================*/
/*
 * 极性开关：原理图分析结果是「高电平响」(BEEP_LEVEL_ON = 1)。
 * 如果你的板子实测「上电就一直响、节奏正好相反」，把下面的 1 改成 0 即可。
 */
#ifndef BEEP_LEVEL_ON
#define BEEP_LEVEL_ON         1
#endif

#if (BEEP_LEVEL_ON == 1)
#define BEEP_ON()             GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()            GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#else
#define BEEP_ON()             GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()            GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#endif

/*==================== 第 3 步：对外函数声明 ====================*/
void BEEP_GPIO_Config(void);      /* 初始化 PA8 为推挽输出，默认不响 */
void BEEP_On(void);               /* 蜂鸣器响  */
void BEEP_Off(void);              /* 蜂鸣器不响 */
void BEEP_Delay_ms(uint16_t ms);  /* 毫秒级软件延时（用于 rhythms） */
void BEEP_TwoShortOneLong(void);  /* 两短一长鸣叫（滴-滴-滴——） */
void BEEP_SOS(void);              /* SOS 求救信号（... --- ...） */

#endif /* __BSP_BEEP_H */

/*********************************END OF FILE**********************************/
