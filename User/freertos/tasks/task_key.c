#include "task_key.h"
#include "rtos_common.h"
#include "bsp_key.h"
#include "FreeRTOS.h"
#include "task.h"

void Task_KEY(void *pvParameters)
{
    uint8_t key;

    (void)pvParameters;

    for (;;)
    {
        key = KEY_Scan();
        if (key == KEY1_DOWN)
        {
            if ((xEventGroupGetBits(g_events) & EVT_LED_RUN) != 0)
            {
                xEventGroupClearBits(g_events, EVT_LED_RUN);
            }
            else
            {
                xEventGroupSetBits(g_events, EVT_LED_RUN);
            }
        }
        else if (key == KEY2_DOWN)
        {
            if ((xEventGroupGetBits(g_events) & EVT_BEEP_RUN) != 0)
            {
                xEventGroupClearBits(g_events, EVT_BEEP_RUN);
            }
            else
            {
                xEventGroupSetBits(g_events, EVT_BEEP_RUN);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
