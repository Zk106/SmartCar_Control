#include "stm32f1xx_hal.h"
#include <string.h>

/** @brief  Configure GPIO pin(s) with given mode/pull/speed.
 *          Supports: input, output PP/OD, AF PP/OD, analog, EXTI.
 */
HAL_StatusTypeDef HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    uint32_t position;
    uint32_t ioposition;
    uint32_t iocurrent;

    for (position = 0; position < 16; position++) {
        ioposition = 0x01U << position;
        iocurrent  = (uint32_t)(GPIO_Init->Pin) & ioposition;

        if (iocurrent == ioposition) {
            uint32_t cr;
            uint32_t reg_offset = (position < 8) ? 0 : 1;  /* CRL or CRH */
            uint32_t shift      = (position % 8) * 4;

            /* Get current CR value */
            if (reg_offset == 0)
                cr = GPIOx->CRL;
            else
                cr = GPIOx->CRH;

            cr &= ~(0xFU << shift);

            /* Determine mode */
            uint32_t mode = GPIO_Init->Mode & 0x0FU;
            uint32_t cnf  = 0;
            uint32_t ospeed = GPIO_Init->Speed;

            switch (mode) {
                case 0x00: /* INPUT */
                    cnf = (GPIO_Init->Pull == GPIO_PULLUP) ? 0x08U : 0x04U;
                    if (GPIO_Init->Pull == GPIO_PULLDOWN) {
                        cnf = 0x08U;
                        GPIOx->ODR &= ~ioposition;  /* pulldown */
                    }
                    if (GPIO_Init->Pull == GPIO_PULLUP)
                        GPIOx->ODR |= ioposition;   /* pullup */
                    break;
                case 0x01: /* OUTPUT_PP */
                case 0x11: /* OUTPUT_OD */
                    cnf  = (mode == 0x11) ? 0x04U : 0x00U;
                    /* Speed: 0=10MHz, 1=2MHz, 2=50MHz */
                    mode = (ospeed == GPIO_SPEED_FREQ_HIGH)  ? 0x03U :
                           (ospeed == GPIO_SPEED_FREQ_MEDIUM) ? 0x02U : 0x01U;
                    break;
                case 0x02: /* AF_PP */
                    cnf  = 0x08U;
                    mode = 0x03U; /* 50MHz for AF */
                    break;
                case 0x12: /* AF_OD */
                    cnf  = 0x0CU;
                    mode = 0x03U;
                    break;
                case 0x03: /* AF_INPUT */
                    cnf  = 0x04U;
                    mode = 0x00U;
                    break;
                case 0x08: /* ANALOG */
                    cnf  = 0x00U;
                    mode = 0x00U;
                    break;
                default:
                    cnf  = 0x04U;
                    mode = 0x00U;
                    break;
            }

            cr |= ((cnf | mode) << shift);

            if (reg_offset == 0)
                GPIOx->CRL = cr;
            else
                GPIOx->CRH = cr;

            /* EXTI setup if needed */
            if ((GPIO_Init->Mode & 0x10000U) != 0) {
                /* IT Rising/Falling — minimal: just enable AFIO+EXTI */
                RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;
                uint32_t exti_line = position;
                AFIO->EXTICR[exti_line >> 2] &=
                    ~(0xFU << ((exti_line & 0x03U) * 8));
                /* GPIO port mapping would go here — done externally via gpio.c */
            }
        }
    }
    return HAL_OK;
}

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
    return (GPIO_PinState)((GPIOx->IDR & GPIO_Pin) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void HAL_GPIO_WritePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState)
{
    if (PinState != GPIO_PIN_RESET)
        GPIOx->BSRR = GPIO_Pin;
    else
        GPIOx->BSRR = (uint32_t)GPIO_Pin << 16U;
}

void HAL_GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
    GPIOx->ODR ^= GPIO_Pin;
}
