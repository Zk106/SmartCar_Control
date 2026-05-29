/**
 * @file    attitude.c
 * @brief   Attitude estimation via Mahony quaternion filter
 *
 * Replaces DMP-based approach with software Mahony AHRS.
 * Reads raw MPU6050 accel/gyro, runs Mahony filter, outputs Euler angles.
 */
#include "attitude.h"
#include "mahony.h"
#include "Device/mpu6050.h"

/* Gyro sensitivity for ±2000°/s: 16.4 LSB/°/s */
#define GYRO_SCALE  16.4f

static Mahony_t mahony;
static int initialized = 0;

int Attitude_Init(void)
{
    if (MPU6050_Init() != 0)
        return -1;

    /* 10ms sample period, Kp=0.5 (fast convergence), Ki=0.05 (gyro bias) */
    Mahony_Init(&mahony, 0.01f, 0.5f, 0.05f);

    /* Prime filter with initial accelerometer reading */
    int16_t ax, ay, az, gx, gy, gz;
    if (MPU6050_ReadAccel(&ax, &ay, &az) == 0 &&
        MPU6050_ReadGyro(&gx, &gy, &gz) == 0) {
        Mahony_Update(&mahony, (float)ax, (float)ay, (float)az,
                               (float)gx / GYRO_SCALE,
                               (float)gy / GYRO_SCALE,
                               (float)gz / GYRO_SCALE);
    }

    initialized = 1;
    return 0;
}

int Attitude_Update(Attitude_Data *out)
{
    if (!initialized) return -1;

    int16_t ax, ay, az, gx, gy, gz;
    if (MPU6050_ReadAccel(&ax, &ay, &az) != 0 ||
        MPU6050_ReadGyro(&gx, &gy, &gz) != 0)
        return -1;

    /* Convert gyro to °/s; accel normalized internally by filter */
    Mahony_Update(&mahony,
                  (float)ax, (float)ay, (float)az,
                  (float)gx / GYRO_SCALE,
                  (float)gy / GYRO_SCALE,
                  (float)gz / GYRO_SCALE);

    Mahony_GetEuler(&mahony, &out->roll, &out->pitch, &out->yaw);
    out->data_ready = 1;

    return 0;
}
