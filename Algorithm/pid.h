/**
 * @file    pid.h
 * @brief   PID controllers for smart car control system
 *
 * Three independent controllers:
 *   SpeedPID     — forward speed control (encoder → PWM)
 *   DirectionPID — cascaded: outer angle loop → inner gyro loop
 *                  (MPU6050 yaw → outer → target gyro → inner → diff PWM)
 *
 * Reference: EddyCliff/STM32-Intelligent-Car, 平衡车(gitee.com/dian_zhou)
 */
#ifndef __PID_H
#define __PID_H

#include <stdint.h>

/* ================================================================== */
/*  Single PID Controller                                              */
/* ================================================================== */
typedef struct {
    /* Gains */
    float Kp;
    float Ki;
    float Kd;

    /* Limits */
    float output_limit;     /* ± saturation */
    float integral_limit;   /* anti-windup clamp */
    float deadband;         /* deadband near zero (0 = disabled) */

    /* State */
    float integral;
    float last_error;
    float output;

    /* For incremental mode */
    float last_err_1;
    float last_err_2;
} PID_t;

void  PID_Init(PID_t *p);
void  PID_SetGain(PID_t *p, float kp, float ki, float kd);
void  PID_SetLimit(PID_t *p, float out_max, float int_max);
void  PID_SetDeadband(PID_t *p, float db);
void  PID_Reset(PID_t *p);

/* Positional: u = Kp*e + Ki*Σe + Kd*(e - e_prev) */
float PID_Positional(PID_t *p, float target, float actual);

/* Incremental: Δu = Kp*(e1-e2) + Ki*e1 + Kd*(e1-2*e2+e3) */
float PID_Incremental(PID_t *p, float target, float actual);

/* ================================================================== */
/*  Cascade Controller (outer → inner)                                 */
/* ================================================================== */
typedef struct {
    PID_t outer;        /* Position/angle loop */
    PID_t inner;        /* Velocity/gyro loop  */

    float inner_target; /* computed by outer, fed to inner */
    float output;
} PID_Cascade_t;

void  PID_Cascade_Init(PID_Cascade_t *c,
                       float kp_o, float ki_o, float kd_o,
                       float kp_i, float ki_i, float kd_i);
void  PID_Cascade_SetLimit(PID_Cascade_t *c, float out_max, float int_max);
void  PID_Cascade_Reset(PID_Cascade_t *c);

/**
 * @brief  Compute cascade PID output
 * @param  c            Controller
 * @param  outer_target Outer loop setpoint (e.g. target angle)
 * @param  outer_fb     Outer loop feedback (e.g. measured angle)
 * @param  inner_fb     Inner loop feedback (e.g. gyro Z)
 * @return Control output
 */
float PID_Cascade_Calc(PID_Cascade_t *c,
                       float outer_target, float outer_fb,
                       float inner_fb);

#endif /* __PID_H */
