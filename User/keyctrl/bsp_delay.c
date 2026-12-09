/**
  ******************************************************************************
  * @file    bsp_delay.c
  * @brief   纯软件延时模块源文件
  * @note    本工程禁用一切定时器（含 SysTick），故用 volatile 空循环实现延时。
  *          标定依据：72MHz 主频下，volatile uint32_t 递减循环 12000 次约 1ms。
  *          若节奏偏快/偏慢，调整下面 DELAY_1MS_COUNT 即可（不改动其它代码）。
  ******************************************************************************
  */

#include "bsp_delay.h"

/* 1ms 对应的空循环次数（72MHz 标定值，可按实测微调） */
#define DELAY_1MS_COUNT   ((uint32_t)12000)

/**
  * @brief  毫秒级软件延时（无定时器）
  * @param  ms  延时毫秒数
  * @retval 无
  */
void Delay_ms(uint16_t ms)
{
    volatile uint32_t i;

    while (ms--)
    {
        i = DELAY_1MS_COUNT;
        while (i--)
        {
            /* 空循环，volatile 保证不被编译器优化掉 */
        }
    }
}
