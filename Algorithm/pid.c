/**
 * @file    pid.c
 * @brief   PID controller implementations with cascade support
 */
#include "pid.h"
#include <string.h>

/* ------------------------------------------------------------------ */
/*  Single PID                                                         */
/* ------------------------------------------------------------------ */

void PID_Init(PID_t *p)
{
    memset(p, 0, sizeof(PID_t));
}

void PID_SetGain(PID_t *p, float kp, float ki, float kd)
{
    p->Kp = kp;
    p->Ki = ki;
    p->Kd = kd;
}

void PID_SetLimit(PID_t *p, float out_max, float int_max)
{
    p->output_limit   = out_max;
    p->integral_limit = int_max;
}

void PID_SetDeadband(PID_t *p, float db)
{
    p->deadband = db;
}

void PID_Reset(PID_t *p)
{
    p->integral     = 0.0f;
    p->last_error   = 0.0f;
    p->last_err_1   = 0.0f;
    p->last_err_2   = 0.0f;
    p->output       = 0.0f;
}

float PID_Positional(PID_t *p, float target, float actual)
{
    float error = target - actual;

    /* Deadband */
    if (p->deadband > 0.0f && error > -p->deadband && error < p->deadband)
        error = 0.0f;

    /* Integral with anti-windup clamping */
    p->integral += error;
    if (p->integral >  p->integral_limit) p->integral =  p->integral_limit;
    if (p->integral < -p->integral_limit) p->integral = -p->integral_limit;

    /* Derivative on measurement (avoid derivative kick) */
    float derivative = -(actual - p->last_error);

    p->output = p->Kp * error
              + p->Ki * p->integral
              + p->Kd * derivative;

    /* Output saturation */
    if (p->output >  p->output_limit) p->output =  p->output_limit;
    if (p->output < -p->output_limit) p->output = -p->output_limit;

    p->last_error = actual;
    return p->output;
}

float PID_Incremental(PID_t *p, float target, float actual)
{
    float error = target - actual;

    /* Δu = Kp*(e1-e2) + Ki*e1 + Kd*(e1-2*e2+e3) */
    float delta = p->Kp * (error - p->last_err_1)
                + p->Ki * error
                + p->Kd * (error - 2.0f * p->last_err_1 + p->last_err_2);

    p->last_err_2 = p->last_err_1;
    p->last_err_1 = error;

    return delta;
}

/* ------------------------------------------------------------------ */
/*  Cascade PID                                                        */
/* ------------------------------------------------------------------ */

void PID_Cascade_Init(PID_Cascade_t *c,
                      float kp_o, float ki_o, float kd_o,
                      float kp_i, float ki_i, float kd_i)
{
    PID_Init(&c->outer);
    PID_Init(&c->inner);
    PID_SetGain(&c->outer, kp_o, ki_o, kd_o);
    PID_SetGain(&c->inner, kp_i, ki_i, kd_i);
    c->inner_target = 0.0f;
    c->output       = 0.0f;
}

void PID_Cascade_SetLimit(PID_Cascade_t *c, float out_max, float int_max)
{
    PID_SetLimit(&c->outer, out_max, int_max);
    PID_SetLimit(&c->inner, out_max, int_max);
}

void PID_Cascade_Reset(PID_Cascade_t *c)
{
    PID_Reset(&c->outer);
    PID_Reset(&c->inner);
    c->inner_target = 0.0f;
    c->output       = 0.0f;
}

float PID_Cascade_Calc(PID_Cascade_t *c,
                       float outer_target, float outer_fb,
                       float inner_fb)
{
    /* Outer loop: angle error → target angular velocity */
    c->inner_target = PID_Positional(&c->outer, outer_target, outer_fb);

    /* Inner loop: angular velocity error → differential PWM */
    c->output = PID_Positional(&c->inner, c->inner_target, inner_fb);

    return c->output;
}
