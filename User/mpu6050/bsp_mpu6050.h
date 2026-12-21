#ifndef __BSP_MPU6050_H
#define __BSP_MPU6050_H

#include "stm32f10x.h"

/* AD0 接 GND 时 7 位地址为 0x68；接 3.3V 时为 0x69 */
#define MPU6050_ADDR       0x68
#define MPU6050_W_ADDR     (MPU6050_ADDR << 1)
#define MPU6050_R_ADDR     ((MPU6050_ADDR << 1) | 0x01)

/* 常用寄存器 */
#define MPU6050_REG_SMPLRT_DIV   0x19
#define MPU6050_REG_CONFIG       0x1A
#define MPU6050_REG_GYRO_CONFIG  0x1B
#define MPU6050_REG_ACCEL_CONFIG 0x1C
#define MPU6050_REG_ACCEL_XOUT_H 0x3B
#define MPU6050_REG_PWR_MGMT_1   0x6B
#define MPU6050_REG_WHO_AM_I     0x75

uint8_t MPU6050_Init(void);
uint8_t MPU6050_ReadID(void);
uint8_t MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az);

#endif
