/**
 * @file    uart.c
 * @brief   UART driver — 3 UARTs: debug(USART1), BT(USART2), YModem(USART3)
 *
 * Self-contained HAL init — no CubeMX dependency for basic operation.
 * Regenerate with CubeMX if you need to modify UART parameters.
 */
#include "uart.h"
#include "stm32f1xx_hal.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* HAL handles */
UART_HandleTypeDef huart1;   /* Debug */
UART_HandleTypeDef huart2;   /* HC-06 Bluetooth */
UART_HandleTypeDef huart3;   /* USB-TTL YModem */

/* ================================================================== */
/*  USART Init (self-contained, register-level)                        */
/* ================================================================== */

void UART_Init(uint32_t baud1, uint32_t baud3)
{
    /* ---- USART1 (PA9=TX, PA10=RX) — debug printf ---- */
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN | RCC_APB2ENR_IOPAEN;

    GPIOA->CRH &= ~(GPIO_CRH_CNF9 | GPIO_CRH_MODE9 | GPIO_CRH_CNF10 | GPIO_CRH_MODE10);
    GPIOA->CRH |= GPIO_CRH_CNF9_1 | GPIO_CRH_MODE9_1;   /* PA9=TX(af-pp 50MHz) */
    /* PA10=RX(input-floating) — already reset */

    USART1->BRR = 72000000 / baud1;
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
    USART1->CR2 = 0;
    USART1->CR3 = 0;

    /* ---- USART2 (PA2=TX, PA3=RX) — HC-06 Bluetooth ---- */
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;

    GPIOA->CRL &= ~(GPIO_CRL_CNF2 | GPIO_CRL_MODE2 | GPIO_CRL_CNF3 | GPIO_CRL_MODE3);
    GPIOA->CRL |= GPIO_CRL_CNF2_1 | GPIO_CRL_MODE2_1;   /* PA2=TX(af-pp) */
    /* PA3=RX(input-floating) */

    USART2->BRR = 72000000 / 9600;
    USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
    USART2->CR2 = 0;
    USART2->CR3 = 0;

    /* ---- USART3 (PB10=TX, PB11=RX) — USB-TTL YModem ---- */
    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;

    GPIOB->CRH &= ~(GPIO_CRH_CNF10 | GPIO_CRH_MODE10 | GPIO_CRH_CNF11 | GPIO_CRH_MODE11);
    GPIOB->CRH |= GPIO_CRH_CNF10_1 | GPIO_CRH_MODE10_1; /* PB10=TX(af-pp) */
    /* PB11=RX(input-floating) */

    USART3->BRR = 72000000 / baud3;
    USART3->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
    USART3->CR2 = 0;
    USART3->CR3 = 0;

    /* Init HAL handles for compatibility with HAL_Delay etc. */
    huart1.Instance = USART1;
    huart2.Instance = USART2;
    huart3.Instance = USART3;
}

/* ================================================================== */
/*  USART1 — Debug                                                     */
/* ================================================================== */

void UART_SendByte(uint8_t ch)
{
    while (!(USART1->SR & USART_SR_TXE));
    USART1->DR = ch;
}

int UART_RecvByte(uint8_t *ch, uint32_t timeout_ms)
{
    while (timeout_ms--) {
        if (USART3->SR & USART_SR_RXNE) {
            *ch = (uint8_t)(USART3->DR & 0xFF);
            return 0;
        }
        for (volatile uint32_t d = 0; d < 10000; d++);
    }
    return -1;
}

void UART_Printf(const char *fmt, ...)
{
    char buf[256];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (n > (int)sizeof(buf) - 1)
        n = (int)sizeof(buf) - 1;
    for (int i = 0; i < n; i++)
        UART_SendByte((uint8_t)buf[i]);
}

/* ================================================================== */
/*  USART2 — HC-06 Bluetooth (PA2=TX, PA3=RX)                         */
/* ================================================================== */

void UART_BT_Init(uint32_t baud)
{
    USART2->BRR = 72000000 / baud;
    USART2->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

void UART_BT_SendByte(uint8_t ch)
{
    while (!(USART2->SR & USART_SR_TXE));
    USART2->DR = ch;
}

int UART_BT_RecvByte(uint8_t *ch, uint32_t timeout_ms)
{
    while (timeout_ms--) {
        if (USART2->SR & USART_SR_RXNE) {
            *ch = (uint8_t)(USART2->DR & 0xFF);
            return 0;
        }
        for (volatile uint32_t d = 0; d < 10000; d++);
    }
    return -1;
}

int UART_BT_ATCmd(const char *cmd, char *resp, uint16_t resp_size,
                  uint32_t timeout_ms)
{
    for (const char *p = cmd; *p; p++)
        UART_BT_SendByte((uint8_t)*p);
    UART_BT_SendByte('\r');
    UART_BT_SendByte('\n');

    uint16_t idx = 0;
    memset(resp, 0, resp_size);
    while (idx < resp_size - 1) {
        uint8_t ch;
        if (UART_BT_RecvByte(&ch, timeout_ms) != 0)
            break;
        resp[idx++] = (char)ch;
        if (idx >= 4 && strstr(resp, "OK") != NULL)
            break;
    }

    return (strstr(resp, "OK") != NULL) ? 1 : 0;
}

/* ================================================================== */
/*  USART3 — YModem upgrade (USB-TTL)                                  */
/* ================================================================== */

void UART3_SendByte(uint8_t ch)
{
    while (!(USART3->SR & USART_SR_TXE));
    USART3->DR = ch;
}

/* ================================================================== */
/*  Dual-channel for bootloader                                        */
/* ================================================================== */

void UART_GetChannels(UART_Channel ch[UART_CH_COUNT])
{
    ch[UART_CH_USB].send = UART3_SendByte;
    ch[UART_CH_USB].recv = UART_RecvByte;
    ch[UART_CH_USB].name = "USB-TTL";

    ch[UART_CH_BT].send = UART_BT_SendByte;
    ch[UART_CH_BT].recv = UART_BT_RecvByte;
    ch[UART_CH_BT].name = "HC-06 BT";
}
