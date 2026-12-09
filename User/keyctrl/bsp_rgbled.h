/**
  ******************************************************************************
  * @file    bsp_rgbled.h
  * @brief   RGB LED 底层驱动模块头文件（野火指南者，共阳极）
  * @note    D3 共阳极 RGB LED，公共端接 3V3：
  *          PB1 -> 红(R)，PB0 -> 绿(G)，PB5 -> 蓝(B)
  *          共阳极 => GPIO 输出低电平点亮，高电平熄灭。
  * @note    本模块只负责"设颜色/熄灭"等底层动作，不含循环逻辑，
  *          循环节奏由应用层 app_led.c 管理（分层设计）。
  ******************************************************************************
  */
#ifndef __BSP_RGBLED_H
#define __BSP_RGBLED_H

#include "stm32f10x.h"

/*==================== 第 1 步：引脚宏 ====================*/
#define RGBLED_R_GPIO_PORT   GPIOB
#define RGBLED_R_GPIO_CLK    RCC_APB2Periph_GPIOB
#define RGBLED_R_GPIO_PIN    GPIO_Pin_1    /* 红 R */

#define RGBLED_G_GPIO_PORT   GPIOB
#define RGBLED_G_GPIO_CLK    RCC_APB2Periph_GPIOB
#define RGBLED_G_GPIO_PIN    GPIO_Pin_0    /* 绿 G */

#define RGBLED_B_GPIO_PORT   GPIOB
#define RGBLED_B_GPIO_CLK    RCC_APB2Periph_GPIOB
#define RGBLED_B_GPIO_PIN    GPIO_Pin_5    /* 蓝 B */

/*==================== 第 2 步：亮灭底层宏（低电平亮） ====================*/
#define RGBLED_R_ON()        GPIO_ResetBits(RGBLED_R_GPIO_PORT, RGBLED_R_GPIO_PIN)
#define RGBLED_R_OFF()       GPIO_SetBits(RGBLED_R_GPIO_PORT, RGBLED_R_GPIO_PIN)
#define RGBLED_G_ON()        GPIO_ResetBits(RGBLED_G_GPIO_PORT, RGBLED_G_GPIO_PIN)
#define RGBLED_G_OFF()       GPIO_SetBits(RGBLED_G_GPIO_PORT, RGBLED_G_GPIO_PIN)
#define RGBLED_B_ON()        GPIO_ResetBits(RGBLED_B_GPIO_PORT, RGBLED_B_GPIO_PIN)
#define RGBLED_B_OFF()       GPIO_SetBits(RGBLED_B_GPIO_PORT, RGBLED_B_GPIO_PIN)

/*==================== 第 3 步：7 色枚举 ====================*/
typedef enum
{
    RGBLED_RED = 0,      /* 红   R       */
    RGBLED_GREEN,        /* 绿   G       */
    RGBLED_BLUE,         /* 蓝   B       */
    RGBLED_YELLOW,       /* 黄   R+G     */
    RGBLED_MAGENTA,      /* 品红 R+B     */
    RGBLED_CYAN,         /* 青   G+B     */
    RGBLED_WHITE,        /* 白   R+G+B   */
    RGBLED_COLOR_NUM     /* 总数 = 7 */
} RGBLED_Color_TypeDef;

/*==================== 第 4 步：对外函数声明 ====================*/
void RGBLED_GPIO_Config(void);                       /* 初始化，默认全灭 */
void RGBLED_SetColor(RGBLED_Color_TypeDef color);    /* 设为指定颜色 */
void RGBLED_Off(void);                               /* 全部熄灭 */

#endif /* __BSP_RGBLED_H */
