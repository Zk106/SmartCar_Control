#ifndef __STM32F1xx_HAL_UART_H
#define __STM32F1xx_HAL_UART_H

#include "stm32f1xx_hal_def.h"

typedef struct __UART_HandleTypeDef {
    USART_TypeDef          *Instance;
    uint32_t               BaudRate;
    uint32_t               WordLength;
    uint32_t               StopBits;
    uint32_t               Parity;
    uint32_t               Mode;
    uint32_t               dummy;
} UART_HandleTypeDef;

#define UART_WORDLENGTH_8B          0x00000000U
#define UART_STOPBITS_1             0x00000000U
#define UART_PARITY_NONE            0x00000000U
#define UART_MODE_TX_RX             0x00000003U

HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *huart);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart,
                                    const uint8_t *pData, uint16_t Size,
                                    uint32_t Timeout);
HAL_StatusTypeDef HAL_UART_Receive(UART_HandleTypeDef *huart,
                                   uint8_t *pData, uint16_t Size,
                                   uint32_t Timeout);

#endif /* __STM32F1xx_HAL_UART_H */
