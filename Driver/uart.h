#ifndef __UART_H
#define __UART_H

#include <stdint.h>

/* UART channel IDs for bootloader dual-channel upgrade */
#define UART_CH_USB     0   /* USART3 — USB-TTL wired */
#define UART_CH_BT      1   /* USART2 — HC-06 Bluetooth */
#define UART_CH_COUNT   2

/* ================================================================== */
/*  USART1 — Debug output                                             */
/* ================================================================== */
void    UART_Init(uint32_t baud1, uint32_t baud3);
void    UART_SendByte(uint8_t ch);
int     UART_RecvByte(uint8_t *ch, uint32_t timeout_ms);
void    UART_Printf(const char *fmt, ...);

/* ================================================================== */
/*  USART2 — HC-06 Bluetooth module                                   */
/* ================================================================== */

/**
 * @brief  Initialize UART2 for HC-06 Bluetooth (PA2=TX, PA3=RX)
 * @param  baud  Default 9600 (HC-06 factory default)
 */
void    UART_BT_Init(uint32_t baud);

/**
 * @brief  Send byte over HC-06 Bluetooth
 */
void    UART_BT_SendByte(uint8_t ch);

/**
 * @brief  Receive byte from HC-06 Bluetooth with timeout
 * @return 0 on success, -1 on timeout
 */
int     UART_BT_RecvByte(uint8_t *ch, uint32_t timeout_ms);

/**
 * @brief  Send AT command to HC-06 and wait for response
 * @param  cmd   AT command string (e.g. "AT+NAMESmartCar")
 * @param  resp  Buffer for response string
 * @param  resp_size  Buffer size
 * @param  timeout_ms  Timeout per read
 * @return 1 if "OK" received, 0 otherwise
 */
int     UART_BT_ATCmd(const char *cmd, char *resp, uint16_t resp_size,
                      uint32_t timeout_ms);

/* ================================================================== */
/*  USART3 — YModem upgrade (USB-TTL)                                 */
/* ================================================================== */
void    UART3_SendByte(uint8_t ch);

/* ================================================================== */
/*  Bootloader dual-channel polling                                    */
/* ================================================================== */

/**
 * @brief  YModem I/O function pointers for a UART channel
 */
typedef struct {
    void (*send)(uint8_t ch);
    int  (*recv)(uint8_t *ch, uint32_t timeout);
    const char *name;
} UART_Channel;

/**
 * @brief  Get available UART channels
 * @param  ch  OUT: array of channels (size UART_CH_COUNT)
 */
void    UART_GetChannels(UART_Channel ch[UART_CH_COUNT]);

#endif /* __UART_H */
