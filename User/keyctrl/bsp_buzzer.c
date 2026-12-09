/**
  ******************************************************************************
  * @file    bsp_buzzer.c
  * @brief   蜂鸣器底层驱动模块源文件
  ******************************************************************************
  */

#include "bsp_buzzer.h"

/**
  * @brief  第 1 步：蜂鸣器 GPIO 初始化（默认不响）
  */
void BUZZER_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BUZZER_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BUZZER_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BUZZER_GPIO_PORT, &GPIO_InitStructure);

    BUZZER_OFF();
}

/**
  * @brief  第 2 步：响
  */
void BUZZER_On(void)
{
    BUZZER_ON();
}

/**
  * @brief  第 3 步：不响
  */
void BUZZER_Off(void)
{
    BUZZER_OFF();
}
