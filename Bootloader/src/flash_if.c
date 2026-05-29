/**
 * @file    flash_if.c
 * @brief   Flash erase/write/read implementation for STM32F1xx
 */
#include "flash_if.h"
#include "stm32f1xx_hal.h"

/* ================================================================== */
/*  Public Functions                                                   */
/* ================================================================== */

int Flash_EraseApp(void)
{
    HAL_StatusTypeDef status;
    FLASH_EraseInitTypeDef erase = {
        .TypeErase = FLASH_TYPEERASE_PAGES,
        .PageAddress = ADDR_APP,
        .NbPages = SIZE_APP / FLASH_PAGE_SIZE
    };
    uint32_t pageError;

    HAL_FLASH_Unlock();
    status = HAL_FLASHEx_Erase(&erase, &pageError);
    HAL_FLASH_Lock();

    return (status == HAL_OK) ? 0 : -1;
}

int Flash_Write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    HAL_FLASH_Unlock();
    for (uint32_t i = 0; i < len; i += 4) {
        uint32_t word = *(const uint32_t *)(data + i);
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, addr + i, word) != HAL_OK) {
            HAL_FLASH_Lock();
            return -1;
        }
    }
    HAL_FLASH_Lock();
    return 0;
}

void Flash_Read(uint32_t addr, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
        data[i] = *(volatile uint8_t *)(addr + i);
}

/* ------------------------------------------------------------------ */
/*  Upgrade flag management                                            */
/* ------------------------------------------------------------------ */
int Flash_CheckUpgradeFlag(void)
{
    volatile uint32_t flag = *(volatile uint32_t *)UPGRADE_FLAG_ADDR;
    return (flag == UPGRADE_FLAG_MAGIC) ? 1 : 0;
}

void Flash_SetUpgradeFlag(void)
{
    uint32_t magic = UPGRADE_FLAG_MAGIC;
    Flash_Write(UPGRADE_FLAG_ADDR, (uint8_t *)&magic, 4);
}

void Flash_ClearUpgradeFlag(void)
{
    uint32_t zero = 0;
    Flash_Write(UPGRADE_FLAG_ADDR, (uint8_t *)&zero, 4);
}
