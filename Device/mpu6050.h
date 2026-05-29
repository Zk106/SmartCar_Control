/**
 * @file    mpu6050.h
 * @brief   MPU6050 6-axis IMU driver (IIC)
 */
#ifndef __MPU6050_H
#define __MPU6050_H

#include <stdint.h>

/* MPU6050 IIC address (AD0=GND → 0x68) */
#define MPU6050_ADDR        0x68

/* Register map */
#define MPU6050_RA_SMPLRT_DIV    0x19
#define MPU6050_RA_CONFIG        0x1A
#define MPU6050_RA_GYRO_CONFIG   0x1B
#define MPU6050_RA_ACCEL_CONFIG  0x1C
#define MPU6050_RA_PWR_MGMT_1    0x6B
#define MPU6050_RA_WHO_AM_I      0x75

int MPU6050_Init(void);
int MPU6050_ReadAccel(int16_t *ax, int16_t *ay, int16_t *az);
int MPU6050_ReadGyro(int16_t *gx, int16_t *gy, int16_t *gz);
int MPU6050_DMP_Init(void);
int MPU6050_DMP_GetData(int16_t quat[4]);

#endif /* __MPU6050_H */
