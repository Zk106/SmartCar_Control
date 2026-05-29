#ifndef __ADC_H
#define __ADC_H

#include <stdint.h>

/**
 * @brief  Initialize ADC (e.g., battery voltage monitoring)
 */
void ADC_Init(void);

/**
 * @brief  Read ADC value on a specific channel
 * @param  ch  Channel number (1-16)
 * @return 12-bit raw value (0-4095)
 */
uint16_t ADC_Read(uint8_t ch);

/**
 * @brief  Read and convert to millivolts
 * @param  ch  Channel number
 * @return Voltage in mV
 */
uint32_t ADC_Read_mV(uint8_t ch);

#endif /* __ADC_H */
