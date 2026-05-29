#ifndef __STM32F1xx_HAL_RCC_H
#define __STM32F1xx_HAL_RCC_H

#include "stm32f1xx_hal_def.h"

/* ========== Clock Enable / Disable Macros ========== */
#define __HAL_RCC_AFIO_CLK_ENABLE()         do { RCC->APB2ENR |= RCC_APB2ENR_AFIOEN; } while(0)

/* Compatibility alias: HAL uses HSE_PREDIV, pack defines HSE (same value 0x00010000 for XL) */
#ifndef RCC_CFGR_PLLSRC_HSE_PREDIV
#define RCC_CFGR_PLLSRC_HSE_PREDIV         RCC_CFGR_PLLSRC_HSE
#endif
#define __HAL_RCC_DMA1_CLK_ENABLE()         do { RCC->AHBENR  |= RCC_AHBENR_DMA1EN; } while(0)

#define __HAL_RCC_TIM1_CLK_ENABLE()         do { RCC->APB2ENR |= RCC_APB2ENR_TIM1EN; } while(0)
#define __HAL_RCC_TIM2_CLK_ENABLE()         do { RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; } while(0)
#define __HAL_RCC_TIM3_CLK_ENABLE()         do { RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; } while(0)

#define __HAL_RCC_USART1_CLK_ENABLE()       do { RCC->APB2ENR |= RCC_APB2ENR_USART1EN; } while(0)
#define __HAL_RCC_USART2_CLK_ENABLE()       do { RCC->APB1ENR |= RCC_APB1ENR_USART2EN; } while(0)
#define __HAL_RCC_USART3_CLK_ENABLE()       do { RCC->APB1ENR |= RCC_APB1ENR_USART3EN; } while(0)

#define __HAL_RCC_GPIOA_CLK_ENABLE()        do { RCC->APB2ENR |= RCC_APB2ENR_IOPAEN; } while(0)
#define __HAL_RCC_GPIOB_CLK_ENABLE()        do { RCC->APB2ENR |= RCC_APB2ENR_IOPBEN; } while(0)
#define __HAL_RCC_GPIOC_CLK_ENABLE()        do { RCC->APB2ENR |= RCC_APB2ENR_IOPCEN; } while(0)
#define __HAL_RCC_GPIOE_CLK_ENABLE()        do { RCC->APB2ENR |= RCC_APB2ENR_IOPEEN; } while(0)

#define __HAL_RCC_ADC1_CLK_ENABLE()         do { RCC->APB2ENR |= RCC_APB2ENR_ADC1EN; } while(0)

/* Reset */
#define __HAL_RCC_TIM1_FORCE_RESET()        do { RCC->APB2RSTR |= RCC_APB2RSTR_TIM1RST; } while(0)
#define __HAL_RCC_TIM1_RELEASE_RESET()      do { RCC->APB2RSTR &= ~RCC_APB2RSTR_TIM1RST; } while(0)
#define __HAL_RCC_USART1_FORCE_RESET()      do { RCC->APB2RSTR |= RCC_APB2RSTR_USART1RST; } while(0)
#define __HAL_RCC_USART1_RELEASE_RESET()    do { RCC->APB2RSTR &= ~RCC_APB2RSTR_USART1RST; } while(0)

/* RCC handle (minimal) */
typedef struct __RCC_HandleTypeDef {
    uint32_t dummy;
} RCC_HandleTypeDef;

HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_HandleTypeDef *pRCC, uint32_t FLatency, uint32_t Timeout);
HAL_StatusTypeDef HAL_RCC_DeInit(void);
uint32_t          HAL_RCC_GetSysClockFreq(void);
uint32_t          HAL_RCC_GetHCLKFreq(void);
uint32_t          HAL_RCC_GetPCLK1Freq(void);
uint32_t          HAL_RCC_GetPCLK2Freq(void);

#endif /* __STM32F1xx_HAL_RCC_H */
