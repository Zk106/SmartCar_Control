/**
 * @file    system_stm32f1xx.c
 * @brief   CMSIS SystemInit + SystemClock_Config for STM32F103xE
 *
 * SystemClock_Config is shared by both App and Bootloader.
 * Place the SystemClock_Config() function body in the file that uses it
 * (main.c for App, boot_main.c for bootloader) to avoid duplicate symbols.
 */

#include "stm32f1xx.h"

/* ------------------------------------------------------------------ */
/*  SystemCoreClock variable (required by HAL)                         */
/* ------------------------------------------------------------------ */
uint32_t SystemCoreClock = 72000000;

/* ------------------------------------------------------------------ */
/*  SystemInit — minimal for Cortex-M3                                 */
/* ------------------------------------------------------------------ */
void SystemInit(void)
{
    /* Set CFGR to reset value (HSI as system clock) */
    RCC->CFGR = 0x00000000;

    /* Reset HSE, PLL, CSS, RTC */
    RCC->CR   |= RCC_CR_HSITRIM;
    RCC->CR   &= ~(RCC_CR_HSEON | RCC_CR_CSSON | RCC_CR_PLLON);

    /* Reset CFGR2 (PREDIV) */
    RCC->CFGR2 = 0x00000000;

    /* Disable all interrupts and clear pending bits */
    RCC->CIR = 0x00000000;

    /* Set vector table location */
#if defined(BUILD_BOOTLOADER)
    SCB->VTOR = FLASH_BASE;               /* 0x08000000 */
#else
    SCB->VTOR = FLASH_BASE | 0x8000;       /* 0x08008000 */
#endif
}
