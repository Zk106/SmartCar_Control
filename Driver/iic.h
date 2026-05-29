#ifndef __IIC_H
#define __IIC_H

#include <stdint.h>

/**
 * @brief  Initialize software IIC pins (PB6-SCL, PB7-SDA)
 */
void IIC_Init(void);

/**
 * @brief  Write a byte to a device register
 * @param  dev_addr  7-bit IIC device address
 * @param  reg       Register address
 * @param  data      Data byte
 * @return 0 on success
 */
int IIC_WriteReg(uint8_t dev_addr, uint8_t reg, uint8_t data);

/**
 * @brief  Read multiple bytes from a device
 * @param  dev_addr  7-bit IIC device address
 * @param  reg       Register address
 * @param  buf       Output buffer
 * @param  len       Number of bytes to read
 * @return 0 on success
 */
int IIC_ReadRegs(uint8_t dev_addr, uint8_t reg, uint8_t *buf, uint16_t len);

/**
 * @brief  Read a single byte from a device register
 */
int IIC_ReadReg(uint8_t dev_addr, uint8_t reg, uint8_t *data);

#endif /* __IIC_H */
