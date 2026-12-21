#ifndef __BSP_I2C_H
#define __BSP_I2C_H

#include "stm32f10x.h"

/*
 * 软件 I2C 引脚定义（用户实际接线）
 *   SCL -> PB13
 *   SDA -> PB12
 * 只改下面 4 个宏即可换接口；MPU6050 模块板载 4.7k 上拉到 3.3V。
 */
#define I2C_SCL_PORT    GPIOB
#define I2C_SCL_CLK     RCC_APB2Periph_GPIOB
#define I2C_SCL_PIN     GPIO_Pin_13
#define I2C_SDA_PORT    GPIOB
#define I2C_SDA_CLK     RCC_APB2Periph_GPIOB
#define I2C_SDA_PIN     GPIO_Pin_12

#define I2C_SCL_H()     GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN)
#define I2C_SCL_L()     GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN)
#define I2C_SDA_H()     GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN)
#define I2C_SDA_L()     GPIO_ResetBits(I2C_SDA_PORT, I2C_SDA_PIN)
#define I2C_SDA_READ()  GPIO_ReadInputDataBit(I2C_SDA_PORT, I2C_SDA_PIN)

void SoftI2C_Init(void);
void I2C_Start(void);
void I2C_Stop(void);
uint8_t I2C_WaitAck(void);
void I2C_SendByte(uint8_t byte);
uint8_t I2C_ReadByte(uint8_t ack);

#endif
