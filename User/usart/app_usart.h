/**
  ******************************************************************************
  * @file    app_usart.h
  * @brief   串口应用层头文件：复位上报 + 收发处理
  ******************************************************************************
  */
#ifndef __APP_USART_H
#define __APP_USART_H

void APP_USART_Init(void);     /* 初始化串口并上报一次 "reset" */
void APP_USART_Process(void);  /* 主循环调用：处理接收数据（回显） */

#endif /* __APP_USART_H */
