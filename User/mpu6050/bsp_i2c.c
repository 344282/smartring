#include "bsp_i2c.h"

/*
 * 软件 I2C 时序延时（约 2~3us @72MHz）
 * volatile 防止编译器优化掉空循环
 */
static void I2C_Delay(void)
{
    volatile uint8_t i;
    for (i = 0; i < 40; i++)
    {
    }
}

void SoftI2C_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(I2C_SCL_CLK | I2C_SDA_CLK, ENABLE);

    /* SCL：推挽输出，主机单向驱动时钟 */
    GPIO_InitStructure.GPIO_Pin = I2C_SCL_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(I2C_SCL_PORT, &GPIO_InitStructure);

    /* SDA：开漏输出，释放总线时高阻，由模块上拉电阻拉高；读 IDR 即得总线电平 */
    GPIO_InitStructure.GPIO_Pin = I2C_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_Init(I2C_SDA_PORT, &GPIO_InitStructure);

    I2C_SCL_H();
    I2C_SDA_H();
}

void I2C_Start(void)
{
    I2C_SDA_H();
    I2C_SCL_H();
    I2C_Delay();
    I2C_SDA_L();          /* SCL 高时 SDA 出现下降沿 = 起始信号 */
    I2C_Delay();
    I2C_SCL_L();
}

void I2C_Stop(void)
{
    I2C_SCL_L();
    I2C_SDA_L();
    I2C_Delay();
    I2C_SCL_H();
    I2C_Delay();
    I2C_SDA_H();          /* SCL 高时 SDA 出现上升沿 = 停止信号 */
}

uint8_t I2C_WaitAck(void)
{
    uint8_t ack;

    I2C_SDA_H();          /* 释放 SDA，交出总线控制权 */
    I2C_Delay();
    I2C_SCL_H();
    I2C_Delay();
    ack = (uint8_t)I2C_SDA_READ();
    I2C_SCL_L();
    I2C_Delay();

    return ack;           /* 0 = 应答，1 = 无应答 */
}

void I2C_SendByte(uint8_t byte)
{
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        I2C_SCL_L();
        if (byte & 0x80)
        {
            I2C_SDA_H();
        }
        else
        {
            I2C_SDA_L();
        }
        I2C_Delay();
        I2C_SCL_H();
        I2C_Delay();
        byte <<= 1;
    }
    I2C_SCL_L();
}

/* ack=0 发送应答，ack=1 发送非应答（读最后一个字节时用） */
uint8_t I2C_ReadByte(uint8_t ack)
{
    uint8_t i;
    uint8_t value = 0;

    I2C_SDA_H();          /* 释放 SDA */
    for (i = 0; i < 8; i++)
    {
        value <<= 1;
        I2C_SCL_L();
        I2C_Delay();
        I2C_SCL_H();
        I2C_Delay();
        if (I2C_SDA_READ())
        {
            value |= 0x01;
        }
    }
    I2C_SCL_L();

    if (ack == 0)
    {
        I2C_SDA_L();
    }
    else
    {
        I2C_SDA_H();
    }
    I2C_Delay();
    I2C_SCL_H();
    I2C_Delay();
    I2C_SCL_L();

    return value;
}
