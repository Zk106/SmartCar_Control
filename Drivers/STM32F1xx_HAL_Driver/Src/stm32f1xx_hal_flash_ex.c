#include "stm32f1xx_hal.h"

HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *pEraseInit,
                                    uint32_t *PageError)
{
    uint32_t address = pEraseInit->PageAddress;
    uint32_t page_count = pEraseInit->NbPages;
    uint32_t page_size = FLASH_PAGE_SIZE;

    for (uint32_t i = 0; i < page_count; i++) {
        /* Wait for BSY */
        while (FLASH->SR & FLASH_SR_BSY) { }

        /* Set page erase */
        FLASH->CR |= FLASH_CR_PER;
        FLASH->AR  = address;

        /* Start erase */
        FLASH->CR |= FLASH_CR_STRT;

        /* Wait for completion */
        while (!(FLASH->SR & FLASH_SR_EOP)) {
            if (FLASH->SR & (FLASH_SR_PGERR | FLASH_SR_WRPRTERR)) {
                *PageError = address;
                FLASH->SR |= FLASH_SR_EOP | FLASH_SR_PGERR | FLASH_SR_WRPRTERR;
                FLASH->CR &= ~FLASH_CR_PER;
                return HAL_ERROR;
            }
        }

        /* Clear EOP and PER */
        FLASH->SR  |= FLASH_SR_EOP;
        FLASH->CR  &= ~FLASH_CR_PER;

        address += page_size;
    }

    *PageError = 0;
    return HAL_OK;
}
