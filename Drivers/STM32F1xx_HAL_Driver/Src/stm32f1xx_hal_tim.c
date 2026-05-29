#include "stm32f1xx_hal.h"

/* ------------------------------------------------------------------ */
/*  Weak MSP defaults — overridden by stm32f1xx_hal_msp.c              */
/* ------------------------------------------------------------------ */
__weak void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim) { (void)htim; }
__weak void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)  { (void)htim; }
__weak void HAL_TIM_Encoder_MspInit(TIM_HandleTypeDef *htim) { (void)htim; }

/* ------------------------------------------------------------------ */
/*  Base Init                                                         */
/* ------------------------------------------------------------------ */
static HAL_StatusTypeDef TIM_Base_SetConfig(TIM_HandleTypeDef *htim)
{
    TIM_TypeDef *TIMx = htim->Instance;
    TIMx->CR1   = TIM_CR1_CEN;         /* enable + auto-reload */
    TIMx->CR1  |= TIM_CR1_ARPE;
    /* PSC and ARR are set externally via timer.c (register-level) */
    TIMx->EGR  |= TIM_EGR_UG;          /* update generation */
    return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *htim)
{
    TIM_Base_SetConfig(htim);
    HAL_TIM_Base_MspInit(htim);
    return HAL_OK;
}

/* ------------------------------------------------------------------ */
/*  PWM Init & Start                                                  */
/* ------------------------------------------------------------------ */
HAL_StatusTypeDef HAL_TIM_PWM_Init(TIM_HandleTypeDef *htim)
{
    TIM_Base_SetConfig(htim);
    HAL_TIM_PWM_MspInit(htim);
    return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *htim,
                                            TIM_OC_InitTypeDef *sConfig,
                                            uint32_t Channel)
{
    TIM_TypeDef *TIMx = htim->Instance;
    uint32_t chan_shift = 0;

    if (Channel == TIM_CHANNEL_2)      chan_shift = 4;
    else if (Channel == TIM_CHANNEL_3) chan_shift = 8;
    else if (Channel == TIM_CHANNEL_4) chan_shift = 12;

    /* Configure CCMR1/2 */
    if (Channel <= TIM_CHANNEL_2) {
        TIMx->CCMR1 &= ~(0xFFU << chan_shift);
        TIMx->CCMR1 |= (0x60U << chan_shift);  /* PWM mode 1, preload enable */
    } else {
        TIMx->CCMR2 &= ~(0xFFU << (chan_shift - 8));
        TIMx->CCMR2 |= (0x60U << (chan_shift - 8));
    }

    /* Set CCR */
    if (Channel == TIM_CHANNEL_1)      TIMx->CCR1 = sConfig->Pulse;
    else if (Channel == TIM_CHANNEL_2) TIMx->CCR2 = sConfig->Pulse;
    else if (Channel == TIM_CHANNEL_3) TIMx->CCR3 = sConfig->Pulse;
    else if (Channel == TIM_CHANNEL_4) TIMx->CCR4 = sConfig->Pulse;

    /* Output compare polarity */
    if (sConfig->OCPolarity == TIM_OCPOLARITY_LOW)
        TIMx->CCER |= (TIM_CCER_CC1P << (Channel >> 2));

    return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t Channel)
{
    TIM_TypeDef *TIMx = htim->Instance;
    TIMx->CCER |= (TIM_CCER_CC1E << (Channel >> 2));
    TIMx->CR1  |= TIM_CR1_CEN;
    return HAL_OK;
}

/* ------------------------------------------------------------------ */
/*  Encoder Init & Start                                              */
/* ------------------------------------------------------------------ */
HAL_StatusTypeDef HAL_TIM_Encoder_Init(TIM_HandleTypeDef *htim,
                                       TIM_Encoder_InitTypeDef *sConfig)
{
    TIM_TypeDef *TIMx = htim->Instance;
    /* Configure SMCR for encoder mode TI1+TI2 */
    TIMx->SMCR = (sConfig->EncoderMode & 0x03U) | TIM_SMCR_MSM;
    /* Input filter and polarity */
    uint32_t ic1f = (sConfig->IC1Filter << 4) & 0xF0U;
    uint32_t ic2f = (sConfig->IC2Filter) & 0xF0U;
    TIMx->CCMR1 = TIM_CCMR1_CC1S_0 | ic1f | TIM_CCMR1_CC2S_0 | ic2f;
    TIMx->CCER &= ~(TIM_CCER_CC1P | TIM_CCER_CC2P);   /* rising edge */
    /* Trigger update */
    TIMx->EGR |= TIM_EGR_UG;
    HAL_TIM_Encoder_MspInit(htim);
    return HAL_OK;
}

HAL_StatusTypeDef HAL_TIM_Encoder_Start(TIM_HandleTypeDef *htim,
                                        uint32_t Channel)
{
    (void)Channel;
    TIM_TypeDef *TIMx = htim->Instance;
    TIMx->CCER |= (TIM_CCER_CC1E | TIM_CCER_CC2E);
    TIMx->CR1  |= TIM_CR1_CEN;
    return HAL_OK;
}
