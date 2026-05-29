/**
 * @brief   Main HAL header — thin wrapper around hal_conf + def + peripheral headers
 */
#ifndef __STM32F1xx_HAL_H
#define __STM32F1xx_HAL_H

#include "stm32f1xx_hal_conf.h"
#include "stm32f1xx_hal_def.h"

/* Global HAL functions */
HAL_StatusTypeDef HAL_Init(void);
HAL_StatusTypeDef HAL_DeInit(void);
void              HAL_MspInit(void);
void              HAL_MspDeInit(void);
void              HAL_Delay(uint32_t Delay);
uint32_t          HAL_GetTick(void);
void              HAL_SuspendTick(void);
void              HAL_ResumeTick(void);
void              HAL_IncTick(void);

#endif /* __STM32F1xx_HAL_H */
