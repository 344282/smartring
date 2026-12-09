/**
  ******************************************************************************
  * @file    main_led.c
  * @brief   RGB LED 七色循环主程序（一键切换 - LED 版）
  *          硬件：野火指南者 STM32F103VET6，RGB LED -> PB0/PB1/PB5
  ******************************************************************************
  */

#include "stm32f10x.h"
#include "bsp_led.h"

/* 每种颜色持续的时间（毫秒），改这个值可调整变色快慢 */
#define LED_INTERVAL_MS   1000

/**
  * @brief  主函数
  *         上电后 RGB LED 依次显示：红 -> 绿 -> 蓝 -> 黄 -> 品红 -> 青 -> 白，
  *         每种颜色保持 LED_INTERVAL_MS 毫秒，最后停在白色。
  * @param  无
  * @retval 无
  */
int main(void)
{
    /* 初始化 RGB LED GPIO（PB0/PB1/PB5 推挽输出，默认全灭） */
    LED_GPIO_Config();

    /* 跑一轮 7 色循环，每色间隔 1 秒，最后停在白色 */
    LED_ColorCycle(LED_INTERVAL_MS);

    /* 进入空循环，LED 保持白色 */
    while (1)
    {
    }
}

/*********************************************END OF FILE**********************/
