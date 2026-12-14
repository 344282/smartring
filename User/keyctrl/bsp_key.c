/**
  ******************************************************************************
  * @file    bsp_key.c
  * @brief   独立按键驱动模块源文件
  *          功能：K1(PA0)/K2(PC13) 初始化 + EXTI 中断触发 + 自动极性识别
  * @note    原理图：节点经 4.7K 下拉到 GND，按键另一端接 3V3
  *          为兼容不同板子/不同焊接方向，本模块不再写死“高电平有效”，
  *          而是在初始化时采样空闲电平，之后“电平离开空闲态”即认为按下。
  *
  *          中断设计（本次加入）：
  *          - K1=PA0 -> EXTI0  -> EXTI0_IRQn
  *          - K2=PC13 -> EXTI13 -> EXTI15_10_IRQn
  *          - EXTI 配置为“上升/下降沿都触发”，中断里只置事件标志、清挂起位；
  *          - 主循环 KEY_Scan() 读取事件标志，做 20ms 软件消抖 + 电平复核；
  *          - 全程不使用任何定时器（含 SysTick）。
  ******************************************************************************
  */

#include "bsp_key.h"
#include "bsp_delay.h"

/* 上电后采样到的空闲电平（0=空闲为低，1=空闲为高） */
static uint8_t s_key1_idle = 0;
static uint8_t s_key2_idle = 0;

/* 中断置位的“待处理边沿”事件标志（volatile，供中断与主循环共享） */
static volatile uint8_t s_key1_event = 0;
static volatile uint8_t s_key2_event = 0;

/**
 * @brief  把“原始电平”转换成“是否按下”
 * @param  raw   当前读到的引脚电平（0/1）
 * @param  idle  初始化时采样到的空闲电平（0/1）
 * @retval 1=按下（电平离开空闲态），0=松开
 */
static uint8_t KEY_Pressed(uint8_t raw, uint8_t idle)
{
    return (raw != idle) ? 1 : 0;
}

/**
 * @brief  第 1 步：按键 GPIO 初始化
 *         开时钟 -> PA0/PC13 配置为下拉输入 -> 延时后采样空闲电平
 * @param  无
 * @retval 无
 */
void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* ① 使能两个按键端口的时钟 */
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* ② 下拉输入：外部 4.7K 也已下拉到 GND，双保险 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    /* ③ KEY1 = PA0 */
    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    /* ④ KEY2 = PC13 */
    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);

    /* ⑤ 等电平稳定后采样空闲状态，自动适配高/低电平有效 */
    Delay_ms(50);
    s_key1_idle = KEY1_IS_DOWN() ? 1 : 0;
    s_key2_idle = KEY2_IS_DOWN() ? 1 : 0;

    s_key1_event = 0;
    s_key2_event = 0;
}

/**
 * @brief  第 2 步：EXTI + NVIC 中断初始化
 *         把 PA0 映射到 EXTI0、PC13 映射到 EXTI13，双边沿触发；
 *         使能 EXTI0_IRQn 与 EXTI15_10_IRQn 两个中断向量。
 * @note   必须在 KEY_GPIO_Config() 之后调用（先确定空闲电平，再开中断）。
 * @param  无
 * @retval 无
 */
void KEY_EXTI_NVIC_Config(void)
{
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* ① 使能 AFIO 时钟：GPIO 引脚映射到 EXTI 线必须开 AFIO */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);

    /* ② PA0 -> EXTI0，双边沿触发（按下/松开都进中断） */
    GPIO_EXTILineConfig(KEY1_EXTI_PORT_SRC, KEY1_EXTI_PIN_SRC);
    EXTI_InitStructure.EXTI_Line    = KEY1_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* ③ PC13 -> EXTI13，双边沿触发 */
    GPIO_EXTILineConfig(KEY2_EXTI_PORT_SRC, KEY2_EXTI_PIN_SRC);
    EXTI_InitStructure.EXTI_Line = KEY2_EXTI_LINE;
    EXTI_Init(&EXTI_InitStructure);

    /* ④ NVIC：使能 EXTI0 中断 */
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY1_IRQ_CHANNEL;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* ⑤ NVIC：使能 EXTI15_10 中断（PC13 所在向量） */
    NVIC_InitStructure.NVIC_IRQChannel                   = KEY2_IRQ_CHANNEL;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x01;
    NVIC_Init(&NVIC_InitStructure);

    /* ⑥ 清掉初始化阶段可能残留的挂起位，避免上电误触发 */
    EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
    EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
}

/**
 * @brief  EXTI0 中断服务函数：K1(PA0) 产生边沿
 * @note   中断里只置事件标志 + 清挂起位，消抖和按键判定交给主循环 KEY_Scan()
 */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        s_key1_event = 1;
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);
    }
}

/**
 * @brief  EXTI15_10 中断服务函数：K2(PC13) 产生边沿
 * @note   EXTI10~15 共用此向量，这里只处理 EXTI13
 */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        s_key2_event = 1;
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);
    }
}

/**
 * @brief  第 3 步：按键扫描（响应中断事件 + 软件消抖）
 *         中断置位事件标志后，本函数做 20ms 延时消抖并复核电平，
 *         只有“当前电平确实离开空闲态”才返回按下事件；
 *         松开沿产生的事件会被电平复核过滤掉，因此长按只触发一次。
 * @param  无
 * @retval KEY_NONE / KEY1_DOWN / KEY2_DOWN
 */
uint8_t KEY_Scan(void)
{
    uint8_t key = KEY_NONE;

    /*-------- K1 --------*/
    if (s_key1_event)
    {
        s_key1_event = 0;                 /* 先清事件，防止重复处理 */
        Delay_ms(20);                     /* 软件消抖（无定时器） */
        if (KEY_Pressed(KEY1_IS_DOWN() ? 1 : 0, s_key1_idle))
        {
            key = KEY1_DOWN;
        }
    }

    /*-------- K2 --------*/
    if (s_key2_event)
    {
        s_key2_event = 0;
        Delay_ms(20);
        if (KEY_Pressed(KEY2_IS_DOWN() ? 1 : 0, s_key2_idle))
        {
            key = KEY2_DOWN;
        }
    }

    return key;
}
