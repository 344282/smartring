#include "rtos_common.h"
#include "bsp_usart.h"

EventGroupHandle_t g_events;
SemaphoreHandle_t  g_uartMutex;
DHT11_Data_TypeDef g_dht11Data;
volatile uint32_t  g_stepCount;

void RTOS_UART_SendByte(char ch)
{
    xSemaphoreTake(g_uartMutex, portMAX_DELAY);
    USART1_SendByte(ch);
    xSemaphoreGive(g_uartMutex);
}

void RTOS_UART_SendString(const char *str)
{
    xSemaphoreTake(g_uartMutex, portMAX_DELAY);
    USART1_SendString(str);
    xSemaphoreGive(g_uartMutex);
}

void RTOS_UART_SendNum(uint8_t value)
{
    char buf[4];
    uint8_t i = 0;
    uint8_t j;

    if (value >= 100)
    {
        buf[i++] = (char)('0' + value / 100);
    }
    if (value >= 10)
    {
        buf[i++] = (char)('0' + (value / 10) % 10);
    }
    buf[i++] = (char)('0' + value % 10);

    xSemaphoreTake(g_uartMutex, portMAX_DELAY);
    for (j = 0; j < i; j++)
    {
        USART1_SendByte(buf[j]);
    }
    xSemaphoreGive(g_uartMutex);
}
