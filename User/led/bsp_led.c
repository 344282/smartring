/**
  ******************************************************************************
  * @file    bsp_led.c
  * @brief   野火「指南者」开发板 RGB 全彩 LED 驱动源文件（标准库版）
  *          功能：7 种颜色（红、绿、蓝、黄、品红、青、白）等间隔循环
  ******************************************************************************
  */

#include "bsp_led.h"

/**
  * @brief  第 1 步：RGB LED GPIO 初始化
  *         开 GPIOB 时钟 -> PB0/PB1/PB5 推挽输出 -> 默认全灭（共阳极输出高电平）
  * @param  无
  * @retval 无
  */
void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* ① 使能 GPIOB 时钟（三个引脚都在 GPIOB，开一次即可） */
    RCC_APB2PeriphClockCmd(LED_R_GPIO_CLK, ENABLE);

    /* ② 选择 PB0、PB1、PB5 三个引脚 */
    GPIO_InitStructure.GPIO_Pin = LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN;

    /* ③ 推挽输出：能主动输出高/低电平 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;

    /* ④ 输出速率 50MHz */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    /* ⑤ 完成初始化 */
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* ⑥ 初始状态：全部输出高电平 -> 全灭（共阳极低电平才亮） */
    LED_Off();
}

/**
  * @brief  第 2 步：设置 LED 为指定颜色
  *         共阳极：低电平亮、高电平灭。
  *         每种颜色先全部熄灭，再点亮需要的通道，避免串色。
  * @param  color  7 色枚举值（LED_Color_TypeDef）
  * @retval 无
  */
void LED_SetColor(LED_Color_TypeDef color)
{
    /* 先全部熄灭，保证切换干净 */
    LED_R_OFF();
    LED_G_OFF();
    LED_B_OFF();

    /* 按颜色点亮对应通道（低电平有效） */
    switch (color)
    {
        case LED_COLOR_RED:       /* 红：R */
            LED_R_ON();
            break;

        case LED_COLOR_GREEN:     /* 绿：G */
            LED_G_ON();
            break;

        case LED_COLOR_BLUE:      /* 蓝：B */
            LED_B_ON();
            break;

        case LED_COLOR_YELLOW:    /* 黄：R + G */
            LED_R_ON();
            LED_G_ON();
            break;

        case LED_COLOR_MAGENTA:   /* 品红：R + B */
            LED_R_ON();
            LED_B_ON();
            break;

        case LED_COLOR_CYAN:      /* 青：G + B */
            LED_G_ON();
            LED_B_ON();
            break;

        case LED_COLOR_WHITE:     /* 白：R + G + B */
            LED_R_ON();
            LED_G_ON();
            LED_B_ON();
            break;

        default:                  /* 非法值：全灭 */
            break;
    }
}

/**
  * @brief  第 3 步：全部熄灭
  * @param  无
  * @retval 无
  */
void LED_Off(void)
{
    LED_R_OFF();
    LED_G_OFF();
    LED_B_OFF();
}

/**
  * @brief  第 4 步：毫秒级精确延时（SysTick 轮询方式）
  *         与蜂鸣器驱动同一方案，不依赖编译优化。
  * @param  ms  延时毫秒数
  * @retval 无
  */
static void LED_Delay_ms(uint16_t ms)
{
    uint32_t i;

    for (i = 0; i < ms; i++)
    {
        SysTick->LOAD = (72000 - 1);   /* 72MHz / 1000 = 72000，1ms */
        SysTick->VAL  = 0;
        SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk;

        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0)
        {
        }

        SysTick->CTRL = 0;
    }
}

/**
  * @brief  第 5 步：7 色等间隔循环一次
  *         红 -> 绿 -> 蓝 -> 黄 -> 品红 -> 青 -> 白，每色保持 interval_ms 毫秒。
  *         跑完一轮后保持最后一色（白色）。
  * @param  interval_ms  每种颜色的持续时间（毫秒）
  * @retval 无
  */
void LED_ColorCycle(uint16_t interval_ms)
{
    uint8_t color;

    for (color = LED_COLOR_RED; color < LED_COLOR_NUM; color++)
    {
        LED_SetColor((LED_Color_TypeDef)color);
        LED_Delay_ms(interval_ms);
    }

    /* 一轮结束：保持白色（循环最后一色），不再熄灭 */
}

/*********************************END OF FILE**********************************/
