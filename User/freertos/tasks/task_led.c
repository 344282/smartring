#include "task_led.h"
#include "rtos_common.h"
#include "bsp_rgbled.h"
#include "FreeRTOS.h"
#include "task.h"

void Task_LED(void *pvParameters)
{
    uint8_t color = 0;

    (void)pvParameters;
    RGBLED_Off();

    for (;;)
    {
        if ((xEventGroupGetBits(g_events) & EVT_LED_RUN) == 0)
        {
            RGBLED_Off();
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        RGBLED_SetColor((RGBLED_Color_TypeDef)color);
        color++;
        if (color >= RGBLED_COLOR_NUM)
        {
            color = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
