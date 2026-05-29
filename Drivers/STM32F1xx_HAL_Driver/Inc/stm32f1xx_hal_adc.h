#ifndef __STM32F1xx_HAL_ADC_H
#define __STM32F1xx_HAL_ADC_H

#include "stm32f1xx_hal_def.h"

#define ADC_RESOLUTION_12B           0x00000000U
#define ADC_SAMPLETIME_55CYCLES_5    0x00000000U
#define ADC_CLOCK_SYNC_PCLK_DIV4     0x00000000U
#define ADC_REGULAR_RANK_1           0x00000001U

/* ADC channel numbers (match analog pin index) */
#define ADC_CHANNEL_0                0x00000000U
#define ADC_CHANNEL_1                0x00000001U
#define ADC_CHANNEL_2                0x00000002U
#define ADC_CHANNEL_3                0x00000003U
#define ADC_CHANNEL_4                0x00000004U
#define ADC_CHANNEL_5                0x00000005U
#define ADC_CHANNEL_6                0x00000006U
#define ADC_CHANNEL_7                0x00000007U

typedef struct __ADC_HandleTypeDef {
    ADC_TypeDef            *Instance;
    uint32_t               dummy;
    uint32_t               dummy2;
} ADC_HandleTypeDef;

typedef struct {
    uint32_t Channel;
    uint32_t Rank;
    uint32_t SamplingTime;
} ADC_ChannelConfTypeDef;

HAL_StatusTypeDef HAL_ADC_Init(ADC_HandleTypeDef *hadc);
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef *hadc,
                                        ADC_ChannelConfTypeDef *sConfig);
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *hadc);
HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *hadc,
                                            uint32_t Timeout);
uint32_t          HAL_ADC_GetValue(ADC_HandleTypeDef *hadc);
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *hadc);

#endif /* __STM32F1xx_HAL_ADC_H */
