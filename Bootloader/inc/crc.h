#ifndef __CRC_H
#define __CRC_H

#include <stdint.h>

/**
 * @brief  Compute CRC32 over a memory region
 * @param  data  Input buffer
 * @param  len   Buffer length
 * @return CRC32 value
 */
uint32_t CRC32_Calculate(const uint8_t *data, uint32_t len);

/**
 * @brief  Verify CRC32 of stored firmware
 * @param  addr    Flash start address
 * @param  len     Firmware length (excluding 4-byte CRC footer)
 * @param  crc_rcv Expected CRC (stored at addr + len)
 * @return 1 if match, 0 otherwise
 */
int CRC32_Verify(uint32_t addr, uint32_t len, uint32_t crc_rcv);

#endif /* __CRC_H */
