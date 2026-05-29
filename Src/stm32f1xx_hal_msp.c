/**
 * @file    stm32f1xx_hal_msp.c
 * @brief   HAL MSP — minimal handles (TIM only, UART is register-level in uart.c)
 */
#include "stm32f1xx_hal.h"

/* TIM handles (used by timer.c for encoder mode via HAL) */
TIM_HandleTypeDef  htim1;
TIM_HandleTypeDef  htim2;
TIM_HandleTypeDef  htim3;

/* ADC handle */
ADC_HandleTypeDef  hadc1;

void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1) {
        RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

        /* AFIO: TIM1 full remap (CH1=PE9, CH2=PE11) */
        RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;
        AFIO->MAPR = (AFIO->MAPR & ~AFIO_MAPR_TIM1_REMAP) |
                      AFIO_MAPR_TIM1_REMAP_FULL;

        /* PE9, PE11: AF push-pull, 50MHz */
        RCC->APB2ENR |= RCC_APB2ENR_IOPEEN;
        GPIOE->CRH &= ~(GPIO_CRH_CNF9  | GPIO_CRH_MODE9  |
                        GPIO_CRH_CNF11 | GPIO_CRH_MODE11);
        GPIOE->CRH |= (GPIO_CRH_CNF9_1  | GPIO_CRH_MODE9_1) |
                      (GPIO_CRH_CNF11_1 | GPIO_CRH_MODE11_1);
    }
}

void HAL_TIM_Encoder_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2) {
        RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
        /* PA0=CH1, PA1=CH2 — configured as AF input by HAL encoder init */
    }
    else if (htim->Instance == TIM3) {
        RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
        /* PA6=CH1, PA7=CH2 */
    }
}
