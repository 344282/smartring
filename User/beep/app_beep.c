/**
  ******************************************************************************
  * @file    app_beep.c
  * @brief   蜂鸣器应用层模块源文件（非阻塞状态机，SysTick 精准计时）
  * @note    SOS = 三短 + 三长 + 三短（摩尔斯电码 ... --- ...）
  *          节奏用“步骤表”描述，每步 = {响/停, 持续毫秒}，含 500ms 间隔。
  *          计时基于 SysTick 硬件毫秒时间戳，精准且主循环不会被阻塞。
  *          启动后一直循环，直到 APP_BEEP_Off() 被调用（串口输入 4 或 K2）。
  ******************************************************************************
  */

#include "app_beep.h"
#include "bsp_buzzer.h"
#include "bsp_systick.h"

/*==================== 第 1 步：SOS 节奏步骤表 ====================*/
/* on: 1=响 0=停； ms: 本步骤持续毫秒数（含 500ms 精准间隔） */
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
static uint8_t  s_running  = 0;      /* 0=停止，1=运行 */
static uint8_t  s_step     = 0;      /* 当前处于第几步 */
static uint32_t s_lastTick = 0;      /* 本步骤开始的 SysTick 毫秒时间戳 */

/* 内部：应用某一步的电平到蜂鸣器 */
static void APP_BEEP_ApplyStep(uint8_t step)
{
    if (s_sos_steps[step].on)
    {
        BUZZER_On();
    }
    else
    {
        BUZZER_Off();
    }
}

/* 内部：启动 SOS 的具体动作 */
static void APP_BEEP_Start(void)
{
    s_running  = 1;
    s_step     = 0;
    s_lastTick = SysTick_GetTick();
    APP_BEEP_ApplyStep(0);            /* 立即进入第 0 步（响） */
}

/* 内部：停止并静音的具体动作 */
static void APP_BEEP_Stop(void)
{
    s_running = 0;
    BUZZER_Off();
}

/**
 * @brief  初始化：静音，状态为停止
 */
void APP_BEEP_Init(void)
{
    s_running  = 0;
    s_step     = 0;
    s_lastTick = 0;
    BUZZER_Off();
}

/**
 * @brief  启动蜂鸣器 SOS（串口输入 3）
 */
void APP_BEEP_On(void)
{
    APP_BEEP_Start();
}

/**
 * @brief  关闭蜂鸣器（串口输入 4）
 */
void APP_BEEP_Off(void)
{
    APP_BEEP_Stop();
}

/**
 * @brief  翻转启停（K2 按下时调用，保留原按键控制）
 */
void APP_BEEP_Toggle(void)
{
    if (s_running)
    {
        APP_BEEP_Stop();
    }
    else
    {
        APP_BEEP_Start();
    }
}

/**
 * @brief  主循环调用：用 SysTick 毫秒时间戳推进 SOS 节奏
 */
void APP_BEEP_Process(void)
{
    if (!s_running)
    {
        return;   /* 停止状态：保持静音 */
    }

    if ((SysTick_GetTick() - s_lastTick) >= s_sos_steps[s_step].ms)
    {
        s_lastTick = SysTick_GetTick();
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
