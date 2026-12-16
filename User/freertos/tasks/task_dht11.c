#include "task_dht11.h"
#include "rtos_common.h"
#include "bsp_dht11.h"
#include "FreeRTOS.h"
#include "task.h"

#define DHT11_PERIOD_MS  2000UL

void Task_DHT11(void *pvParameters)
{
    uint8_t temp;
    uint8_t humi;

    (void)pvParameters;

    for (;;)
    {
        if (DHT11_Read(&temp, &humi) == 0)
        {
            RTOS_UART_SendString("DHT11 Temp:");
            RTOS_UART_SendNum(temp);
            RTOS_UART_SendString("C Humi:");
            RTOS_UART_SendNum(humi);
            RTOS_UART_SendString("%\r\n");
        }
        else
        {
            RTOS_UART_SendString("DHT11 Error\r\n");
        }
        vTaskDelay(pdMS_TO_TICKS(DHT11_PERIOD_MS));
    }
}
