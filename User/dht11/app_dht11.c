#include "app_dht11.h"
#include "bsp_dht11.h"
#include "bsp_systick.h"
#include "bsp_usart.h"

#define DHT11_PERIOD_MS  2000UL

static void APP_DHT11_SendNum(uint8_t value)
{
    if (value >= 100)
    {
        USART1_SendByte((char)('0' + value / 100));
    }
    if (value >= 10)
    {
        USART1_SendByte((char)('0' + (value / 10) % 10));
    }
    USART1_SendByte((char)('0' + value % 10));
}

void APP_DHT11_Init(void)
{
    DHT11_Init();
    USART1_SendString("DHT11 Ready\r\n");
}

void APP_DHT11_Process(void)
{
    static uint32_t last = 0;
    uint8_t temp;
    uint8_t humi;

    if ((SysTick_GetTick() - last) < DHT11_PERIOD_MS)
    {
        return;
    }
    last = SysTick_GetTick();

    if (DHT11_Read(&temp, &humi) == 0)
    {
        USART1_SendString("DHT11 Temp:");
        APP_DHT11_SendNum(temp);
        USART1_SendString("C Humi:");
        APP_DHT11_SendNum(humi);
        USART1_SendString("%\r\n");
    }
    else
    {
        USART1_SendString("DHT11 Error\r\n");
    }
}
