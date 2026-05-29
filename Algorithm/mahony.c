/**
 * @file    mahony.c
 * @brief   Mahony AHRS filter implementation
 *
 * Algorithm:
 *   1. Normalize accelerometer
 *   2. Cross-product of estimated vs measured gravity → error
 *   3. PI controller on gyro (proportional + integral feedback)
 *   4. Integrate quaternion with corrected gyro (rad/s)
 *   5. Normalize quaternion
 *   6. Quaternion → Euler angles
 *
 * Reference:
 *   Mahony, R., Hamel, T., & Pflimlin, J-M. (2008)
 *   "Nonlinear Complementary Filters on the Special Orthogonal Group"
 */
#include "mahony.h"
#include <math.h>

#define DEG_TO_RAD  0.01745329252f
#define RAD_TO_DEG  57.295779513f

/* ================================================================== */
/*  Init                                                                */
/* ================================================================== */

void Mahony_Init(Mahony_t *f, float sample_period, float Kp, float Ki)
{
    f->q[0] = 1.0f;    /* qw */
    f->q[1] = 0.0f;    /* qx */
    f->q[2] = 0.0f;    /* qy */
    f->q[3] = 0.0f;    /* qz */
    f->Kp = Kp;
    f->Ki = Ki;
    f->integral[0] = 0.0f;
    f->integral[1] = 0.0f;
    f->integral[2] = 0.0f;
    f->sample_period = sample_period;
}

/* ================================================================== */
/*  Update                                                              */
/* ================================================================== */

void Mahony_Update(Mahony_t *f, float ax, float ay, float az,
                   float gx, float gy, float gz)
{
    float norm;
    float vx, vy, vz;       /* Estimated gravity from quaternion */
    float ex, ey, ez;       /* Cross-product error */
    float qa, qb, qc, qd;

    /* ---- 1. Normalize accelerometer ---- */
    norm = sqrtf(ax * ax + ay * ay + az * az);
    if (norm < 1e-6f) return;
    norm = 1.0f / norm;
    ax *= norm;
    ay *= norm;
    az *= norm;

    /* ---- 2. Estimated gravity direction from quaternion ----
     * Rotate [0,0,1] by q: v = q * [0,0,0,1] * q_conj
     *   vx = 2*(q1*q3 - q0*q2)
     *   vy = 2*(q0*q1 + q2*q3)
     *   vz = q0^2 - q1^2 - q2^2 + q3^2
     */
    qa = f->q[0];
    qb = f->q[1];
    qc = f->q[2];
    qd = f->q[3];

    vx = 2.0f * (qb * qd - qa * qc);
    vy = 2.0f * (qa * qb + qc * qd);
    vz = qa * qa - qb * qb - qc * qc + qd * qd;

    /* ---- 3. Cross-product error (measured × estimated) ---- */
    ex = ay * vz - az * vy;
    ey = az * vx - ax * vz;
    ez = ax * vy - ay * vx;

    /* ---- 4. PI controller on gyro ---- */
    if (f->Ki > 0.0f) {
        f->integral[0] += f->Ki * ex * f->sample_period;
        f->integral[1] += f->Ki * ey * f->sample_period;
        f->integral[2] += f->Ki * ez * f->sample_period;
        gx += f->integral[0];
        gy += f->integral[1];
        gz += f->integral[2];
    }
    gx += f->Kp * ex;
    gy += f->Kp * ey;
    gz += f->Kp * ez;

    /* ---- 5. Integrate quaternion ----
     * q_dot = 0.5 * q * omega_quat
     * where omega_quat = [0, gx_rad, gy_rad, gz_rad]
     *   dqw/dt = 0.5 * (-qx*gx_rad - qy*gy_rad - qz*gz_rad)
     *   dqx/dt = 0.5 * ( qw*gx_rad + qy*gz_rad - qz*gy_rad)
     *   dqy/dt = 0.5 * ( qw*gy_rad - qx*gz_rad + qz*gx_rad)
     *   dqz/dt = 0.5 * ( qw*gz_rad + qx*gy_rad - qy*gx_rad)
     */
    {
        float gx_rad = gx * DEG_TO_RAD;
        float gy_rad = gy * DEG_TO_RAD;
        float gz_rad = gz * DEG_TO_RAD;
        float dt = f->sample_period;

        f->q[0] += 0.5f * (-qb * gx_rad - qc * gy_rad - qd * gz_rad) * dt;
        f->q[1] += 0.5f * ( qa * gx_rad + qd * gz_rad - qc * gy_rad) * dt;
        f->q[2] += 0.5f * ( qa * gy_rad - qb * gz_rad + qd * gx_rad) * dt;
        f->q[3] += 0.5f * ( qa * gz_rad + qb * gy_rad - qc * gx_rad) * dt;
    }

    /* ---- 6. Normalize quaternion ---- */
    norm = sqrtf(f->q[0] * f->q[0] + f->q[1] * f->q[1] +
                 f->q[2] * f->q[2] + f->q[3] * f->q[3]);
    if (norm < 1e-6f) {
        /* Reset on catastrophic failure */
        f->q[0] = 1.0f;
        return;
    }
    norm = 1.0f / norm;
    f->q[0] *= norm;
    f->q[1] *= norm;
    f->q[2] *= norm;
    f->q[3] *= norm;
}

/* ================================================================== */
/*  Euler angles                                                        */
/* ================================================================== */

void Mahony_GetEuler(const Mahony_t *f, float *roll, float *pitch, float *yaw)
{
    float qw = f->q[0], qx = f->q[1], qy = f->q[2], qz = f->q[3];

    *roll  = atan2f(2.0f * (qw * qx + qy * qz),
                    1.0f - 2.0f * (qx * qx + qy * qy)) * RAD_TO_DEG;
    *pitch = asinf(2.0f * (qw * qy - qz * qx)) * RAD_TO_DEG;
    *yaw   = atan2f(2.0f * (qw * qz + qx * qy),
                    1.0f - 2.0f * (qy * qy + qz * qz)) * RAD_TO_DEG;
}
