#include "task_usart.h"
#include "rtos_common.h"
#include "bsp_usart.h"
#include "FreeRTOS.h"
#include "task.h"

#define USART_IDLE_TICKS  40

void Task_USART(void *pvParameters)
{
    static char     lastChar  = 0;
    static uint16_t idleTicks = 0;
    static uint8_t  hasData   = 0;
    char data;

    (void)pvParameters;

    for (;;)
    {
        while (USART1_GetRxByte(&data))
        {
            lastChar  = data;
            hasData   = 1;
            idleTicks = 0;
        }

        if (hasData)
        {
            idleTicks++;
            if (idleTicks >= USART_IDLE_TICKS)
            {
                switch (lastChar)
                {
                    case '1': xEventGroupSetBits(g_events, EVT_LED_RUN);   break;
                    case '2': xEventGroupClearBits(g_events, EVT_LED_RUN); break;
                    case '3': xEventGroupSetBits(g_events, EVT_BEEP_RUN);  break;
                    case '4': xEventGroupClearBits(g_events, EVT_BEEP_RUN); break;
                    default: break;
                }
                RTOS_UART_SendByte(lastChar);
                hasData   = 0;
                idleTicks = 0;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
