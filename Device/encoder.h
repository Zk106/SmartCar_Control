#ifndef __ENCODER_H
#define __ENCODER_H

#include <stdint.h>

/**
 * @brief  Initialize quadrature encoders (TIM2 = left, TIM3 = right)
 */
void Encoder_Init(void);

/**
 * @brief  Read accumulated encoder pulse count
 * @param  idx  0 = left, 1 = right
 * @return Signed pulse count since last reset
 */
int16_t Encoder_Read(uint8_t idx);

/**
 * @brief  Reset encoder counter
 */
void Encoder_Reset(uint8_t idx);

/**
 * @brief  Calculate RPM from encoder count
 * @param  pulses  Encoder count per sampling period
 * @param  ppr     Pulses per revolution (encoder CPR × 4)
 * @param  dt_ms   Sampling period in ms
 * @return RPM value
 */
float Encoder_CalcRPM(int16_t pulses, uint16_t ppr, uint16_t dt_ms);

#endif /* __ENCODER_H */
