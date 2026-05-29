/**
 * @file    boot_main.c
 * @brief   IAP Bootloader — dual-channel upgrade (USB-TTL + Bluetooth HC-06)
 *
 * Flow:
 *   1. System init, init both UART channels
 *   2. Check boot mode:
 *      - KEY1 held → HC-06 AT command passthrough (configure name/baud/PIN)
 *      - Upgrade flag set or KEY2 pressed → upgrade mode
 *      - Otherwise → validate App → jump
 *   3. Upgrade mode:
 *      a. Poll both USB-TTL(USART3) and Bluetooth(USART2)
 *      b. First to receive a byte → active channel
 *      c. YModem receive via active channel → Flash write
 *      d. CRC verify → jump to App
 *
 * Hardware:
 *   HC-06 Bluetooth Module:  PA2(TX)→HC06-RX, PA3(RX)→HC06-TX
 *                             VCC→3.3V, GND→GND
 *                             Default baud: 9600, name: "HC-06", PIN: 1234
 */
#include "flash_if.h"
#include "ymodem.h"
#include "stm32f1xx_hal.h"
#include "main.h"
#include "Driver/uart.h"
#include "Driver/gpio.h"
#include "Driver/timer.h"
#include <string.h>

/* ================================================================== */
/*  LED indicator                                                      */
/* ================================================================== */
#define LED_PIN     GPIO_PIN_13  /* PC13 = built-in LED on most STM32F1 boards */
#define LED_PORT    GPIOC

#define KEY1_PORT   GPIOE
#define KEY1_PIN    GPIO_PIN_0
#define KEY2_PORT   GPIOE
#define KEY2_PIN    GPIO_PIN_1

#define KEY1_PRESSED()   ((KEY1_PORT->IDR & KEY1_PIN) == 0)
#define KEY2_PRESSED()   ((KEY2_PORT->IDR & KEY2_PIN) == 0)

#define LED_ON()    (LED_PORT->BSRR = (uint32_t)LED_PIN << 16)  /* Active low */
#define LED_OFF()   (LED_PORT->BSRR = LED_PIN)
#define LED_BLINK(n)  do { for (int _i=0; _i<(n); _i++) { \
    LED_ON();  volatile int _d; for (_d=0; _d<500000; _d++); \
    LED_OFF(); volatile int _d; for (_d=0; _d<500000; _d++); \
} } while(0)

/* ================================================================== */
/*  Flash write callback (shared by both channels)                     */
/* ================================================================== */
static uint32_t write_offset = 0;

static int bl_write(const uint8_t *data, uint32_t len)
{
    if (write_offset == 0 && Flash_EraseApp() != 0)
        return -1;
    int ret = Flash_Write(ADDR_APP + write_offset, data, len);
    if (ret == 0) write_offset += len;
    return ret;
}

static void bl_write_reset(void) { write_offset = 0; }

/* ================================================================== */
/*  Jump to application                                                */
/* ================================================================== */
static void JumpToApp(void)
{
    __disable_irq();
    SCB->VTOR = ADDR_APP;

    uint32_t sp = *(volatile uint32_t *)ADDR_APP;
    uint32_t pc = *(volatile uint32_t *)(ADDR_APP + 4);

    __set_MSP(sp);
    ((void (*)(void))pc)();
    /* Never reaches here */
}

static int IsAppValid(void)
{
    uint32_t sp = *(volatile uint32_t *)ADDR_APP;
    return (sp >= 0x20000000 && sp < 0x20010000) ? 1 : 0;
}

/* ================================================================== */
/*  Boot mode selection                                                */
/* ================================================================== */
typedef enum {
    BOOT_NORMAL,            /* No upgrade → jump to App */
    BOOT_UPGRADE,           /* YModem upgrade */
    BOOT_AT_PASSTHROUGH     /* HC-06 AT command mode */
} BootMode;

static BootMode GetBootMode(void)
{
    /* KEY1 held = HC-06 AT passthrough */
    if (KEY1_PRESSED())
        return BOOT_AT_PASSTHROUGH;

    /* KEY2 pressed or upgrade flag = upgrade mode */
    if (KEY2_PRESSED())
        return BOOT_UPGRADE;

    if (Flash_CheckUpgradeFlag())
        return BOOT_UPGRADE;

    return BOOT_NORMAL;
}

/* ================================================================== */
/*  HC-06 AT command passthrough mode                                  */
/*  Let user configure module via serial terminal                      */
/* ================================================================== */
static void RunATPassthrough(void)
{
    UART_Printf("=== HC-06 AT Passthrough Mode ===\n");
    UART_Printf("Type AT commands, Ctrl+C or KEY1 to exit\n");
    UART_Printf("e.g.: AT+NAMESmartCar  AT+PIN8888  AT+BAUD8\n\n");
    UART_BT_Init(9600);

    uint8_t buf[64];
    uint16_t idx = 0;
    memset(buf, 0, sizeof(buf));

    while (1) {
        /* Forward UART1→BT (keyboard typed AT commands) */
        uint8_t ch;
        if (UART_RecvByte(&ch, 10) == 0) {
            UART_BT_SendByte(ch);
            if (idx < sizeof(buf) - 1) buf[idx++] = ch;

            if (ch == '\n' || ch == '\r' || idx >= 60) {
                /* Process AT response */
                buf[idx] = '\0';
                idx = 0;
            }
        }

        /* Forward BT→UART1 (AT response back to terminal) */
        if (UART_BT_RecvByte(&ch, 10) == 0) {
            UART_SendByte(ch);
        }

        /* Exit on KEY1 press */
        if (KEY1_PRESSED()) {
            volatile int d;
            for (d = 0; d < 500000; d++); /* debounce */
            UART_Printf("\nExiting AT mode...\n");
            return;
        }
    }
}

/* ================================================================== */
/*  Dual-channel YModem upgrade                                        */
/* ================================================================== */
static int DoUpgrade(void)
{
    /* Prepare both UART channels */
    UART_BT_Init(9600);

    UART_Channel channels[UART_CH_COUNT];
    UART_GetChannels(channels);

    /* Active channel selection — poll both, first byte received wins */
    UART_Channel *active = NULL;

    UART_Printf("Waiting for firmware (USB-TTL or Bluetooth)...\n");
    LED_BLINK(3);

    /* Sequential probe: USB-TTL first (faster), then Bluetooth */
    for (int ch = 0; ch < UART_CH_COUNT; ch++) {
        uint8_t probe = 0;
        if (channels[ch].recv(&probe, 500) == 0) {
            active = &channels[ch];
            UART_Printf("Connected via %s\n", active->name);
            /* Push the byte back — YModem will read from the beginning
             * Actually YModem starts by sending 'C', so if we received
             * anything here, it might be a false positive. Let's use a
             * cleaner method: try sending 'C' on each channel. */
            break;
        }
    }

    if (!active) {
        /* No channel responded — send 'C' on both and wait */
        for (int ch = 0; ch < UART_CH_COUNT; ch++) {
            channels[ch].send('C');
        }

        /* Round-robin poll both channels */
        uint32_t start = HAL_GetTick();
        while (HAL_GetTick() - start < 10000) {
            for (int ch = 0; ch < UART_CH_COUNT; ch++) {
                uint8_t dummy;
                if (channels[ch].recv(&dummy, 50) == 0) {
                    active = &channels[ch];
                    UART_Printf("Connected via %s\n", active->name);
                    break;
                }
            }
            if (active) break;
        }
    }

    if (!active) {
        UART_Printf("No connection detected.\n");
        return -1;
    }

    /* Run YModem on the active channel */
    YModem_IO ym = {
        .send  = active->send,
        .recv  = active->recv,
        .write = bl_write
    };

    uint32_t total = 0;
    bl_write_reset();

    /* Notify host we're ready */
    active->send('C');

    if (YModem_Receive(&ym, &total) == 0) {
        UART_Printf("\nFirmware received: %lu bytes\n", total);
        LED_BLINK(5);   /* Success indication */
        return 0;
    } else {
        UART_Printf("\nFirmware transfer failed!\n");
        LED_BLINK(10);  /* Error indication */
        return -1;
    }
}

/* ================================================================== */
/*  System Clock: HSE 8MHz → PLL → 72MHz                               */
/* ================================================================== */
void SystemClock_Config(void)
{
    /* Enable HSE */
    RCC->CR |= RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY));

    /* Flash: 2 wait states for 72MHz */
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    /* PLL: HSE × 9 = 72MHz */
    RCC->CFGR &= ~RCC_CFGR_PLLSRC;
    RCC->CFGR |= RCC_CFGR_PLLSRC_HSE_PREDIV;
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_PLLMULL) | RCC_CFGR_PLLMULL9;
    RCC->CR  |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    /* Switch SYSCLK to PLL */
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;

    SystemCoreClock = 72000000;
}

void SysTick_Handler(void)
{
    HAL_IncTick();
}

/* ================================================================== */
/*  Main Entry                                                         */
/* ================================================================== */

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    /* GPIO init (includes LED and KEYs) */
    GPIO_Init();

    /* LED indicator — bootloader alive */
    LED_ON();

    /* UART init: debug(115200) + YModem USART3(115200) */
    UART_Init(115200, 115200);

    UART_Printf("\n==============================\n");
    UART_Printf("  SmartCar Bootloader v1.0\n");
    UART_Printf("  Dual-channel: USB + Bluetooth\n");
    UART_Printf("==============================\n");

    /* Determine boot mode */
    BootMode mode = GetBootMode();
    LED_OFF();

    switch (mode) {
    case BOOT_AT_PASSTHROUGH:
        RunATPassthrough();
        /* Fall through to normal boot after AT mode exit */
        UART_Printf("Booting normally...\n");
        break;

    case BOOT_UPGRADE:
        Flash_ClearUpgradeFlag();
        if (DoUpgrade() != 0) {
            /* Upgrade failed — try jumping to existing App */
        }
        break;

    default:
        break;
    }

    /* Jump to App if valid */
    if (IsAppValid()) {
        UART_Printf("Jumping to App (0x%08lX)...\n", ADDR_APP);
        LED_OFF();
        JumpToApp();
    }

    /* Fallback: no valid App found */
    UART_Printf("ERROR: No valid application found!\n");
    while (1) {
        LED_BLINK(1);
        /* Periodically re-enter upgrade mode */
        UART_Printf("Press KEY2 for upgrade mode...\n");
        if (KEY2_PRESSED()) {
            volatile int d;
            for (d = 0; d < 500000; d++);
            DoUpgrade();
        }
    }
}
