/**
 * @file    car_control.h
 * @brief   Smart car control — 3-loop architecture
 *
 * Control architecture (參考 EddyCliff + 平衡车项目):
 *
 *   Speed Loop:     目标速度 → PID(编码器反馈) → 基础PWM
 *   Direction Loop: (串级)
 *     Outer: 目标角度 → PID(MPU6050角度反馈) → 目标角速度
 *     Inner: 目标角速度 → PID(MPU6050陀螺仪Z轴反馈) → 差速PWM
 *
 *   最终输出:
 *     Left_PWM  = Base_PWM - Diff_PWM
 *     Right_PWM = Base_PWM + Diff_PWM
 */
#ifndef __CAR_CONTROL_H
#define __CAR_CONTROL_H

#include <stdint.h>

/* ================================================================== */
/*  Running Mode                                                       */
/* ================================================================== */
typedef enum {
    CAR_MODE_IDLE       = 0,    /* Stop */
    CAR_MODE_FORWARD    = 1,    /* Straigh line */
    CAR_MODE_TURN       = 2,    /* Servo-controlled turn */
    CAR_MODE_BLIND      = 3,    /* IMU blind-zone assist */
    CAR_MODE_BOOTLOAD   = 4     /* Enter bootloader */
} CarMode;

/* ================================================================== */
/*  Telemetry data (for debug / OLED)                                  */
/* ================================================================== */
typedef struct {
    float target_speed;         /* mm/s */
    float actual_speed;         /* mm/s */
    float target_angle;         /* ° */
    float actual_angle;         /* ° (yaw from MPU6050) */
    float gyro_z;               /* °/s */
    int16_t pwm_left;
    int16_t pwm_right;
} CarTelemetry;

/* ================================================================== */
/*  API                                                                */
/* ================================================================== */

/**
 * @brief  Initialize all control parameters and PID gains
 */
void CarControl_Init(void);

/**
 * @brief  Set target forward speed
 * @param  speed_cms  Speed in cm/s (positive = forward)
 */
void CarControl_SetSpeed(float speed_cms);

/**
 * @brief  Set target direction angle
 * @param  angle_deg  Target yaw angle in degrees
 */
void CarControl_SetDirection(float angle_deg);

/**
 * @brief  Switch running mode
 */
void CarControl_SetMode(CarMode mode);

/**
 * @brief  Get mode
 */
CarMode CarControl_GetMode(void);

/**
 * @brief  Main 10ms control tick — call from timer interrupt or task
 *
 * Flow:
 *   1. Read encoders → calc actual speed
 *   2. Read MPU6050 → get yaw angle + gyro Z
 *   3. Speed PID → base PWM
 *   4. Direction cascade PID → diff PWM
 *   5. Combine → Motor_SetBoth()
 */
void CarControl_Tick(void);

/**
 * @brief  Get latest telemetry for display/debug
 */
CarTelemetry* CarControl_GetTelemetry(void);

#endif /* __CAR_CONTROL_H */
