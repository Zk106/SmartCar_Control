/**
 * @file    crc.c
 * @brief   CRC32 calculation — IEEE 802.3, polynomial 0xEDB88320
 *
 * Runtime-generated lookup table (saves 1KB of code space vs static table).
 * Same algorithm as PC-side FirmwarePacker for cross-verification.
 */
#include "crc.h"

static uint32_t crc32_tab[256];
static int      tab_init = 0;

static void crc32_init_tab(void)
{
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t crc = i;
        for (int j = 0; j < 8; j++)
            crc = (crc & 1) ? ((crc >> 1) ^ 0xEDB88320UL) : (crc >> 1);
        crc32_tab[i] = crc;
    }
    tab_init = 1;
}

uint32_t CRC32_Calculate(const uint8_t *data, uint32_t len)
{
    if (!tab_init) crc32_init_tab();
    uint32_t crc = 0xFFFFFFFF;
    for (uint32_t i = 0; i < len; i++)
        crc = crc32_tab[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFF;
}

int CRC32_Verify(uint32_t addr, uint32_t len, uint32_t crc_rcv)
{
    uint32_t cal = CRC32_Calculate((const uint8_t *)addr, len);
    return (cal == crc_rcv) ? 1 : 0;
}
