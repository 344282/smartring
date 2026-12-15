/**
  ******************************************************************************
  * @file    app_usart.c
  * @brief   串口应用层源文件
  * @note    功能：
  *          1) 初始化后立刻向电脑发送 "reset"，表示程序已启动/已复位；
  *          2) 接收命令字符并控制外设（收到一串只取最后一个字符）：
  *             '1' -> LED 七色循环开启（一直亮，直到输入 2）
  *             '2' -> LED 熄灭
  *             '3' -> 蜂鸣器开启（一直响，直到输入 4）
  *             '4' -> 蜂鸣器关闭
  *             同时把该字符回发给电脑作为确认。
  * @note    波特率 115200；本层不碰寄存器、不用定时器（计时交给 systick 模块）。
  ******************************************************************************
  */

#include "app_usart.h"
#include "bsp_usart.h"
#include "app_led.h"
#include "app_beep.h"

/* 一串数据结束的空闲判定：主循环约 1ms 一次，40 次约 40ms */
#define USART_IDLE_TICKS   40

/**
 * @brief  执行命令字符：1 灯亮 / 2 灯灭 / 3 蜂鸣器响 / 4 蜂鸣器停
 */
static void APP_USART_ExecuteCmd(char cmd)
{
    switch (cmd)
    {
        case '1':  APP_LED_On();   break;   /* 输入 1：LED 开启 */
        case '2':  APP_LED_Off();  break;   /* 输入 2：LED 关闭 */
        case '3':  APP_BEEP_On();  break;   /* 输入 3：蜂鸣器开启 */
        case '4':  APP_BEEP_Off(); break;   /* 输入 4：蜂鸣器关闭 */
        default:   break;                    /* 非命令字符：忽略 */
    }
}

/**
 * @brief  串口应用初始化
 */
void APP_USART_Init(void)
{
    USART1_Config();

    /* 复位/上电上报：通知电脑“我已复位/启动” */
    USART1_SendString("reset\r\n");
}

/**
 * @brief  串口收发处理（主循环周期调用）
 *         把本轮收到的字节全部取走，只保留最后一个字符；
 *         空闲 USART_IDLE_TICKS 次后认定一串结束，执行对应命令并回发该字符。
 */
void APP_USART_Process(void)
{
    static char     lastChar  = 0;
    static uint16_t idleTicks = 0;
    static uint8_t  hasData   = 0;
    char data;

    /* 把收到的字节全部读走，只更新最后一个 */
    while (USART1_GetRxByte(&data))
    {
        lastChar  = data;
        hasData   = 1;
        idleTicks = 0;               /* 来了新字节，重新开始计空闲 */
    }

    if (hasData)
    {
        idleTicks++;
        if (idleTicks >= USART_IDLE_TICKS)
        {
            APP_USART_ExecuteCmd(lastChar);   /* 执行命令 1/2/3/4 */
            USART1_SendByte(lastChar);        /* 回发该字符作为确认 */
            hasData   = 0;
            idleTicks = 0;
        }
    }
}
