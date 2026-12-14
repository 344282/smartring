/**
  ******************************************************************************
  * @file    app_usart.c
  * @brief   串口应用层源文件
  * @note    功能：
  *          1) 初始化后立刻向电脑发送 "reset"，表示程序已启动/已复位；
  *             每次按开发板 RESET 键（或调试助手点复位）程序从头跑，都会再发一次。
  *          2) 主循环调用 APP_USART_Process()，把电脑发来的数据原样回显，
  *             这样在野火多功能调试助手里发什么就收到什么，验证收发双向通道。
  * @note    波特率 115200，由底层 bsp_usart 配置；本层不碰寄存器、不用定时器。
  ******************************************************************************
  */

#include "app_usart.h"
#include "bsp_usart.h"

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
 *         把接收到的数据逐字节回显给电脑
 */
void APP_USART_Process(void)
{
    uint8_t data;

    while (USART1_GetRxByte(&data))
    {
        USART1_SendByte(data);   /* 原样回显 */
    }
}
