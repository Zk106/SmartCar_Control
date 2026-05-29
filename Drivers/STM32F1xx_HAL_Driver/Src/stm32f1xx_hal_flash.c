#include "stm32f1xx_hal.h"

FLASH_ProcessTypeDef pFlash;

HAL_StatusTypeDef HAL_FLASH_Unlock(void)
{
    if ((FLASH->CR & FLASH_CR_LOCK) != 0) {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }
    return HAL_OK;
}

HAL_StatusTypeDef HAL_FLASH_Lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
    return HAL_OK;
}

HAL_StatusTypeDef HAL_FLASH_Program(uint32_t TypeProgram, uint32_t Address,
                                    uint64_t Data)
{
    HAL_StatusTypeDef status = HAL_OK;

    HAL_FLASH_Unlock();

    /* Wait for previous operation */
    while (FLASH->SR & FLASH_SR_BSY) { }

    /* Clear error flags */
    FLASH->SR = FLASH_SR_EOP | FLASH_SR_PGERR | FLASH_SR_WRPRTERR;

    if (TypeProgram == FLASH_TYPEPROGRAM_WORD) {
        FLASH->CR |= FLASH_CR_PG;
        *(uint32_t *)Address = (uint32_t)Data;
    } else if (TypeProgram == FLASH_TYPEPROGRAM_HALFWORD) {
        FLASH->CR |= FLASH_CR_PG;
        *(uint16_t *)Address = (uint16_t)Data;
    }

    /* Wait for completion */
    while (!(FLASH->SR & FLASH_SR_EOP)) { }
    FLASH->SR |= FLASH_SR_EOP;
    FLASH->CR &= ~FLASH_CR_PG;

    HAL_FLASH_Lock();
    return status;
}

void HAL_FLASH_IRQHandler(void)
{
    /* Not implemented (polling mode used) */
}
