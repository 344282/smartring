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
    uint8_t ret;

    (void)pvParameters;
    RTOS_UART_SendString("DHT11 Task Start\r\n");

    /* DHT11 上电需约 1s 稳定，首次读取前等待，避免上电报 Error:1 */
    vTaskDelay(pdMS_TO_TICKS(1000));

    for (;;)
    {
        taskENTER_CRITICAL();
        ret = DHT11_Read(&temp, &humi);
        taskEXIT_CRITICAL();

        if (ret == 0)
        {
            g_dht11Data.temp  = temp;
            g_dht11Data.humi  = humi;
            g_dht11Data.valid = 1;

            RTOS_UART_SendString("DHT11 Temp:");
            RTOS_UART_SendNum(temp);
            RTOS_UART_SendString("C Humi:");
            RTOS_UART_SendNum(humi);
            RTOS_UART_SendString("%\r\n");
        }
        else
        {
            RTOS_UART_SendString("DHT11 Error:");
            RTOS_UART_SendNum(ret);
            RTOS_UART_SendString("\r\n");
        }
        vTaskDelay(pdMS_TO_TICKS(DHT11_PERIOD_MS));
    }
}
