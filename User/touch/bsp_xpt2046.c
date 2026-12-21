#include "bsp_xpt2046.h"

#define TP_CLK_PORT   GPIOE
#define TP_CLK_PIN    GPIO_Pin_0
#define TP_DIN_PORT   GPIOE
#define TP_DIN_PIN    GPIO_Pin_2
#define TP_DOUT_PORT  GPIOE
#define TP_DOUT_PIN   GPIO_Pin_3
#define TP_CS_PORT    GPIOD
#define TP_CS_PIN     GPIO_Pin_13
#define TP_IRQ_PORT   GPIOE
#define TP_IRQ_PIN    GPIO_Pin_4

#define TP_CLK_SET()  GPIO_SetBits(TP_CLK_PORT, TP_CLK_PIN)
#define TP_CLK_CLR()  GPIO_ResetBits(TP_CLK_PORT, TP_CLK_PIN)
#define TP_DIN_SET()  GPIO_SetBits(TP_DIN_PORT, TP_DIN_PIN)
#define TP_DIN_CLR()  GPIO_ResetBits(TP_DIN_PORT, TP_DIN_PIN)
#define TP_DOUT_READ() GPIO_ReadInputDataBit(TP_DOUT_PORT, TP_DOUT_PIN)
#define TP_CS_SET()   GPIO_SetBits(TP_CS_PORT, TP_CS_PIN)
#define TP_CS_CLR()   GPIO_ResetBits(TP_CS_PORT, TP_CS_PIN)
#define TP_IRQ_READ() GPIO_ReadInputDataBit(TP_IRQ_PORT, TP_IRQ_PIN)

#define TP_CMD_X      0xD0
#define TP_CMD_Y      0x90
#define TP_SAMPLE_TIMES 5

/* 诊断用：最近一次读取的原始 AD 值 */
uint16_t g_tpRawX = 0;
uint16_t g_tpRawY = 0;

static void TP_Delay(void)
{
    volatile uint8_t i;
    for (i = 0; i < 8; i++)
    {
    }
}

static void TP_SPI_WriteByte(uint8_t byte)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
    {
        TP_CLK_CLR();
        if (byte & 0x80)
        {
            TP_DIN_SET();
        }
        else
        {
            TP_DIN_CLR();
        }
        TP_Delay();
        TP_CLK_SET();
        TP_Delay();
        byte <<= 1;
    }
    TP_CLK_CLR();
}

static uint16_t TP_SPI_Read12(void)
{
    uint16_t value = 0;
    uint8_t i;

    /* 命令发完后直接读 16 个时钟：首位是 BUSY，其后 12 位为转换结果 */
    for (i = 0; i < 16; i++)
    {
        TP_CLK_CLR();
        TP_Delay();
        TP_CLK_SET();
        value <<= 1;
        if (TP_DOUT_READ())
        {
            value |= 0x01;
        }
        TP_Delay();
    }
    TP_CLK_CLR();
    return (uint16_t)((value >> 3) & 0x0FFF);
}

static uint16_t TP_ReadAxis(uint8_t cmd)
{
    uint32_t sum = 0;
    uint8_t i;

    for (i = 0; i < TP_SAMPLE_TIMES; i++)
    {
        TP_CS_CLR();
        TP_SPI_WriteByte(cmd);
        sum += TP_SPI_Read12();
        TP_CS_SET();
    }
    return (uint16_t)(sum / TP_SAMPLE_TIMES);
}

void XPT2046_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE | RCC_APB2Periph_GPIOD, ENABLE);

    gpio.GPIO_Pin = TP_CLK_PIN | TP_DIN_PIN;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(TP_CLK_PORT, &gpio);

    gpio.GPIO_Pin = TP_CS_PIN;
    GPIO_Init(TP_CS_PORT, &gpio);

    gpio.GPIO_Pin = TP_DOUT_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(TP_DOUT_PORT, &gpio);

    gpio.GPIO_Pin = TP_IRQ_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(TP_IRQ_PORT, &gpio);

    TP_CS_SET();
    TP_CLK_CLR();
}

uint8_t XPT2046_Touched(void)
{
    return (TP_IRQ_READ() == Bit_RESET) ? 1 : 0;
}

void XPT2046_ReadRaw(uint16_t *rx, uint16_t *ry)
{
    *rx = TP_ReadAxis(TP_CMD_X);
    *ry = TP_ReadAxis(TP_CMD_Y);
    g_tpRawX = *rx;
    g_tpRawY = *ry;
}

static uint16_t TP_Map(uint16_t value, uint16_t inMin, uint16_t inMax,
                       uint16_t outMax)
{
    int32_t v = (int32_t)value;

    if (inMax <= inMin)
    {
        return 0;
    }
    if (v < inMin)
    {
        v = inMin;
    }
    else if (v > inMax)
    {
        v = inMax;
    }
    return (uint16_t)(((v - inMin) * outMax) / (inMax - inMin));
}

uint8_t XPT2046_Read(uint16_t *x, uint16_t *y)
{
    uint16_t rx;
    uint16_t ry;

    if (!XPT2046_Touched())
    {
        return 0;
    }

    XPT2046_ReadRaw(&rx, &ry);

#if TP_SWAP_XY
    {
        uint16_t tmp = rx;
        rx = ry;
        ry = tmp;
    }
#endif
#if TP_MIRROR_X
    rx = 4095 - rx;
#endif
#if TP_MIRROR_Y
    ry = 4095 - ry;
#endif

    *x = TP_Map(rx, TP_X_MIN, TP_X_MAX, TP_SCREEN_W - 1);
    *y = TP_Map(ry, TP_Y_MIN, TP_Y_MAX, TP_SCREEN_H - 1);
    return 1;
}
