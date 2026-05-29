#ifndef __STM32F1xx_HAL_FLASH_H
#define __STM32F1xx_HAL_FLASH_H

#include "stm32f1xx_hal_def.h"

#define FLASH_TYPEPROGRAM_WORD        0x02U
#define FLASH_TYPEPROGRAM_HALFWORD   0x01U
#define FLASH_TYPEPROGRAM_BYTE        0x00U

#define FLASH_VOLTAGE_RANGE_3         0x03U

#define FLAG_FLASH_ERROR_SIGN   0x04

/* Wait states */
#define FLASH_LATENCY_0              0x00000000U
#define FLASH_LATENCY_1              0x00000001U
#define FLASH_LATENCY_2              0x00000002U

/* Page size for STM32F103ZE (XL-density, 512KB Flash, 2KB pages) */
#define FLASH_PAGE_SIZE              0x800U

#define FLASH_TYPEERASE_PAGES        0x00U
#define FLASH_TYPEERASE_MASS         0x01U

/* Extended Flash handle for erase */
typedef struct {
    uint32_t TypeErase;
    uint32_t PageAddress;
    uint32_t NbPages;
    uint32_t dummy;
} FLASH_EraseInitTypeDef;

HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *pEraseInit,
                                    uint32_t *PageError);

HAL_StatusTypeDef HAL_FLASH_Program(uint32_t TypeProgram, uint32_t Address,
                                    uint64_t Data);
HAL_StatusTypeDef HAL_FLASH_Program_IT(uint32_t TypeProgram, uint32_t Address,
                                       uint64_t Data);
HAL_StatusTypeDef HAL_FLASH_Unlock(void);
HAL_StatusTypeDef HAL_FLASH_Lock(void);
void              HAL_FLASH_IRQHandler(void);

/* FLASH Process (for long operations) */
typedef struct {
    uint32_t ErrorCode;
    uint32_t dummy;
} FLASH_ProcessTypeDef;

extern FLASH_ProcessTypeDef pFlash;

/* Wait-for-operation macro */
#define __HAL_FLASH_GET_FLAG(__FLAG__) \
    (((FLASH->SR) & (__FLAG__)) != 0)

#define __HAL_FLASH_CLEAR_FLAG(__FLAG__) \
    (FLASH->SR = (__FLAG__))

#endif /* __STM32F1xx_HAL_FLASH_H */
