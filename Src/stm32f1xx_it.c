/**
 * @file    stm32f1xx_it.c
 * @brief   Interrupt handlers
 *
 * Note: SmartCar uses blocking HAL UART calls (no RX interrupt).
 * UART IRQ handlers use weak defaults from startup file.
 */
#include "stm32f1xx_hal.h"

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

void HardFault_Handler(void)
{
    while (1) { __BKPT(0); }
}
