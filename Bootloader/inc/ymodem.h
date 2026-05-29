/**
 * @file    ymodem.h
 * @brief   YModem protocol implementation for IAP
 *
 * Supports YModem (128-byte and 1K-byte packet modes).
 * Standard frame format:
 *   SOH/STX + Seq[1] + ~Seq[1] + Payload[N] + CRC_H[1] + CRC_L[1]
 */
#ifndef __YMODEM_H
#define __YMODEM_H

#include <stdint.h>

/* Protocol characters */
#define YM_SOH             0x01    /* 128-byte packet */
#define YM_STX             0x02    /* 1K-byte packet */
#define YM_EOT             0x04    /* End of transmission */
#define YM_ACK             0x06    /* Acknowledge */
#define YM_NAK             0x15    /* Negative acknowledge */
#define YM_CAN             0x18    /* Cancel */
#define YM_C               0x43    /* 'C' — request CRC mode */

/* Packet sizes */
#define YM_PACKET_128      128
#define YM_PACKET_1K       1024
#define YM_HEADER_SIZE     3       /* SOH/STX + seq + ~seq */
#define YM_TRAILER_SIZE    2       /* CRC16 */

/* Timeouts (in ms) */
#define YM_TIMEOUT_RX      1000
#define YM_TIMEOUT_TX      100
#define YM_MAX_RETRIES     5

/* Callback: send one byte via UART */
typedef void (*YM_SendByte)(uint8_t ch);
/* Callback: receive one byte via UART (0 on timeout) */
typedef int  (*YM_RecvByte)(uint8_t *ch, uint32_t timeout_ms);
/* Callback: write received data packet to flash */
typedef int  (*YM_WriteData)(const uint8_t *data, uint32_t len);

typedef struct {
    YM_SendByte  send;
    YM_RecvByte  recv;
    YM_WriteData write;
} YModem_IO;

/**
 * @brief  Receive firmware via YModem (receiver/bootloader side)
 * @param  io     I/O callbacks
 * @param  total  OUT: total bytes received
 * @return 0 on success, -1 on error/cancel
 */
int YModem_Receive(YModem_IO *io, uint32_t *total);

/**
 * @brief  Send firmware via YModem (sender/PC side, for reference)
 * @param  io    I/O callbacks
 * @param  data  Firmware binary data
 * @param  len   Firmware length
 * @return 0 on success, -1 on error
 */
int YModem_Send(YModem_IO *io, const uint8_t *data, uint32_t len);

#endif /* __YMODEM_H */
