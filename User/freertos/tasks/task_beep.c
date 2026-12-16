#include "task_beep.h"
#include "rtos_common.h"
#include "bsp_buzzer.h"
#include "FreeRTOS.h"
#include "task.h"

typedef struct
{
    uint8_t  on;
    uint16_t ms;
} BeepStep_TypeDef;

static const BeepStep_TypeDef s_sos[] =
{
    {1, 100}, {0, 200},
    {1, 100}, {0, 200},
    {1, 100}, {0, 500},
    {1, 400}, {0, 200},
    {1, 400}, {0, 200},
    {1, 400}, {0, 500},
    {1, 100}, {0, 200},
    {1, 100}, {0, 200},
    {1, 100}, {0, 800}
};

#define SOS_NUM  (sizeof(s_sos) / sizeof(s_sos[0]))

void Task_BEEP(void *pvParameters)
{
    uint8_t  step = 0;
    uint16_t delayMs;

    (void)pvParameters;
    BUZZER_Off();

    for (;;)
    {
        if ((xEventGroupGetBits(g_events) & EVT_BEEP_RUN) == 0)
        {
            BUZZER_Off();
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        delayMs = s_sos[step].ms;
        if (s_sos[step].on)
        {
            BUZZER_On();
        }
        else
        {
            BUZZER_Off();
        }

        step++;
        if (step >= SOS_NUM)
        {
            step = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(delayMs));
    }
}
