/**
  ******************************************************************************
  * @file    bsp_beep.c
  * @brief   野火「指南者」开发板蜂鸣器驱动源文件（标准库版）
  *          功能：响 / 不响 + 两短一长提示音
  ******************************************************************************
  */

#include "bsp_beep.h"

/**
  * @brief  第 1 步：蜂鸣器 GPIO 初始化
  *         ① 开 GPIOA 时钟  ② 配置 PA8 为 50MHz 推挽输出  ③ 上电默认不响
  * @param  无
  * @retval 无
  */
void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* ① 使能控制蜂鸣器的 GPIO 端口时钟 */
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    /* ② 选择引脚 PA8 */
    GPIO_InitStructure.GPIO_Pin = BEEP_GPIO_PIN;

    /* ③ 推挽输出：能主动输出高/低电平驱动 Q4 基极 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;

    /* ④ 输出速率 50MHz（蜂鸣器只需低速翻转，50MHz 为本工程常用配置） */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    /* ⑤ 调用库函数完成初始化 */
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    /* ⑥ 初始状态：拉低 PA8，Q4 截止，蜂鸣器不响 */
    BEEP_OFF();
}

/**
  * @brief  第 2 步：蜂鸣器「响」
  *         PA8 输出高电平 -> R19 限流 -> Q4 导通 -> BEEP1 得电发声
  * @param  无
  * @retval 无
  */
void BEEP_On(void)
{
    BEEP_ON();
}

/**
  * @brief  第 2 步：蜂鸣器「不响」
  *         PA8 输出低电平 -> Q4 截止 -> BEEP1 断电静音
  * @param  无
  * @retval 无
  */
void BEEP_Off(void)
{
    BEEP_OFF();
}

/**
  * @brief  第 3 步：毫秒级精确延时（SysTick 轮询方式）
  *         用 SysTick 24 位倒计数器计时，不依赖编译优化，1ms 就是 1ms。
  *         SystemCoreClock = 72MHz， so 1ms = 72000 个时钟脉冲。
  * @param  ms  延时毫秒数（1~65535）
  * @retval 无
  */
void BEEP_Delay_ms(uint16_t ms)
{
    uint32_t i;

    for (i = 0; i < ms; i++)
    {
        /* 装载 1ms 计数值：72MHz / 1000 = 72000，减 1 是因为从 0 开始计数 */
        SysTick->LOAD = (72000 - 1);
        SysTick->VAL  = 0;

        /* 使能 SysTick，CLKSOURCE=1 选 HCLK(72MHz)，不开中断（轮询 COUNTFLAG） */
        SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk;

        /* 等待计数到 0，COUNTFLAG 置 1 */
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0)
        {
        }

        /* 关闭 SysTick，为下一次延时做准备 */
        SysTick->CTRL = 0;
    }
}

/**
  * @brief  第 4 步：两短一长提示音 —— 滴、滴、滴————
  *         节奏：短响 100ms + 停 300ms + 短响 100ms + 停 300ms + 长响 400ms + 停 500ms
  *         间隔已拉长，三声之间更分明。
  * @param  无
  * @retval 无
  */
void BEEP_TwoShortOneLong(void)
{
    /* 第 1 声：短 —— 响 100ms，停 300ms */
    BEEP_On();
    BEEP_Delay_ms(100);
    BEEP_Off();
    BEEP_Delay_ms(300);

    /* 第 2 声：短 —— 响 100ms，停 300ms */
    BEEP_On();
    BEEP_Delay_ms(100);
    BEEP_Off();
    BEEP_Delay_ms(300);

    /* 第 3 声：长 —— 响 400ms，停 500ms（作为本轮结束间隔） */
    BEEP_On();
    BEEP_Delay_ms(400);
    BEEP_Off();
    BEEP_Delay_ms(500);
}

/**
  * @brief  SOS 求救信号 —— 三短、三长、三短（摩尔斯电码 ... --- ...）
  *         节奏：短响 100ms，长响 400ms，同字母内间隔 200ms，字母间间隔 500ms，
  *               一轮结束停顿 800ms。
  * @param  无
  * @retval 无
  */
void BEEP_SOS(void)
{
    /* S = 三短 ... */
    BEEP_On();
    BEEP_Delay_ms(100);
    BEEP_Off();
    BEEP_Delay_ms(200);
    BEEP_On();
    BEEP_Delay_ms(100);
    BEEP_Off();
    BEEP_Delay_ms(200);
    BEEP_On();
    BEEP_Delay_ms(100);
    BEEP_Off();
    BEEP_Delay_ms(500);   /* 字母间间隔 */

    /* O = 三长 --- */
    BEEP_On();
    BEEP_Delay_ms(400);
    BEEP_Off();
    BEEP_Delay_ms(200);
    BEEP_On();
    BEEP_Delay_ms(400);
    BEEP_Off();
    BEEP_Delay_ms(200);
    BEEP_On();
    BEEP_Delay_ms(400);
    BEEP_Off();
    BEEP_Delay_ms(500);   /* 字母间间隔 */

    /* S = 三短 ... */
    BEEP_On();
    BEEP_Delay_ms(100);
    BEEP_Off();
    BEEP_Delay_ms(200);
    BEEP_On();
    BEEP_Delay_ms(100);
    BEEP_Off();
    BEEP_Delay_ms(200);
    BEEP_On();
    BEEP_Delay_ms(100);
    BEEP_Off();
    BEEP_Delay_ms(800);   /* 本轮结束停顿 */
}

/*********************************END OF FILE**********************************/
