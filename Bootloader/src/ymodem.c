/**
 * @file    ymodem.c
 * @brief   YModem protocol — receiver side for IAP bootloader
 */
#include "ymodem.h"
#include <string.h>

/* ------------------------------------------------------------------ */
/*  Internal: CRC16-CCITT                                              */
/* ------------------------------------------------------------------ */
static uint16_t crc16_update(uint16_t crc, uint8_t data)
{
    crc ^= (uint16_t)data << 8;
    for (int i = 0; i < 8; i++)
        crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : (crc << 1);
    return crc;
}

static uint16_t crc16_block(const uint8_t *buf, uint32_t len)
{
    uint16_t crc = 0;
    for (uint32_t i = 0; i < len; i++)
        crc = crc16_update(crc, buf[i]);
    return crc;
}

/* ------------------------------------------------------------------ */
/*  Receive Firmware (Bootloader Side)                                 */
/* ------------------------------------------------------------------ */

int YModem_Receive(YModem_IO *io, uint32_t *total)
{
    uint8_t buf[YM_PACKET_1K + 16];
    uint32_t offset = 0;
    uint8_t seq = 0;
    int retries = 0;

    *total = 0;

    /* Start by sending 'C' to request CRC mode */
    io->send(YM_C);

    while (1) {
        uint8_t hdr;
        if (io->recv(&hdr, YM_TIMEOUT_RX) != 0)
            goto timeout;

        if (hdr == YM_SOH || hdr == YM_STX) {
            uint32_t pkt_len = (hdr == YM_STX) ? YM_PACKET_1K : YM_PACKET_128;
            uint8_t pkt_seq, pkt_seq_inv;

            /* Read sequence number and its complement */
            if (io->recv(&pkt_seq, YM_TIMEOUT_RX) != 0 ||
                io->recv(&pkt_seq_inv, YM_TIMEOUT_RX) != 0)
                goto timeout;

            if (pkt_seq != (uint8_t)~pkt_seq_inv) {
                io->send(YM_NAK);
                continue;
            }

            /* Read payload */
            for (uint32_t i = 0; i < pkt_len; i++) {
                if (io->recv(&buf[i], YM_TIMEOUT_RX) != 0)
                    goto timeout;
            }

            /* Read CRC */
            uint8_t crc_h, crc_l;
            if (io->recv(&crc_h, YM_TIMEOUT_RX) != 0 ||
                io->recv(&crc_l, YM_TIMEOUT_RX) != 0)
                goto timeout;

            uint16_t crc_rcv = ((uint16_t)crc_h << 8) | crc_l;
            uint16_t crc_cal = crc16_block(buf, pkt_len);

            if (crc_cal != crc_rcv) {
                io->send(YM_NAK);
                continue;
            }

            /* Sequence number check */
            if (pkt_seq == seq + 1) {
                seq = pkt_seq;
                if (seq == 0) {
                    /* First packet — filename packet, skip */
                } else {
                    /* Data packet — write to flash */
                    if (io->write(buf, pkt_len) != 0) {
                        io->send(YM_CAN);
                        return -1;
                    }
                    offset += pkt_len;
                    *total = offset;
                }
                io->send(YM_ACK);
                retries = 0;
            } else if (pkt_seq == seq) {
                /* Duplicate — ACK and skip */
                io->send(YM_ACK);
            } else {
                io->send(YM_NAK);
            }

        } else if (hdr == YM_EOT) {
            io->send(YM_ACK);
            /* Wait for optional second EOT (YModem convention) */
            if (io->recv(&hdr, 500) == 0 && hdr == YM_EOT)
                io->send(YM_ACK);
            return 0;

        } else if (hdr == YM_CAN) {
            return -1;  /* Transmission cancelled by sender */

        } else {
            if (++retries >= YM_MAX_RETRIES)
                return -1;
        }
    }

timeout:
    return -1;
}

int YModem_Send(YModem_IO *io, const uint8_t *data, uint32_t len)
{
    (void)io; (void)data; (void)len;
    /* Sender side not implemented for embedded target */
    return -1;
}
