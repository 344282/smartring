#include "task_mpu6050.h"
#include "bsp_mpu6050.h"
#include "rtos_common.h"
#include "FreeRTOS.h"
#include "task.h"

/*
 * 计步策略（基础效果，不做步态识别）：
 *   ±2g 量程下静止时三轴平方和 ≈ (16384/4)^2 = 16777216
 *   晃动使模长偏离 1g 超过阈值 -> 进入 active；
 *   回到静止区间（带回差）或 active 超时 -> 计一步。
 *   两次计步之间至少间隔 220ms，避免同一次晃动重复计数。
 */
#define SAMPLE_PERIOD_MS      20UL
#define STEP_ENTER_HIGH       26000000UL   /* 约 1.24g */
#define STEP_ENTER_LOW         9000000UL   /* 约 0.73g */
#define STEP_EXIT_HIGH        20500000UL   /* 约 1.10g */
#define STEP_EXIT_LOW         13500000UL   /* 约 0.90g */
#define STEP_MIN_GAP_MS         220UL
#define STEP_ACTIVE_MAX_MS      900UL

static uint8_t s_active;
static TickType_t s_activeTick;
static TickType_t s_lastStepTick;

static void MPU6050_SendU32(uint32_t value)
{
    char buf[10];
    uint8_t n = 0;
    uint8_t i;

    if (value == 0)
    {
        RTOS_UART_SendByte('0');
        return;
    }
    while (value > 0)
    {
        buf[n++] = (char)('0' + (value % 10));
        value /= 10;
    }
    for (i = 0; i < n; i++)
    {
        RTOS_UART_SendByte(buf[n - 1 - i]);
    }
}

static void MPU6050_SendHexByte(uint8_t value)
{
    static const char hex[] = "0123456789ABCDEF";

    RTOS_UART_SendByte(hex[(value >> 4) & 0x0F]);
    RTOS_UART_SendByte(hex[value & 0x0F]);
}

static void Step_AddOne(void)
{
    TickType_t now = xTaskGetTickCount();

    if ((now - s_lastStepTick) >= pdMS_TO_TICKS(STEP_MIN_GAP_MS))
    {
        g_stepCount++;
        s_lastStepTick = now;

        RTOS_UART_SendString("STEP:");
        MPU6050_SendU32(g_stepCount);
        RTOS_UART_SendString("\r\n");
    }
}

void Task_MPU6050(void *pvParameters)
{
    int16_t ax;
    int16_t ay;
    int16_t az;
    int32_t qx;
    int32_t qy;
    int32_t qz;
    uint32_t sum;
    TickType_t now;
    uint8_t mpuReady = 0;

    (void)pvParameters;

    s_active = 0;
    s_activeTick = 0;
    s_lastStepTick = 0;

    for (;;)
    {
        /* 初始化失败时打印真实 WHO_AM_I 并每 3 秒重试，便于判断接触不良/芯片型号 */
        if (mpuReady == 0)
        {
            if (MPU6050_Init() == 0)
            {
                mpuReady = 1;
                RTOS_UART_SendString("MPU6050 Ready\r\n");
            }
            else
            {
                RTOS_UART_SendString("MPU6050 Init FAIL, ID=0x");
                MPU6050_SendHexByte(MPU6050_ReadID());
                RTOS_UART_SendString("\r\n");
                vTaskDelay(pdMS_TO_TICKS(3000));
                continue;
            }
        }

        if (MPU6050_ReadAccel(&ax, &ay, &az) == 0)
        {
            /* 右移 2 位后再平方，保证三轴平方和不超过 uint32 范围 */
            qx = (int32_t)(ax >> 2);
            qy = (int32_t)(ay >> 2);
            qz = (int32_t)(az >> 2);
            sum = (uint32_t)(qx * qx) + (uint32_t)(qy * qy) + (uint32_t)(qz * qz);

            now = xTaskGetTickCount();

            if (s_active == 0)
            {
                if ((sum > STEP_ENTER_HIGH) || (sum < STEP_ENTER_LOW))
                {
                    s_active = 1;
                    s_activeTick = now;
                }
            }
            else
            {
                if ((sum > STEP_EXIT_LOW) && (sum < STEP_EXIT_HIGH))
                {
                    /* 一次晃动结束 */
                    s_active = 0;
                    Step_AddOne();
                }
                else if ((now - s_activeTick) >= pdMS_TO_TICKS(STEP_ACTIVE_MAX_MS))
                {
                    /* 持续大幅晃动：每 900ms 计一步，避免一直不计 */
                    s_activeTick = now;
                    Step_AddOne();
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
}
