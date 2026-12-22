#include "bsp_mpu6050.h"
#include "bsp_i2c.h"

/* 上电复位后的软件延时（约 1ms/单位 @72MHz） */
static void MPU6050_DelayMs(uint16_t ms)
{
    volatile uint32_t i;

    while (ms > 0)
    {
        for (i = 0; i < 18000; i++)
        {
        }
        ms--;
    }
}

static uint8_t MPU6050_WriteReg(uint8_t reg, uint8_t data)
{
    uint8_t ret = 0;

    I2C_Start();
    I2C_SendByte(MPU6050_W_ADDR);
    ret |= I2C_WaitAck();
    I2C_SendByte(reg);
    ret |= I2C_WaitAck();
    I2C_SendByte(data);
    ret |= I2C_WaitAck();
    I2C_Stop();

    return ret;
}

/* 连续读：先写寄存器地址，再重复起始读数据；最后一个字节发 NACK */
static uint8_t MPU6050_ReadRegs(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t ret = 0;
    uint8_t i;

    I2C_Start();
    I2C_SendByte(MPU6050_W_ADDR);
    ret |= I2C_WaitAck();
    I2C_SendByte(reg);
    ret |= I2C_WaitAck();

    I2C_Start();                       /* 重复起始，不释放总线 */
    I2C_SendByte(MPU6050_R_ADDR);
    ret |= I2C_WaitAck();

    for (i = 0; i < len; i++)
    {
        buf[i] = I2C_ReadByte((uint8_t)(i == (uint8_t)(len - 1) ? 1 : 0));
    }
    I2C_Stop();

    return ret;
}

uint8_t MPU6050_ReadID(void)
{
    uint8_t id = 0;

    if (MPU6050_ReadRegs(MPU6050_REG_WHO_AM_I, &id, 1) != 0)
    {
        return 0;
    }
    return id;
}

uint8_t MPU6050_Init(void)
{
    uint8_t id;

    SoftI2C_Init();
    MPU6050_DelayMs(100);              /* 等待模块上电稳定 */

    MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x80); /* 复位 */
    MPU6050_DelayMs(100);
    MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x01); /* 唤醒，时钟源=陀螺仪 X */
    MPU6050_WriteReg(MPU6050_REG_SMPLRT_DIV, 0x07); /* 采样率 125Hz */
    MPU6050_WriteReg(MPU6050_REG_CONFIG,       0x00);
    MPU6050_WriteReg(MPU6050_REG_GYRO_CONFIG,  0x00); /* ±250dps */
    MPU6050_WriteReg(MPU6050_REG_ACCEL_CONFIG, 0x00); /* ±2g，16384 LSB/g */

    id = MPU6050_ReadID();
    /* 0x68=MPU6050；0x70/0x71/0x72=MPU6500/MPU9250 兼容芯片（加速度寄存器兼容） */
    if ((id != 0x68) && (id != 0x70) && (id != 0x71) && (id != 0x72))
    {
        return 1;                      /* WHO_AM_I 校验失败（接线/I2C 时序/芯片型号不符） */
    }
    return 0;
}

/* 返回 0 成功；数据为原始 16 位有符号值（±2g 时 16384 LSB = 1g） */
uint8_t MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];

    if (MPU6050_ReadRegs(MPU6050_REG_ACCEL_XOUT_H, buf, 6) != 0)
    {
        return 1;
    }

    *ax = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    *ay = (int16_t)(((uint16_t)buf[2] << 8) | buf[3]);
    *az = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);

    return 0;
}
