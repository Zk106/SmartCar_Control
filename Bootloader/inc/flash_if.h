/**
 * @file    flash_if.h
 * @brief   Flash partition management for IAP Bootloader
 *
 * Layout (STM32F103ZE, 512KB Flash, 2KB pages):
 *   Boot   : 0x08000000 - 0x08007FFF  (32KB,   16 pages)
 *   App    : 0x08008000 - 0x0807EFFF  (476KB, 238 pages)
 *   Config : 0x0807F000 - 0x0807FFFF  ( 4KB,    2 pages, upgrade flag)
 */
#ifndef __FLASH_IF_H
#define __FLASH_IF_H

#include <stdint.h>

/* Flash partition addresses */
#define ADDR_BOOTLOADER     0x08000000UL
#define ADDR_APP            0x08008000UL

/* Flash partition sizes */
#define SIZE_BOOTLOADER     (32UL * 1024)
#define SIZE_APP            (476UL * 1024)      /* 238 pages × 2KB */

/* Application entry point (stack pointer at start of App sector) */
#define APP_ENTRY           ((uint32_t)ADDR_APP + 4)

/* Bootloader version */
#define BL_VERSION          0x0100

/* Upgrade flag: last 4 bytes of a dedicated page (0x0807FFFC) */
#define UPGRADE_FLAG_ADDR   0x0807FFFCUL
#define UPGRADE_FLAG_MAGIC  0xA5A55A5AUL

/**
 * @brief  Erase the application flash sector
 * @return 0 on success, -1 on error
 */
int Flash_EraseApp(void);

/**
 * @brief  Write data to flash
 * @param  addr  Target flash address (must be aligned to page)
 * @param  data  Source data buffer
 * @param  len   Data length in bytes
 * @return 0 on success, -1 on error
 */
int Flash_Write(uint32_t addr, const uint8_t *data, uint32_t len);

/**
 * @brief  Read data from flash
 * @param  addr  Source flash address
 * @param  data  Destination buffer
 * @param  len   Data length in bytes
 */
void Flash_Read(uint32_t addr, uint8_t *data, uint32_t len);

/**
 * @brief  Check if upgrade flag is set
 * @return 1 if upgrade requested, 0 otherwise
 */
int Flash_CheckUpgradeFlag(void);

/**
 * @brief  Set the upgrade request flag
 */
void Flash_SetUpgradeFlag(void);

/**
 * @brief  Clear the upgrade request flag
 */
void Flash_ClearUpgradeFlag(void);

#endif /* __FLASH_IF_H */
