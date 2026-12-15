/**
  ******************************************************************************
  * @file    bsp_systick.c
  * @brief   SysTick 精准时基驱动源文件
 * @note    SysTick_Config() 用 SystemCoreClock(72MHz)/1000 得到 1ms 中断；
 *          SysTick_Handler 内聚在本文件（覆盖启动文件弱定义），每 1ms 计数 +1。
 *          精准度由硬件定时器保证，不受主循环负载影响。
  ******************************************************************************
  */

#include "bsp_systick.h"

/* 上电以来的毫秒计数（volatile：中断与主循环共享） */
static volatile uint32_t s_tick = 0;

/**
 * @brief  初始化 SysTick：1ms 一次中断
 */
void SysTick_Init(void)
{
    /* SystemCoreClock = 72000000，/1000 = 72000 -> 1ms */
    if (SysTick_Config(SystemCoreClock / 1000) != 0)
    {
        while (1);   /* 配置失败：死循环等待排查 */
    }
}

/**
 * @brief  SysTick 中断服务函数（覆盖启动文件里的弱定义）
 *         每 1ms 进入一次，只做毫秒计数 +1，不处理业务逻辑
 */
void SysTick_Handler(void)
{
    s_tick++;
}

/**
 * @brief  返回上电以来经过的毫秒数
 */
uint32_t SysTick_GetTick(void)
{
    return s_tick;
}

/**
 * @brief  基于 SysTick 的精准毫秒延时（非阻塞式等待，靠硬件计数）
 */
void SysTick_Delay_ms(uint32_t ms)
{
    uint32_t start = s_tick;
    while ((s_tick - start) < ms)
    {
    }
}
