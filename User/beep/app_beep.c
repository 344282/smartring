/**
  ******************************************************************************
  * @file    app_beep.c
  * @brief   蜂鸣器应用层模块源文件（非阻塞状态机）
  * @note    SOS = 三短 + 三长 + 三短（摩尔斯电码 ... --- ...）
  *          节奏用一张"步骤表"描述，每步 = {响/停, 持续毫秒}。
  *          主循环每 1ms 调用 APP_BEEP_Process()，靠累加节拍推进，
  *          不用定时器、不用阻塞延时，因此按键随时可响应。
  ******************************************************************************
  */

#include "app_beep.h"
#include "bsp_buzzer.h"

/*==================== 第 1 步：SOS 节奏步骤表 ====================*/
/* on: 1=响 0=停； ms: 本步骤持续毫秒数 */
typedef struct
{
    uint8_t  on;
    uint16_t ms;
} BeepStep_TypeDef;

static const BeepStep_TypeDef s_sos_steps[] =
{
    /* S = 三短 ... */
    {1, 100}, {0, 200},
    {1, 100}, {0, 200},
    {1, 100}, {0, 500},     /* 字母间隔 500ms */

    /* O = 三长 --- */
    {1, 400}, {0, 200},
    {1, 400}, {0, 200},
    {1, 400}, {0, 500},     /* 字母间隔 500ms */

    /* S = 三短 ... */
    {1, 100}, {0, 200},
    {1, 100}, {0, 200},
    {1, 100}, {0, 800},     /* 本轮结束停顿 800ms */
};

#define SOS_STEP_NUM   (sizeof(s_sos_steps) / sizeof(s_sos_steps[0]))

/*==================== 第 2 步：模块内部状态 ====================*/
static uint8_t  s_running = 0;     /* 0=停止，1=运行 */
static uint8_t  s_step    = 0;     /* 当前处于第几步 */
static uint16_t s_tick    = 0;     /* 本步骤已持续的毫秒数 */

/**
  * @brief  初始化：静音，状态为停止
  */
void APP_BEEP_Init(void)
{
    s_running = 0;
    s_step    = 0;
    s_tick    = 0;
    BUZZER_Off();
}

/**
  * @brief  翻转启停（K2 按下时调用）
  *         停止 -> 启动：立即进入第 0 步（响）
  *         启动 -> 停止：立即静音
  */
void APP_BEEP_Toggle(void)
{
    s_running = !s_running;

    if (s_running)
    {
        s_step = 0;
        s_tick = 0;
        if (s_sos_steps[0].on)
        {
            BUZZER_On();
        }
        else
        {
            BUZZER_Off();
        }
    }
    else
    {
        BUZZER_Off();
        s_tick = 0;
    }
}

/**
  * @brief  1ms 节拍推进（主循环每次调用）
  */
void APP_BEEP_Process(void)
{
    if (!s_running)
    {
        return;   /* 停止状态：保持静音 */
    }

    s_tick++;
    if (s_tick >= s_sos_steps[s_step].ms)
    {
        s_tick = 0;
        s_step++;
        if (s_step >= SOS_STEP_NUM)
        {
            s_step = 0;   /* 一轮结束，从头循环 */
        }

        /* 应用新步骤的电平 */
        if (s_sos_steps[s_step].on)
        {
            BUZZER_On();
        }
        else
        {
            BUZZER_Off();
        }
    }
}
