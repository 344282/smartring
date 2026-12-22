/**
  ******************************************************************************
  * @file    bsp_esp8266.h
  * @brief   野火指南者板载 ESP8266 模组底层驱动头文件（USART3 + EN/RST 控制）
  * @note    原理图接线（板载 WiFi 模组，跳帽默认已连接）：
  *            ESP8266 URXD  <- PB10 (USART3_TX)
  *            ESP8266 UTXD  -> PB11 (USART3_RX)
  *            ESP8266 CH_PD -> PB8  （高电平使能）
  *            ESP8266 RST   -> PB9  （低电平复位）
  *          USART3 参数 115200-8-N-1，接收中断写入环形缓冲。
  ******************************************************************************
  */
#ifndef __BSP_ESP8266_H
#define __BSP_ESP8266_H

#include "stm32f10x.h"

/*==================== 引脚与参数宏 ====================*/
#define ESP8266_EN_PORT       GPIOB
#define ESP8266_EN_PIN        GPIO_Pin_8      /* CH_PD 使能，高有效 */

#define ESP8266_RST_PORT      GPIOB
#define ESP8266_RST_PIN       GPIO_Pin_9      /* RST 复位，低有效 */

#define ESP8266_TX_PORT       GPIOB
#define ESP8266_TX_PIN        GPIO_Pin_10     /* USART3_TX = PB10 -> ESP URXD */

#define ESP8266_RX_PORT       GPIOB
#define ESP8266_RX_PIN        GPIO_Pin_11     /* USART3_RX = PB11 <- ESP UTXD */

#define ESP8266_USART         USART3
#define ESP8266_USART_CLK     RCC_APB1Periph_USART3
#define ESP8266_BAUDRATE      115200
#define ESP8266_IRQn          USART3_IRQn

#define ESP8266_RX_BUF_SIZE   512

/*==================== 对外函数声明 ====================*/
void ESP8266_GPIO_Config(void);            /* PB8(EN)/PB9(RST) 推挽输出 */
void ESP8266_USART_Config(void);           /* USART3 115200 + RXNE 中断 */
void ESP8266_Enable(uint8_t on);           /* 0=关闭模块 1=使能模块 */
void ESP8266_HardReset(void);              /* 拉低 RST 20ms 复位模块 */
void ESP8266_SendByte(char byte);
void ESP8266_SendString(const char *str);
void ESP8266_SendData(const char *buf, uint16_t len);
char ESP8266_GetRxByte(char *pByte);       /* 1=取到数据 0=空 */
void ESP8266_RxClear(void);                /* 清空接收环形缓冲 */

#endif /* __BSP_ESP8266_H */
