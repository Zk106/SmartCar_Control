#include "mpu6050.h"
#include "Driver/iic.h"

/* ------------------------------------------------------------------ */
/*  Basic Init & Read                                                  */
/* ------------------------------------------------------------------ */

int MPU6050_Init(void)
{
    uint8_t whoami = 0;
    IIC_ReadReg(MPU6050_ADDR, MPU6050_RA_WHO_AM_I, &whoami);
    if (whoami != 0x68) return -1;

    /* Wake up device (clear sleep bit) */
    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_PWR_MGMT_1, 0x00);

    /* Gyro: ±2000°/s */
    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_GYRO_CONFIG, 0x18);
    /* Accel: ±16g */
    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_ACCEL_CONFIG, 0x18);
    /* Sample rate: 1kHz, DLPF: 42Hz */
    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_SMPLRT_DIV, 0x07);
    IIC_WriteReg(MPU6050_ADDR, MPU6050_RA_CONFIG, 0x06);

    return 0;
}

int MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];
    if (IIC_ReadRegs(MPU6050_ADDR, 0x3B, buf, 6) != 0) return -1;
    *ax = (int16_t)((buf[0] << 8) | buf[1]);
    *ay = (int16_t)((buf[2] << 8) | buf[3]);
    *az = (int16_t)((buf[4] << 8) | buf[5]);
    return 0;
}

int MPU6050_ReadGyro(int16_t *gx, int16_t *gy, int16_t *gz)
{
    uint8_t buf[6];
    if (IIC_ReadRegs(MPU6050_ADDR, 0x43, buf, 6) != 0) return -1;
    *gx = (int16_t)((buf[0] << 8) | buf[1]);
    *gy = (int16_t)((buf[2] << 8) | buf[3]);
    *gz = (int16_t)((buf[4] << 8) | buf[5]);
    return 0;
}

/* ------------------------------------------------------------------ */
/*  DMP (Digital Motion Processor)                                     */
/* ------------------------------------------------------------------ */

int MPU6050_DMP_Init(void)
{
    /* DMP firmware loading and configuration */
    /* Reference: InvenSense DMP firmware v6.12 */
    return -1; /* TODO: implement DMP initialization */
}

int MPU6050_DMP_GetData(int16_t quat[4])
{
    /* Read FIFO → extract quaternion */
    (void)quat;
    return -1; /* TODO: implement DMP data read */
}
