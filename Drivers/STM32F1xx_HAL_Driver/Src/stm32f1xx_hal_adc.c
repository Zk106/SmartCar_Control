#include "stm32f1xx_hal.h"

HAL_StatusTypeDef HAL_ADC_Init(ADC_HandleTypeDef *hadc)
{
    /* Minimal: enable ADC1 clock, power-on, calibrate */
    if (hadc->Instance == ADC1) {
        RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
        hadc->Instance->CR2 = ADC_CR2_ADON;      /* power on */
        /* Calibration */
        hadc->Instance->CR2 |= ADC_CR2_CAL;
        while (hadc->Instance->CR2 & ADC_CR2_CAL) { }
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef *hadc,
                                        ADC_ChannelConfTypeDef *sConfig)
{
    /* Set channel + sampling time (single conversion mode) */
    hadc->Instance->SQR3 = sConfig->Channel;
    if (sConfig->Channel < 10) {
        hadc->Instance->SMPR2 &= ~(0x7U << (sConfig->Channel * 3));
        hadc->Instance->SMPR2 |= (sConfig->SamplingTime) << (sConfig->Channel * 3);
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *hadc)
{
    hadc->Instance->CR2 |= ADC_CR2_ADON;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *hadc,
                                            uint32_t Timeout)
{
    uint32_t tickstart = HAL_GetTick();
    while (!(hadc->Instance->SR & ADC_SR_EOC)) {
        if ((HAL_GetTick() - tickstart) > Timeout)
            return HAL_TIMEOUT;
    }
    return HAL_OK;
}

uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *hadc)
{
    return hadc->Instance->DR;
}

HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *hadc)
{
    hadc->Instance->CR2 &= ~ADC_CR2_ADON;
    return HAL_OK;
}
