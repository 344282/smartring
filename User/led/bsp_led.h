/**
  ******************************************************************************
  * @file    bsp_led.h
  * @brief   野火「指南者」开发板 RGB 全彩 LED 驱动头文件（标准库版）
  * @note    原理图依据：野火_指南者原理图_2020-05-06.pdf 第 2 页 LED 电路
  *          D3 为共阳极 RGB LED，公共端接 3V3：
  *            PB1 -> R44(100R) -> 红(R)
  *            PB0 -> R24(330R) -> 绿(G)
  *            PB5 -> R26(470R) -> 蓝(B)
  *          共阳极 => GPIO 输出低电平点亮，高电平熄灭。
  ******************************************************************************
  */

#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/*==================== 第 1 步：硬件引脚宏定义 ====================*/
#define LED_R_GPIO_PORT   GPIOB
#define LED_R_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_R_GPIO_PIN    GPIO_Pin_1    /* 红 R */

#define LED_G_GPIO_PORT   GPIOB
#define LED_G_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_G_GPIO_PIN    GPIO_Pin_0    /* 绿 G */

#define LED_B_GPIO_PORT   GPIOB
#define LED_B_GPIO_CLK    RCC_APB2Periph_GPIOB
#define LED_B_GPIO_PIN    GPIO_Pin_5    /* 蓝 B */

/*==================== 第 2 步：亮/灭底层宏（共阳极，低电平亮） ====================*/
#define LED_R_ON()        GPIO_ResetBits(LED_R_GPIO_PORT, LED_R_GPIO_PIN)
#define LED_R_OFF()       GPIO_SetBits(LED_R_GPIO_PORT, LED_R_GPIO_PIN)
#define LED_G_ON()        GPIO_ResetBits(LED_G_GPIO_PORT, LED_G_GPIO_PIN)
#define LED_G_OFF()       GPIO_SetBits(LED_G_GPIO_PORT, LED_G_GPIO_PIN)
#define LED_B_ON()        GPIO_ResetBits(LED_B_GPIO_PORT, LED_B_GPIO_PIN)
#define LED_B_OFF()       GPIO_SetBits(LED_B_GPIO_PORT, LED_B_GPIO_PIN)

/*==================== 第 3 步：7 种颜色枚举 ====================*/
typedef enum
{
    LED_COLOR_RED = 0,     /* 红   R       */
    LED_COLOR_GREEN,       /* 绿   G       */
    LED_COLOR_BLUE,        /* 蓝   B       */
    LED_COLOR_YELLOW,      /* 黄   R + G   */
    LED_COLOR_MAGENTA,     /* 品红 R + B   */
    LED_COLOR_CYAN,        /* 青   G + B   */
    LED_COLOR_WHITE,       /* 白   R + G + B */
    LED_COLOR_NUM          /* 颜色总数 = 7 */
} LED_Color_TypeDef;

/*==================== 第 4 步：对外函数声明 ====================*/
void LED_GPIO_Config(void);                    /* 初始化 PB0/PB1/PB5，默认全灭 */
void LED_SetColor(LED_Color_TypeDef color);    /* 设为指定颜色（7 色之一） */
void LED_Off(void);                            /* 全部熄灭 */
void LED_ColorCycle(uint16_t interval_ms);     /* 7 色等间隔循环一次 */

#endif /* __BSP_LED_H */

/*********************************END OF FILE**********************************/
