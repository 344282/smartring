/**
  ******************************************************************************
  * @file    bsp_usart.h
  * @brief   USART1 串口底层驱动头文件（野火指南者 USB 转串口）
  * @note    原理图依据：USART1_TX = PA9，USART1_RX = PA10，板载 CH340 转 USB，
  *          波特率 115200，8 数据位 / 1 停止位 / 无校验。
  *          接收采用 USART1 中断（NVIC 管理），中断里只写环形缓冲，
  *          主循环通过 USART1_GetRxByte() 取数据，不使用任何定时器。
  ******************************************************************************
  */
#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/*==================== 引脚与参数宏 ====================*/
#define USART1_TX_GPIO_PORT    GPIOA
#define USART1_TX_GPIO_CLK     RCC_APB2Periph_GPIOA
#define USART1_TX_GPIO_PIN     GPIO_Pin_9     /* USART1_TX = PA9 */

#define USART1_RX_GPIO_PORT    GPIOA
#define USART1_RX_GPIO_CLK     RCC_APB2Periph_GPIOA
#define USART1_RX_GPIO_PIN     GPIO_Pin_10    /* USART1_RX = PA10 */

#define USART1_BAUDRATE        115200
#define USART1_IRQ_CHANNEL     USART1_IRQn

/* 接收环形缓冲大小 */
#define USART_RX_BUF_SIZE      128

/*==================== 对外函数声明 ====================*/
void    USART1_Config(void);                    /* 初始化 PA9/PA10 + USART1 + NVIC */
void    USART1_SendByte(uint8_t byte);          /* 发送一个字节 */
void    USART1_SendString(const char *str);     /* 发送字符串 */
uint8_t USART1_GetRxByte(uint8_t *pByte);       /* 取一个接收到的字节：1=有数据 0=空 */

#endif /* __BSP_USART_H */
