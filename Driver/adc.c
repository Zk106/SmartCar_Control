#include "adc.h"
#include "stm32f1xx_hal.h"

extern ADC_HandleTypeDef hadc1;

void ADC_Init(void)
{
    /* CubeMX generates ADC1 init */
}

uint16_t ADC_Read(uint8_t ch)
{
    static uint32_t channel_map[4] = {
        ADC_CHANNEL_0, ADC_CHANNEL_1, ADC_CHANNEL_2, ADC_CHANNEL_3
    };
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = channel_map[ch & 0x03];
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    uint16_t val = (uint16_t)HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    return val;
}

uint32_t ADC_Read_mV(uint8_t ch)
{
    uint16_t raw = ADC_Read(ch);
    /* STM32F1 VREF = 3.3V, 12-bit: mV = raw * 3300 / 4095 */
    return (uint32_t)raw * 3300UL / 4095UL;
}
