/**
  ******************************************************************************
  * @file    bsp_key.h
  * @brief   独立按键驱动模块头文件（野火指南者 KEY1/KEY2）
  * @note    原理图依据：野火_指南者原理图_2020-05-06.pdf 第 2 页「按键」电路
  *          KEY1 -> PA0，KEY2 -> PC13，均经 1K 电阻接按键节点；
  *          该节点经 4.7K 电阻下拉到 GND，按键另一端接 3V3。
  *          本模块在上电时自动采样“空闲电平”，因此无论按键是高电平有效
  *          还是低电平有效，只要按下后电平发生变化即可识别，避免极性写死。
  *
  *          触发方式：EXTI 外部中断（NVIC 管理），双边沿触发；
  *          中断服务函数只置事件标志，实际消抖与按键判定仍在 KEY_Scan() 中，
  *          全程不使用任何定时器（含 SysTick）。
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

/*==================== 第 2 步：EXTI / NVIC 宏 ====================*/
/* PA0 对应 EXTI0，中断向量 EXTI0_IRQn */
#define KEY1_EXTI_LINE        EXTI_Line0
#define KEY1_EXTI_PORT_SRC    GPIO_PortSourceGPIOA
#define KEY1_EXTI_PIN_SRC     GPIO_PinSource0
#define KEY1_IRQ_CHANNEL      EXTI0_IRQn

/* PC13 对应 EXTI13，与 EXTI10~15 共用中断向量 EXTI15_10_IRQn */
#define KEY2_EXTI_LINE        EXTI_Line13
#define KEY2_EXTI_PORT_SRC    GPIO_PortSourceGPIOC
#define KEY2_EXTI_PIN_SRC     GPIO_PinSource13
#define KEY2_IRQ_CHANNEL      EXTI15_10_IRQn

/*==================== 第 3 步：读按键原始电平 ====================*/
/* 原理图：4.7K 下拉到 GND，按键另一端接 3V3；按下后节点接 3V3 为高 */
#define KEY1_IS_DOWN()    (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) != 0)
#define KEY2_IS_DOWN()    (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) != 0)

/*==================== 第 4 步：按键返回值 ====================*/
#define KEY_NONE          0     /* 无按键 */
#define KEY1_DOWN         1     /* K1 被按下（电平相对空闲发生变化） */
#define KEY2_DOWN         2     /* K2 被按下（电平相对空闲发生变化） */

/*==================== 第 5 步：对外函数声明 ====================*/
void     KEY_GPIO_Config(void);       /* 初始化 PA0 / PC13，并采样空闲电平 */
void     KEY_EXTI_NVIC_Config(void);  /* 配置 EXTI 双边沿中断 + NVIC 使能 */
uint8_t  KEY_Scan(void);              /* 读取中断事件，软件消抖后返回一次按下事件 */

#endif /* __BSP_KEY_H */
