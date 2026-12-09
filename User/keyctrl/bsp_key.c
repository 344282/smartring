/**
  ******************************************************************************
  * @file    bsp_key.c
  * @brief   独立按键驱动模块源文件
  *          功能：K1(PA0) / K2(PC13) 初始化 + 自动极性识别 + 上升/下降沿检测
  * @note    原理图：节点经 4.7K 下拉到 GND，按键另一端接 3V3
  *          为兼容不同板子/不同焊接方向，本模块不再写死“高电平有效”，
  *          而是在初始化时采样空闲电平，之后“电平离开空闲态”即认为按下。
  ******************************************************************************
  */

#include "bsp_key.h"
#include "bsp_delay.h"

/* 上电后采样到的空闲电平（0=空闲为低，1=空闲为高） */
static uint8_t s_key1_idle = 0;
static uint8_t s_key2_idle = 0;

/* 上一次扫描到的“是否已按下”状态（0=松开，1=按下） */
static uint8_t s_key1_last = 0;
static uint8_t s_key2_last = 0;

/**
 * @brief  把“原始电平”转换成“是否按下”
 * @param  raw   当前读到的引脚电平（0/1）
 * @param  idle  初始化时采样到的空闲电平（0/1）
 * @retval 1=按下（电平离开空闲态），0=松开
 */
static uint8_t KEY_Pressed(uint8_t raw, uint8_t idle)
{
    return (raw != idle) ? 1 : 0;
}

/**
 * @brief  第 1 步：按键 GPIO 初始化
 *         开时钟 -> PA0/PC13 配置为下拉输入 -> 延时后采样空闲电平
 * @param  无
 * @retval 无
 */
void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* ① 使能两个按键端口的时钟 */
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* ② 下拉输入：外部 4.7K 也已下拉到 GND，双保险 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    /* ③ KEY1 = PA0 */
    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    /* ④ KEY2 = PC13 */
    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);

    /* ⑤ 等电平稳定后采样空闲状态，自动适配高/低电平有效 */
    Delay_ms(50);
    s_key1_idle = KEY1_IS_DOWN() ? 1 : 0;
    s_key2_idle = KEY2_IS_DOWN() ? 1 : 0;

    s_key1_last = 0;
    s_key2_last = 0;
}

/**
 * @brief  第 2 步：按键扫描（电平变化沿触发 + 软件消抖）
 *         返回“本次新按下”的事件，长按只返回一次，直到松开再按才会再次返回。
 * @param  无
 * @retval KEY_NONE / KEY1_DOWN / KEY2_DOWN
 */
uint8_t KEY_Scan(void)
{
    uint8_t key1_now;
    uint8_t key2_now;

    /*-------- K1 --------*/
    key1_now = KEY_Pressed(KEY1_IS_DOWN() ? 1 : 0, s_key1_idle);

    if ((s_key1_last == 0) && (key1_now == 1))
    {
        Delay_ms(20);                                             /* 软件消抖 */
        key1_now = KEY_Pressed(KEY1_IS_DOWN() ? 1 : 0, s_key1_idle); /* 消抖后复核 */
        s_key1_last = key1_now;
        if (key1_now == 1)
        {
            return KEY1_DOWN;
        }
    }
    else
    {
        s_key1_last = key1_now;
    }

    /*-------- K2 --------*/
    key2_now = KEY_Pressed(KEY2_IS_DOWN() ? 1 : 0, s_key2_idle);

    if ((s_key2_last == 0) && (key2_now == 1))
    {
        Delay_ms(20);                                             /* 软件消抖 */
        key2_now = KEY_Pressed(KEY2_IS_DOWN() ? 1 : 0, s_key2_idle); /* 消抖后复核 */
        s_key2_last = key2_now;
        if (key2_now == 1)
        {
            return KEY2_DOWN;
        }
    }
    else
    {
        s_key2_last = key2_now;
    }

    return KEY_NONE;
}
