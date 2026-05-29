#ifndef __STM32F1xx_HAL_DEF_H
#define __STM32F1xx_HAL_DEF_H

#include <stdint.h>
#include <stddef.h>

#define HAL_MAX_DELAY      0xFFFFFFFFU

typedef enum {
    HAL_OK      = 0x00U,
    HAL_ERROR   = 0x01U,
    HAL_BUSY    = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

typedef enum {
    HAL_UNLOCKED = 0x00U,
    HAL_LOCKED   = 0x01U
} HAL_LockTypeDef;

/* FlagStatus, ITStatus, FunctionalState, RESET, SET, DISABLE, ENABLE
 * are defined by the pack's stm32f10x.h — do not redefine here. */

typedef enum {
    GPIO_PIN_RESET = 0,
    GPIO_PIN_SET   = !GPIO_PIN_RESET
} GPIO_PinState;

#define UNUSED(x)                       ((void)(x))
#define __HAL_LOCK(__HANDLE__)          do { if((__HANDLE__)->Lock != HAL_UNLOCKED) return HAL_BUSY; (__HANDLE__)->Lock = HAL_LOCKED; } while(0)
#define __HAL_UNLOCK(__HANDLE__)        do { (__HANDLE__)->Lock = HAL_UNLOCKED; } while(0)

#endif /* __STM32F1xx_HAL_DEF_H */
