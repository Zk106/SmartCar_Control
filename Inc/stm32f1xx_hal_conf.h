/**
 * @file    stm32f1xx_hal_conf.h
 * @brief   HAL configuration for STM32F103xE
 */
#ifndef __STM32F1xx_HAL_CONF_H
#define __STM32F1xx_HAL_CONF_H

#ifdef __cplusplus
extern "C" {
#endif

#define HSE_VALUE            8000000U
#define HSI_VALUE            8000000U

#define USE_HAL_ADC_REGISTER_CALLBACKS     0
#define USE_HAL_DMA_REGISTER_CALLBACKS     0
#define USE_HAL_GPIO_REGISTER_CALLBACKS    0
#define USE_HAL_PWR_REGISTER_CALLBACKS     0
#define USE_HAL_RCC_REGISTER_CALLBACKS     0
#define USE_HAL_TIM_REGISTER_CALLBACKS     0
#define USE_HAL_UART_REGISTER_CALLBACKS    0
#define USE_HAL_FLASH_REGISTER_CALLBACKS   0

/* HAL modules to enable */
#define HAL_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_TIM_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED

/* HAL includes */
#include "stm32f1xx.h"
#include "stm32f1xx_hal_rcc.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_dma.h"
#include "stm32f1xx_hal_cortex.h"
#include "stm32f1xx_hal_adc.h"
#include "stm32f1xx_hal_flash.h"
#include "stm32f1xx_hal_pwr.h"
#include "stm32f1xx_hal_tim.h"
#include "stm32f1xx_hal_uart.h"

#ifdef __cplusplus
}
#endif

#endif /* __STM32F1xx_HAL_CONF_H */
