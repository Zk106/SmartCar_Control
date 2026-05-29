#ifndef __STM32F1xx_HAL_TIM_H
#define __STM32F1xx_HAL_TIM_H

#include "stm32f1xx_hal_def.h"

/* ========== Channel constants ========== */
#define TIM_CHANNEL_1               0x0000U
#define TIM_CHANNEL_2               0x0004U
#define TIM_CHANNEL_3               0x0008U
#define TIM_CHANNEL_4               0x000CU
#define TIM_CHANNEL_ALL             0xFFFFU

#define TIM_ENCODERMODE_TI1         0x0001U
#define TIM_ENCODERMODE_TI2         0x0002U
#define TIM_ENCODERMODE_TI12        0x0003U

#define TIM_OCPOLARITY_HIGH         0x00000000U
#define TIM_OCPOLARITY_LOW          0x00000002U

/* ========== Handle types ========== */
typedef struct __TIM_HandleTypeDef {
    TIM_TypeDef            *Instance;
    uint32_t               Channel;       /* active channel (OR'd) */
    uint32_t               dummy;
} TIM_HandleTypeDef;

typedef struct {
    uint32_t OCMode;
    uint32_t Pulse;
    uint32_t OCPolarity;
    uint32_t OCFastMode;
} TIM_OC_InitTypeDef;

typedef struct {
    uint32_t EncoderMode;
    uint32_t IC1Polarity;
    uint32_t IC2Polarity;
    uint32_t IC1Selection;
    uint32_t IC2Selection;
    uint32_t IC1Prescaler;
    uint32_t IC2Prescaler;
    uint32_t IC1Filter;
    uint32_t IC2Filter;
} TIM_Encoder_InitTypeDef;

/* ========== Base unit init ========== */
HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *htim);

/* ========== PWM functions ========== */
HAL_StatusTypeDef HAL_TIM_PWM_Init(TIM_HandleTypeDef *htim);
HAL_StatusTypeDef HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *htim,
                                            TIM_OC_InitTypeDef *sConfig,
                                            uint32_t Channel);
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t Channel);

/* ========== Encoder functions ========== */
HAL_StatusTypeDef HAL_TIM_Encoder_Init(TIM_HandleTypeDef *htim,
                                       TIM_Encoder_InitTypeDef *sConfig);
HAL_StatusTypeDef HAL_TIM_Encoder_Start(TIM_HandleTypeDef *htim,
                                        uint32_t Channel);

/* ========== MSP callbacks (weak) ========== */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim);
void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim);
void HAL_TIM_Encoder_MspInit(TIM_HandleTypeDef *htim);

/* ========== Macros ========== */
#define __HAL_TIM_SET_COUNTER(__HANDLE__, __COUNTER__) \
    ((__HANDLE__)->Instance->CNT = (__COUNTER__))

#define __HAL_TIM_GET_COUNTER(__HANDLE__) \
    ((__HANDLE__)->Instance->CNT)

#define __HAL_TIM_SET_COMPARE(__HANDLE__, __CHANNEL__, __COMPARE__) \
    do { uint32_t __chan = (__CHANNEL__); \
         if(__chan == TIM_CHANNEL_1) (__HANDLE__)->Instance->CCR1 = (__COMPARE__); \
         else if(__chan == TIM_CHANNEL_2) (__HANDLE__)->Instance->CCR2 = (__COMPARE__); \
         else if(__chan == TIM_CHANNEL_3) (__HANDLE__)->Instance->CCR3 = (__COMPARE__); \
         else if(__chan == TIM_CHANNEL_4) (__HANDLE__)->Instance->CCR4 = (__COMPARE__); \
    } while(0)

#define __HAL_TIM_ENABLE(__HANDLE__) \
    ((__HANDLE__)->Instance->CR1 |= TIM_CR1_CEN)

#define __HAL_TIM_DISABLE(__HANDLE__) \
    ((__HANDLE__)->Instance->CR1 &= ~TIM_CR1_CEN)

#endif /* __STM32F1xx_HAL_TIM_H */
