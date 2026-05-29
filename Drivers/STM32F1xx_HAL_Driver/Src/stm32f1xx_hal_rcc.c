#include "stm32f1xx_hal.h"

/* For STM32F103xE, HAL_RCC_ClockConfig sets Flash latency and updates SystemCoreClock */
HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_HandleTypeDef *pRCC, uint32_t FLatency,
                                      uint32_t Timeout)
{
    (void)pRCC;
    (void)Timeout;

    /* Configure Flash prefetch and wait states */
    if (FLatency == FLASH_LATENCY_2)
        FLASH->ACR = (FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2);
    else if (FLatency == FLASH_LATENCY_1)
        FLASH->ACR = (FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_1);
    else
        FLASH->ACR = FLASH_ACR_LATENCY_0;

    /* SystemCoreClock is set externally by SystemClock_Config (register-level) */
    return HAL_OK;
}

HAL_StatusTypeDef HAL_RCC_DeInit(void)
{
    /* Reset RCC configuration to defaults */
    RCC->CFGR = 0x00000000U;
    RCC->CR   = 0x00000083U;   /* HSI ON */
    RCC->CIR  = 0x00000000U;
    RCC->CFGR2 = 0x00000000U;

    SystemCoreClock = HSI_VALUE;
    return HAL_OK;
}

/* Clock frequency retrieval based on SystemCoreClock */
uint32_t HAL_RCC_GetSysClockFreq(void)  { return SystemCoreClock; }
uint32_t HAL_RCC_GetHCLKFreq(void)      { return SystemCoreClock; }
uint32_t HAL_RCC_GetPCLK1Freq(void)     { return SystemCoreClock / 2; }
uint32_t HAL_RCC_GetPCLK2Freq(void)     { return SystemCoreClock; }
