/**
  ******************************************************************************
  * @file    bsp_key.h
  * @brief   独立按键驱动模块头文件（野火指南者 KEY1/KEY2）
  * @note    原理图依据：野火_指南者原理图_2020-05-06.pdf 第 2 页「按键」电路
  *          KEY1 -> PA0，KEY2 -> PC13，均经 1K 电阻接按键节点；
  *          该节点经 4.7K 电阻下拉到 GND，按键另一端接 3V3。
  *          本模块在上电时自动采样“空闲电平”，因此无论按键是高电平有效
  *          还是低电平有效，只要按下后电平发生变化即可识别，避免极性写死。
  ******************************************************************************
  */
#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*==================== 第 1 步：按键引脚宏 ====================*/
#define KEY1_GPIO_PORT    GPIOA
#define KEY1_GPIO_CLK     RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN     GPIO_Pin_0     /* KEY1 = PA0 */

#define KEY2_GPIO_PORT    GPIOC
#define KEY2_GPIO_CLK     RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN     GPIO_Pin_13    /* KEY2 = PC13 */

/*==================== 第 2 步：读按键原始电平 ====================*/
/* 原理图：4.7K 下拉到 GND，按键另一端接 3V3；按下后节点接 3V3 为高 */
#define KEY1_IS_DOWN()    (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) != 0)
#define KEY2_IS_DOWN()    (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) != 0)

/*==================== 第 3 步：按键返回值 ====================*/
#define KEY_NONE          0     /* 无按键 */
#define KEY1_DOWN         1     /* K1 被按下（电平相对空闲发生变化） */
#define KEY2_DOWN         2     /* K2 被按下（电平相对空闲发生变化） */

/*==================== 第 4 步：对外函数声明 ====================*/
void     KEY_GPIO_Config(void);  /* 初始化 PA0 / PC13，并采样空闲电平 */
uint8_t  KEY_Scan(void);         /* 扫描按键，返回一次按下事件（带软件消抖） */

#endif /* __BSP_KEY_H */
