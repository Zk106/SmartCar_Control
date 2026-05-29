#ifndef __MOTOR_H
#define __MOTOR_H

#include <stdint.h>

/**
 * @brief  Motor direction
 */
typedef enum {
    MOTOR_FORWARD  = 0,
    MOTOR_BACKWARD = 1,
    MOTOR_STOP     = 2
} MotorDir;

/**
 * @brief  Initialize motor GPIO and PWM
 */
void Motor_Init(void);

/**
 * @brief  Set speed for a single motor
 * @param  idx   0 = left, 1 = right
 * @param  dir   Direction
 * @param  speed PWM pulse value (0 = stop, >0 = speed)
 */
void Motor_SetSpeed(uint8_t idx, MotorDir dir, uint16_t speed);

/**
 * @brief  Set speed for both motors
 * @param  left_speed
 * @param  right_speed
 *         Positive = forward, Negative = backward, 0 = stop
 */
void Motor_SetBoth(int16_t left_speed, int16_t right_speed);

/**
 * @brief  Emergency stop
 */
void Motor_Brake(void);

#endif /* __MOTOR_H */
