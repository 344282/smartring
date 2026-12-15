/**
  ******************************************************************************
  * @file    app_led.c
  * @brief   LED 应用层模块源文件（非阻塞状态机，SysTick 精准 500ms 换色）
  * @note    运行逻辑：running=1 时，每隔 500ms（SysTick 硬件计时）换一个颜色，
  *          7 色一轮后从头循环；running=0 时保持熄灭。
  *          启动后一直循环，直到 APP_LED_Off() 被调用（串口输入 2 或 K1）。
  ******************************************************************************
  */

#include "app_led.h"
#include "bsp_rgbled.h"
#include "bsp_systick.h"

/*==================== 模块内部状态（静态封装，外部不可见） ====================*/
static uint8_t  s_running  = 0;      /* 0=停止，1=运行 */
static uint8_t  s_color    = 0;      /* 当前颜色索引 0~6 */
static uint32_t s_lastTick = 0;      /* 上次换色的 SysTick 毫秒时间戳 */

/* 内部：启动循环的具体动作 */
static void APP_LED_Start(void)
{
    s_running  = 1;
    s_color    = 0;
    s_lastTick = SysTick_GetTick();
    RGBLED_SetColor((RGBLED_Color_TypeDef)s_color);   /* 立刻亮红 */
}

/* 内部：停止并熄灭的具体动作 */
static void APP_LED_Stop(void)
{
    s_running = 0;
    RGBLED_Off();
}

/**
 * @brief  初始化：LED 熄灭，状态为停止
 */
void APP_LED_Init(void)
{
    s_running  = 0;
    s_color    = 0;
    s_lastTick = 0;
    RGBLED_Off();
}

/**
 * @brief  启动 LED 七色循环（串口输入 1）
 */
void APP_LED_On(void)
{
    APP_LED_Start();
}

/**
 * @brief  关闭 LED（串口输入 2）
 */
void APP_LED_Off(void)
{
    APP_LED_Stop();
}

/**
 * @brief  翻转启停（K1 按下时调用，保留原按键控制）
 */
void APP_LED_Toggle(void)
{
    if (s_running)
    {
        APP_LED_Stop();
    }
    else
    {
        APP_LED_Start();
    }
}

/**
 * @brief  主循环调用：用 SysTick 毫秒时间戳推进 7 色循环
 * @note    用 (当前毫秒 - 上次换色毫秒) >= 500 判断，不受主循环调用频率影响
 */
void APP_LED_Process(void)
{
    if (!s_running)
    {
        return;   /* 停止状态：保持熄灭 */
    }

    if ((SysTick_GetTick() - s_lastTick) >= APP_LED_COLOR_INTERVAL_MS)
    {
        s_lastTick = SysTick_GetTick();
        s_color++;
        if (s_color >= RGBLED_COLOR_NUM)
        {
            s_color = 0;   /* 一轮结束，从头循环 */
        }
        RGBLED_SetColor((RGBLED_Color_TypeDef)s_color);
    }
}
