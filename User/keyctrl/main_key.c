/**
  ******************************************************************************
  * @file    main_key.c
  * @brief   按键控制主程序（K1 控 LED，K2 控蜂鸣器）
  * @note    功能：
  *          - 上电默认 LED 熄灭、蜂鸣器静音。
  *          - 按 K1(PA0)：LED 启动/停止 7 色循环（再按一次停止）。
  *          - 按 K2(PC13)：蜂鸣器启动/停止 SOS（再按一次停止）。
  *          - 两者互不影响，可同时工作。
  * @note    按键触发：K1/K2 由 EXTI 外部中断触发、NVIC 管理；
  *          中断服务函数在 bsp_key.c 中只置事件标志，
  *          主循环 KEY_Scan() 读取事件并做软件消抖，不使用任何定时器。
 * @note    串口：USART1(PA9/PA10) 115200，复位后上报 "reset"，收发回显。
 * @note    模块化分层：
 *          底层驱动 bsp_delay / bsp_key / bsp_rgbled / bsp_buzzer / bsp_usart
 *          应用层   app_led / app_beep / app_usart
 *          主程序   main_key.c（只做调度）
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_key.h"
#include "bsp_rgbled.h"
#include "bsp_buzzer.h"
#include "app_led.h"
#include "app_beep.h"
#include "app_usart.h"

/**
  * @brief  主函数
  */
int main(void)
{
    uint8_t key;

    /* 第 1 步：各模块初始化（各管各的硬件） */
    KEY_GPIO_Config();        /* 按键 GPIO + 空闲电平采样 */
    KEY_EXTI_NVIC_Config();   /* EXTI 双边沿中断 + NVIC 使能 */
    RGBLED_GPIO_Config();
    BUZZER_GPIO_Config();
    APP_LED_Init();
    APP_BEEP_Init();
    APP_USART_Init();     /* 串口初始化 + 上报 "reset" */

    /* 第 2 步：主循环 —— 读取中断事件 + 1ms 节拍推进 */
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
        APP_USART_Process();   /* 串口接收回显 */

        /* 2.3 1ms 节拍（纯软件延时，无定时器） */
        Delay_ms(1);
    }
}

/*********************************************END OF FILE**********************/
