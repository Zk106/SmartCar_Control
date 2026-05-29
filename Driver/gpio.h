#ifndef __GPIO_H
#define __GPIO_H

#include <stdint.h>

/**
 * @brief  Initialize all GPIO pins used in the project
 */
void GPIO_Init(void);

/**
 * @brief  Set a GPIO output pin high/low
 */
void GPIO_Set(uint16_t pin, uint8_t level);

/**
 * @brief  Read a GPIO input pin
 * @return 0 or 1
 */
uint8_t GPIO_Read(uint16_t pin);

/**
 * @brief  Toggle a GPIO output pin
 */
void GPIO_Toggle(uint16_t pin);

#endif /* __GPIO_H */
