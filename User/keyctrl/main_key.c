/**
  ******************************************************************************
  * @file    main_key.c
  * @brief   主程序：按键 + 串口命令控制 LED 与蜂鸣器
  * @note    功能：
  *          - 上电默认 LED 熄灭、蜂鸣器静音。
  *          - 串口输入 1：LED 七色循环开启（每色 SysTick 精准 500ms，一直循环）
  *            串口输入 2：LED 熄灭
  *            串口输入 3：蜂鸣器开启（SOS 节奏，一直响）
  *            串口输入 4：蜂鸣器关闭
  *          - K1(PA0)：翻转 LED；K2(PC13)：翻转蜂鸣器（按键控制保留）。
  *          - 复位后串口上报 "reset"，115200。
  * @note    按键：K1/K2 由 EXTI 外部中断触发、NVIC 管理，主循环 KEY_Scan 软件消抖。
  *          时基：SysTick 硬件定时器精准 1ms，LED 500ms / 蜂鸣器节奏由它驱动。
  * @note    模块化分层：
  *          底层驱动 bsp_delay / bsp_key / bsp_rgbled / bsp_buzzer / bsp_usart / bsp_systick
  *          应用层   app_led / app_beep / app_usart
  *          主程序   main_key.c（只做调度）
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_systick.h"
#include "bsp_key.h"
#include "bsp_rgbled.h"
#include "bsp_buzzer.h"
#include "app_led.h"
#include "app_beep.h"
#include "app_usart.h"
#include "app_dht11.h"

/**
  * @brief  主函数
  */
int main(void)
{
    uint8_t key;

    /* 第 1 步：各模块初始化（各管各的硬件） */
    SysTick_Init();           /* SysTick 精准 1ms 时基（最先初始化，供后续模块计时） */
    KEY_GPIO_Config();        /* 按键 GPIO + 空闲电平采样 */
    KEY_EXTI_NVIC_Config();   /* EXTI 双边沿中断 + NVIC 使能 */
    RGBLED_GPIO_Config();
    BUZZER_GPIO_Config();
    APP_LED_Init();
    APP_BEEP_Init();
    APP_USART_Init();         /* 串口初始化 + 上报 "reset" */
    APP_DHT11_Init();         /* DHT11 初始化：PE6 */

    /* 第 2 步：主循环 —— 读取中断事件 + 节拍推进 */
    while (1)
    {
        /* 2.1 读取按键中断事件：K1 翻转 LED，K2 翻转蜂鸣器 */
        key = KEY_Scan();
        if (key == KEY1_DOWN)
        {
            APP_LED_Toggle();
        }
        else if (key == KEY2_DOWN)
        {
            APP_BEEP_Toggle();
        }

        /* 2.2 推进应用层状态机（非阻塞） */
        APP_LED_Process();
        APP_BEEP_Process();
        APP_USART_Process();   /* 串口命令 1/2/3/4 */
        APP_DHT11_Process();   /* 每 2s 读取温湿度并经串口发送 */

        /* 2.3 1ms 节拍：用 SysTick 精准延时，统一时基 */
        SysTick_Delay_ms(1);
    }
}
