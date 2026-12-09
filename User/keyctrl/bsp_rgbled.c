/**
  ******************************************************************************
  * @file    bsp_rgbled.c
  * @brief   RGB LED 底层驱动模块源文件
  ******************************************************************************
  */

#include "bsp_rgbled.h"

/**
  * @brief  第 1 步：RGB LED GPIO 初始化（默认全灭）
  */
void RGBLED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RGBLED_R_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = RGBLED_R_GPIO_PIN | RGBLED_G_GPIO_PIN | RGBLED_B_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    RGBLED_Off();
}

/**
  * @brief  第 2 步：设置颜色（先全灭再点亮，避免串色；低电平亮）
  */
void RGBLED_SetColor(RGBLED_Color_TypeDef color)
{
    RGBLED_R_OFF();
    RGBLED_G_OFF();
    RGBLED_B_OFF();

    switch (color)
    {
        case RGBLED_RED:      RGBLED_R_ON();                   break;
        case RGBLED_GREEN:    RGBLED_G_ON();                   break;
        case RGBLED_BLUE:     RGBLED_B_ON();                   break;
        case RGBLED_YELLOW:   RGBLED_R_ON(); RGBLED_G_ON();    break;
        case RGBLED_MAGENTA:  RGBLED_R_ON(); RGBLED_B_ON();    break;
        case RGBLED_CYAN:     RGBLED_G_ON(); RGBLED_B_ON();    break;
        case RGBLED_WHITE:    RGBLED_R_ON(); RGBLED_G_ON(); RGBLED_B_ON(); break;
        default:                                               break;
    }
}

/**
  * @brief  第 3 步：全部熄灭
  */
void RGBLED_Off(void)
{
    RGBLED_R_OFF();
    RGBLED_G_OFF();
    RGBLED_B_OFF();
}
