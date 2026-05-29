#ifndef __TIMER_H
#define __TIMER_H

#include <stdint.h>

/* Timer clock (72MHz APB2, 72MHz APB1 with ×2) */

/**
 * @brief  Initialize TIM1 for PWM output (motor control)
 * @param  period  PWM period (auto-reload value)
 * @param  prescaler  Clock prescaler
 */
void TIM_PWM_Init(uint16_t period, uint16_t prescaler);

/**
 * @brief  Set PWM duty cycle for a specific channel
 * @param  channel  1-4
 * @param  pulse    Compare value (0 to period)
 */
void TIM_PWM_SetChannel(uint8_t channel, uint16_t pulse);

/**
 * @brief  Initialize encoder mode (TIM2/TIM3)
 * @param  tim  2 or 3
 * @param  period  Counter max (0xFFFF for maximum range)
 */
void TIM_Encoder_Init(uint8_t tim, uint16_t period);

/**
 * @brief  Read encoder counter
 * @param  tim  2 or 3
 * @return Current count
 */
int16_t TIM_Encoder_Read(uint8_t tim);

/**
 * @brief  Reset encoder counter to zero
 */
void TIM_Encoder_Reset(uint8_t tim);

#endif /* __TIMER_H */
