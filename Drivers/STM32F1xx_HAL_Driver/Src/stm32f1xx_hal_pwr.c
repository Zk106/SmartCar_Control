#include "stm32f1xx_hal.h"

/* PWR not used, stub for linker */
HAL_StatusTypeDef HAL_PWR_Init(PWR_HandleTypeDef *hpwr)
{
    (void)hpwr;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_PWR_DeInit(PWR_HandleTypeDef *hpwr)
{
    (void)hpwr;
    return HAL_OK;
}