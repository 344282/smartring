#ifndef __RTOS_COMMON_H
#define __RTOS_COMMON_H

#include "FreeRTOS.h"
#include "event_groups.h"
#include "semphr.h"

#define EVT_LED_RUN     ( 1UL << 0 )
#define EVT_BEEP_RUN    ( 1UL << 1 )

typedef struct
{
    uint8_t temp;
    uint8_t humi;
    uint8_t valid;
} DHT11_Data_TypeDef;

extern EventGroupHandle_t g_events;
extern SemaphoreHandle_t  g_uartMutex;
extern DHT11_Data_TypeDef g_dht11Data;
extern volatile uint32_t  g_stepCount;

void RTOS_UART_SendByte(char ch);
void RTOS_UART_SendString(const char *str);
void RTOS_UART_SendNum(uint8_t value);

#endif
