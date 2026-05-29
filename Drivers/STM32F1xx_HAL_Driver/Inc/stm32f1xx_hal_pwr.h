#ifndef __STM32F1xx_HAL_PWR_H
#define __STM32F1xx_HAL_PWR_H

#include "stm32f1xx_hal_def.h"

typedef struct {
    uint32_t dummy;
} PWR_HandleTypeDef;

#define __HAL_PWR_VOLTAGESCALING_CONFIG(...) do {} while(0)

HAL_StatusTypeDef HAL_PWR_ConfigPVD(PWR_HandleTypeDef *hpwr, uint32_t Param);

#endif /* __STM32F1xx_HAL_PWR_H */
