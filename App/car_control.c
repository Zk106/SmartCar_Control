/**
 * @file    car_control.c
 * @brief   Three-loop car control implementation
 *
 * Speed loop + cascaded direction loop (Mahony quaternion attitude).
 * Coding style references:
 *   - 平衡车项目 gitee.com/dian_zhou:  App/Com/Dri layered PID architecture
 *   - EddyCliff/STM32-Intelligent-Car:  Balance + Velocity + Turn summing
 */
#include "car_control.h"
#include "Driver/timer.h"
#include "Device/motor.h"
#include "Device/encoder.h"
#include "Device/mpu6050.h"
#include "Algorithm/pid.h"
#include "Algorithm/filter.h"
#include "Algorithm/attitude.h"

/* ================================================================== */
/*  Static state                                                       */
/* ================================================================== */
static CarMode current_mode = CAR_MODE_IDLE;

/* PID controllers */
static PID_t        speed_pid;          /* Speed loop              */
static PID_Cascade_t dir_cascade;       /* Direction cascade loop  */

/* Low-pass filter for gyro noise */
static LPFilter_Handle gyro_filter;

/* Parameters */
static float target_speed   = 0.0f;     /* cm/s */
static float target_angle   = 0.0f;     /* degrees */

/* Telemetry */
static CarTelemetry tel;

/* Wheel params */
#define WHEEL_RADIUS_CM    3.25f       /* 65mm diameter */
#define ENCODER_PPR        390         /* pulses per rev (×4 for quadrature) */
#define CONTROL_PERIOD_S   0.01f       /* 10ms */

/* ================================================================== */
/*  Internal helpers                                                   */
/* ================================================================== */

/** cm/s → encoder pulse count per 10ms */
static float speed_to_pulse(float speed_cms)
{
    /* RPM = (speed_cms * 60) / (2πR)
       pulses/10ms = RPM * PPR / 6000 */
    float rpm = speed_cms * 60.0f / (2.0f * 3.14159f * WHEEL_RADIUS_CM);
    return rpm * (float)ENCODER_PPR / 6000.0f;
}

/** encoder pulses per 10ms → cm/s */
static float pulse_to_speed(int16_t pulses)
{
    float rpm = (float)pulses * 6000.0f / (float)ENCODER_PPR;
    return rpm * 2.0f * 3.14159f * WHEEL_RADIUS_CM / 60.0f;
}

/* ================================================================== */
/*  Public API                                                         */
/* ================================================================== */

void CarControl_Init(void)
{
    /* Speed PID: Kp=2.0, Ki=0.15, Kd=0.08 */
    PID_Init(&speed_pid);
    PID_SetGain(&speed_pid, 2.0f, 0.15f, 0.08f);
    PID_SetLimit(&speed_pid, 5000, 300);
    PID_SetDeadband(&speed_pid, 0.5f);

    /* Direction cascade:
     *   Outer (angle):  Kp=8.0, Ki=0.0,  Kd=0.5  → target angular velocity
     *   Inner (gyro):   Kp=3.5, Ki=0.05, Kd=0.1  → diff PWM */
    PID_Cascade_Init(&dir_cascade, 8.0f, 0.0f, 0.5f,
                                   3.5f, 0.05f, 0.1f);
    PID_Cascade_SetLimit(&dir_cascade, 3000, 200);

    /* Gyro low-pass: α=0.3 */
    LPFilter_Init(&gyro_filter, 0.3f);

    /* Init attitude estimation (Mahony filter) */
    Attitude_Init();

    /* Init telemetry */
    tel.target_speed = 0;
    tel.actual_speed = 0;
    tel.pwm_left   = 0;
    tel.pwm_right  = 0;

    current_mode = CAR_MODE_IDLE;
}

void CarControl_SetSpeed(float speed_cms)
{
    target_speed = speed_cms;
}

void CarControl_SetDirection(float angle_deg)
{
    target_angle = angle_deg;
}

void CarControl_SetMode(CarMode mode)
{
    if (mode == CAR_MODE_IDLE) {
        Motor_Brake();
        PID_Reset(&speed_pid);
        PID_Cascade_Reset(&dir_cascade);
    }
    current_mode = mode;
}

CarMode CarControl_GetMode(void)
{
    return current_mode;
}

CarTelemetry* CarControl_GetTelemetry(void)
{
    return &tel;
}

/* ================================================================== */
/*  10ms Control Tick — the core of the entire system                  */
/* ================================================================== */

void CarControl_Tick(void)
{
    if (current_mode == CAR_MODE_IDLE) {
        return; /* Motor_Brake already called in SetMode */
    }

    /* --------------------------------------------------------------- */
    /*  1. Read encoders (reset after read, per-cycle accumulation)    */
    /* --------------------------------------------------------------- */
    int16_t enc_l = Encoder_Read(0);
    int16_t enc_r = Encoder_Read(1);
    Encoder_Reset(0);
    Encoder_Reset(1);

    int16_t enc_avg = (enc_l + enc_r) / 2;       /* forward speed   */
    int16_t enc_diff = (enc_r - enc_l) / 2;      /* rotation detect */

    tel.actual_speed = pulse_to_speed(enc_avg);

    /* --------------------------------------------------------------- */
    /*  2. Attitude estimation (Mahony quaternion filter)               */
    /* --------------------------------------------------------------- */
    Attitude_Data att;
    if (Attitude_Update(&att) == 0) {
        tel.actual_angle = att.yaw;
    }

    /* Read gyro Z for inner cascade loop */
    {
        int16_t gx, gy, gz;
        MPU6050_ReadGyro(&gx, &gy, &gz);
        float gyro_z = (float)gz / 16.4f;
        gyro_z = LPFilter_Update(&gyro_filter, gyro_z);
        tel.gyro_z = gyro_z;
    }

    /* --------------------------------------------------------------- */
    /*  3. Speed PID → base PWM                                        */
    /* --------------------------------------------------------------- */
    float target_pulse = speed_to_pulse(target_speed);
    float base_pwm = PID_Positional(&speed_pid, target_pulse, (float)enc_avg);

    /* --------------------------------------------------------------- */
    /*  4. Direction cascade PID → diff PWM                            */
    /* --------------------------------------------------------------- */
    float diff_pwm = 0.0f;
    if (current_mode == CAR_MODE_FORWARD) {
        /* Straight: maintain target_angle (usually 0) */
        diff_pwm = PID_Cascade_Calc(&dir_cascade,
                                     target_angle, tel.actual_angle,
                                     tel.gyro_z);
    } else if (current_mode == CAR_MODE_TURN) {
        /* Turning: set target angle directly */
        diff_pwm = PID_Cascade_Calc(&dir_cascade,
                                     target_angle, tel.actual_angle,
                                     tel.gyro_z);
    } else if (current_mode == CAR_MODE_BLIND) {
        /* Blind zone: IMU-assisted turn */
        diff_pwm = PID_Cascade_Calc(&dir_cascade,
                                     target_angle, tel.actual_angle,
                                     tel.gyro_z);
    }

    /* --------------------------------------------------------------- */
    /*  5. Combine → motor output                                      */
    /* --------------------------------------------------------------- */
    int16_t pwm_l = (int16_t)(base_pwm - diff_pwm);
    int16_t pwm_r = (int16_t)(base_pwm + diff_pwm);

    /* Clamp */
    if (pwm_l >  5000) pwm_l = 5000;
    if (pwm_l < -5000) pwm_l = -5000;
    if (pwm_r >  5000) pwm_r = 5000;
    if (pwm_r < -5000) pwm_r = -5000;

    Motor_SetBoth(pwm_l, pwm_r);

    /* Update telemetry */
    tel.pwm_left  = pwm_l;
    tel.pwm_right = pwm_r;
    tel.target_speed = target_speed;
}
