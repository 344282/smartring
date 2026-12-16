#ifndef __RTOS_COMMON_H
#define __RTOS_COMMON_H

#include "FreeRTOS.h"
#include "event_groups.h"
#include "semphr.h"

#define EVT_LED_RUN     ( 1UL << 0 )
#define EVT_BEEP_RUN    ( 1UL << 1 )

extern EventGroupHandle_t g_events;
extern SemaphoreHandle_t  g_uartMutex;

void RTOS_UART_SendByte(char ch);
void RTOS_UART_SendString(const char *str);
void RTOS_UART_SendNum(uint8_t value);

#endif
