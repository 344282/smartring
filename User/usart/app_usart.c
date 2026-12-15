/**
  ******************************************************************************
  * @file    app_usart.c
  * @brief   串口应用层源文件
  * @note    功能：
  *          1) 初始化后立刻向电脑发送 "reset"，表示程序已启动/已复位；
  *             每次按开发板 RESET 键（或调试助手点复位）程序从头跑，都会再发一次。
  *          2) 主循环调用 APP_USART_Process()：把收到的一串数据逐字节读走，
  *             **只保留最后一个字符**，等这一串结束（短暂空闲）后只发送那一个字符。
  *             例如电脑发 "123456"，程序只回发字符 '6'。
  * @note    波特率 115200，由底层 bsp_usart 配置；本层不碰寄存器、不用定时器。
  ******************************************************************************
  */

#include "app_usart.h"
#include "bsp_usart.h"

/* 一串数据结束的空闲判定：主循环约 1ms 一次（Delay_ms(1)），40 次约 40ms */
#define USART_IDLE_TICKS   40

/**
 * @brief  串口应用初始化
 *         配置 USART1 后，立即上报 "reset" 字符串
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
 *         连续 USART_IDLE_TICKS 次没有新字节后，认为一串结束，只发最后一个字符。
 */
void APP_USART_Process(void)
{
    static char     lastChar  = 0;   /* 本串最后一个字符（char 型，只存一个） */
    static uint16_t idleTicks = 0;   /* 空闲计数：距上一个字节过去多少主循环 */
    static uint8_t  hasData   = 0;   /* 本串是否还有字符待发 */
    char data;

    /* 把收到的字节全部读走，只更新最后一个，不立即发送 */
    while (USART1_GetRxByte(&data))
    {
        lastChar  = data;
        hasData   = 1;
        idleTicks = 0;               /* 来了新字节，重新开始计空闲 */
    }

    /* 有一串数据且已空闲足够久：认定这串结束，只发最后一个字符 */
    if (hasData)
    {
        idleTicks++;
        if (idleTicks >= USART_IDLE_TICKS)
        {
            USART1_SendByte(lastChar);
            hasData   = 0;
            idleTicks = 0;
        }
    }
}
