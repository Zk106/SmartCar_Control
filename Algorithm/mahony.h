/**
 * @file    mahony.h
 * @brief   Mahony AHRS filter — quaternion-based attitude estimation
 *
 * Fuses accelerometer + gyroscope for drift-free roll/pitch/yaw.
 * Reference: "Complementary filter design on SO(3)" — Mahony et al.
 */
#ifndef __MAHONY_H
#define __MAHONY_H

#include <stdint.h>

typedef struct {
    float q[4];             /* Quaternion: qw, qx, qy, qz */
    float Kp;               /* Proportional gain (convergence rate) */
    float Ki;               /* Integral gain (gyro bias tracking) */
    float integral[3];      /* Integral feedback (gyro bias estimate) */
    float sample_period;    /* Sample period in seconds */
} Mahony_t;

/**
 * @brief  Initialize Mahony filter
 * @param  f              Filter handle
 * @param  sample_period  dt in seconds (e.g. 0.01f for 100Hz)
 * @param  Kp             Proportional gain (start with 0.5f)
 * @param  Ki             Integral gain (start with 0.0f, 0.05f for bias)
 */
void Mahony_Init(Mahony_t *f, float sample_period, float Kp, float Ki);

/**
 * @brief  Update filter with new IMU data
 * @param  f   Filter handle
 * @param  ax, ay, az  Accelerometer (raw or scaled, normalized internally)
 * @param  gx, gy, gz  Gyroscope in degrees/second
 */
void Mahony_Update(Mahony_t *f, float ax, float ay, float az,
                   float gx, float gy, float gz);

/**
 * @brief  Get Euler angles from quaternion
 * @param  f      Filter handle
 * @param  roll   Output: roll angle in degrees  (-180..+180)
 * @param  pitch  Output: pitch angle in degrees  (-90..+90)
 * @param  yaw    Output: yaw angle in degrees    (-180..+180)
 */
void Mahony_GetEuler(const Mahony_t *f, float *roll, float *pitch, float *yaw);

#endif /* __MAHONY_H */
