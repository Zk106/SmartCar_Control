/**
 * @file    iic.c
 * @brief   Software IIC bit-bang on PB6(SCL)/PB7(SDA) — register-level
 *
 * Reference: STM32F103xx RM0008, Section 8.2
 */
#include "iic.h"
#include "stm32f1xx.h"

/* ------------------------------------------------------------------ */
/*  Pin definitions                                                     */
/* ------------------------------------------------------------------ */
#define SCL_PIN     6
#define SDA_PIN     7

#define SCL_HIGH()  GPIOB->BSRR = (1 << SCL_PIN)
#define SCL_LOW()   GPIOB->BSRR = (1 << (SCL_PIN + 16))
#define SDA_HIGH()  GPIOB->BSRR = (1 << SDA_PIN)
#define SDA_LOW()   GPIOB->BSRR = (1 << (SDA_PIN + 16))
#define SDA_READ()  ((GPIOB->IDR >> SDA_PIN) & 1)

/* ~5µs delay @72MHz (50 loops × ~6 cycles ≈ 4.2µs) — 100kHz IIC */
#define IIC_DELAY()  { for (volatile int _d = 0; _d < 50; _d++); }

/* ================================================================== */
/*  Init                                                                */
/* ================================================================== */
void IIC_Init(void)
{
    /* Enable GPIOB clock */
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;

    /* PB6, PB7: open-drain output, 2MHz
     *   CNF=01 (open-drain), MODE=10 (2MHz)
     *   Open-drain allows readback of pin state via IDR
     */
    GPIOB->CRL &= ~(GPIO_CRL_CNF6 | GPIO_CRL_MODE6 |
                    GPIO_CRL_CNF7 | GPIO_CRL_MODE7);
    GPIOB->CRL |= (GPIO_CRL_CNF6_0 | GPIO_CRL_MODE6_1) |
                  (GPIO_CRL_CNF7_0 | GPIO_CRL_MODE7_1);

    /* Idle: both high */
    SCL_HIGH();
    SDA_HIGH();
}

/* ================================================================== */
/*  Bit-bang primitives                                                */
/* ================================================================== */

static void iic_start(void)
{
    SDA_HIGH(); IIC_DELAY();
    SCL_HIGH(); IIC_DELAY();
    SDA_LOW();  IIC_DELAY();
    SCL_LOW();  IIC_DELAY();
}

static void iic_stop(void)
{
    SDA_LOW();  IIC_DELAY();
    SCL_HIGH(); IIC_DELAY();
    SDA_HIGH(); IIC_DELAY();
}

static void iic_ack(void)
{
    SDA_LOW();  IIC_DELAY();
    SCL_HIGH(); IIC_DELAY();
    SCL_LOW();
}

static void iic_nack(void)
{
    SDA_HIGH(); IIC_DELAY();
    SCL_HIGH(); IIC_DELAY();
    SCL_LOW();
}

static int iic_wait_ack(void)
{
    SDA_HIGH(); IIC_DELAY();
    SCL_HIGH(); IIC_DELAY();
    int ack = SDA_READ();
    SCL_LOW();
    return ack; /* 0 = ACK, 1 = NAK */
}

static void iic_send_byte(uint8_t byte)
{
    for (int i = 0; i < 8; i++) {
        if (byte & 0x80) SDA_HIGH(); else SDA_LOW();
        byte <<= 1;
        IIC_DELAY();
        SCL_HIGH(); IIC_DELAY();
        SCL_LOW();
    }
}

static uint8_t iic_read_byte(void)
{
    uint8_t byte = 0;
    SDA_HIGH();
    for (int i = 0; i < 8; i++) {
        IIC_DELAY(); SCL_HIGH();
        byte = (byte << 1) | (SDA_READ() ? 1 : 0);
        IIC_DELAY(); SCL_LOW();
    }
    return byte;
}

/* ================================================================== */
/*  Public API                                                          */
/* ================================================================== */

int IIC_WriteReg(uint8_t dev_addr, uint8_t reg, uint8_t data)
{
    iic_start();
    iic_send_byte(dev_addr << 1);   /* Write addr */
    if (iic_wait_ack()) goto err;
    iic_send_byte(reg);
    if (iic_wait_ack()) goto err;
    iic_send_byte(data);
    if (iic_wait_ack()) goto err;
    iic_stop();
    return 0;
err:
    iic_stop();
    return -1;
}

int IIC_ReadRegs(uint8_t dev_addr, uint8_t reg, uint8_t *buf, uint16_t len)
{
    iic_start();
    iic_send_byte(dev_addr << 1);
    if (iic_wait_ack()) goto err;
    iic_send_byte(reg);
    if (iic_wait_ack()) goto err;

    iic_start();                    /* Repeated start */
    iic_send_byte((dev_addr << 1) | 1);
    if (iic_wait_ack()) goto err;

    for (uint16_t i = 0; i < len; i++) {
        buf[i] = iic_read_byte();
        if (i == len - 1) iic_nack(); else iic_ack();
    }
    iic_stop();
    return 0;
err:
    iic_stop();
    return -1;
}

int IIC_ReadReg(uint8_t dev_addr, uint8_t reg, uint8_t *data)
{
    return IIC_ReadRegs(dev_addr, reg, data, 1);
}
