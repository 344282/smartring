/**
  ******************************************************************************
  * @file    app_led.c
  * @brief   LED 应用层模块源文件（非阻塞状态机）
  * @note    运行逻辑：running=1 时，每 APP_LED_COLOR_INTERVAL_MS 换一个颜色，
  *          7 色一轮后从头循环；running=0 时保持熄灭。
  *          所有计时靠主循环 1ms 节拍累加，不用任何定时器、不用阻塞延时。
  ******************************************************************************
  */

#include "app_led.h"
#include "bsp_rgbled.h"

/*==================== 模块内部状态（静态封装，外部不可见） ====================*/
static uint8_t  s_running = 0;     /* 0=停止，1=运行 */
static uint8_t  s_color   = 0;     /* 当前颜色索引 0~6 */
static uint16_t s_tick    = 0;     /* 毫秒计数器 */

/**
  * @brief  初始化：LED 熄灭，状态为停止
  */
void APP_LED_Init(void)
{
    s_running = 0;
    s_color   = 0;
    s_tick    = 0;
    RGBLED_Off();
}

/**
  * @brief  翻转启停（K1 按下时调用）
  *         停止 -> 启动：立即显示第 1 个颜色（红）
  *         启动 -> 停止：立即熄灭
  */
void APP_LED_Toggle(void)
{
    s_running = !s_running;

    if (s_running)
    {
        s_color = 0;
        s_tick  = 0;
        RGBLED_SetColor((RGBLED_Color_TypeDef)s_color);   /* 立刻亮红 */
    }
    else
    {
        RGBLED_Off();                                      /* 立刻熄灭 */
        s_tick = 0;
    }
}

/**
  * @brief  1ms 节拍推进（主循环每次调用）
  */
void APP_LED_Process(void)
{
    if (!s_running)
    {
        return;   /* 停止状态：什么都不做，保持熄灭 */
    }

    s_tick++;
    if (s_tick >= APP_LED_COLOR_INTERVAL_MS)
    {
        s_tick = 0;
        s_color++;
        if (s_color >= RGBLED_COLOR_NUM)
        {
            s_color = 0;   /* 一轮结束，从头循环 */
        }
        RGBLED_SetColor((RGBLED_Color_TypeDef)s_color);
    }
}
