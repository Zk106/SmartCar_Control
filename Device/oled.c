#include "oled.h"
#include "Driver/iic.h"

/* SSD1306 IIC address */
#define SSD1306_ADDR    0x3C

/* Internal framebuffer */
static uint8_t fb[OLED_WIDTH * OLED_HEIGHT / 8];

/* ------------------------------------------------------------------ */
/*  Low-level: send command / data to SSD1306 via IIC                  */
/* ------------------------------------------------------------------ */
static void ssd1306_send(uint8_t type, uint8_t data)
{
    IIC_WriteReg(SSD1306_ADDR, type, data);  /* Simplified */
    (void)type; (void)data;
}

static void ssd1306_cmd(uint8_t cmd)   { ssd1306_send(0x00, cmd); }
static void ssd1306_data(uint8_t data) { ssd1306_send(0x40, data); }

/* ------------------------------------------------------------------ */
/*  Public                                                             */
/* ------------------------------------------------------------------ */

void OLED_Init(void)
{
    /* SSD1306 init sequence */
    ssd1306_cmd(0xAE); /* Display OFF */
    ssd1306_cmd(0x20); ssd1306_cmd(0x00); /* Horizontal addressing */
    ssd1306_cmd(0xB0); /* Page start */
    ssd1306_cmd(0xC8); /* COM scan direction */
    ssd1306_cmd(0x00); /* Low column */
    ssd1306_cmd(0x10); /* High column */
    ssd1306_cmd(0x40); /* Start line */
    ssd1306_cmd(0x81); ssd1306_cmd(0xFF); /* Contrast max */
    ssd1306_cmd(0xA1); /* Segment remap */
    ssd1306_cmd(0xA6); /* Normal display */
    ssd1306_cmd(0xA8); ssd1306_cmd(0x3F); /* MUX ratio */
    ssd1306_cmd(0xA4); /* Entire display ON */
    ssd1306_cmd(0xD3); ssd1306_cmd(0x00); /* Display offset */
    ssd1306_cmd(0xD5); ssd1306_cmd(0xF0); /* Clock divide */
    ssd1306_cmd(0xD9); ssd1306_cmd(0x22); /* Pre-charge */
    ssd1306_cmd(0xDA); ssd1306_cmd(0x12); /* COM pins */
    ssd1306_cmd(0xDB); ssd1306_cmd(0x20); /* VCOMH */
    ssd1306_cmd(0x8D); ssd1306_cmd(0x14); /* Charge pump ON */
    ssd1306_cmd(0xAF); /* Display ON */

    OLED_Clear();
    OLED_Refresh();
}

void OLED_Clear(void)
{
    for (int i = 0; i < sizeof(fb); i++)
        fb[i] = 0x00;
}

void OLED_Refresh(void)
{
    ssd1306_cmd(0x21); ssd1306_cmd(0); ssd1306_cmd(127); /* Column range */
    ssd1306_cmd(0x22); ssd1306_cmd(0); ssd1306_cmd(7);   /* Page range */
    for (int i = 0; i < sizeof(fb); i++)
        ssd1306_data(fb[i]);
}

void OLED_ShowString(uint8_t x, uint8_t y, const char *str)
{
    /* TODO: ASCII font rendering into framebuffer */
    (void)x; (void)y; (void)str;
}

void OLED_ShowNum(uint8_t x, uint8_t y, int32_t num, uint8_t digits)
{
    char buf[16];
    char fmt[8];
    fmt[0] = '%'; fmt[1] = '0' + digits; fmt[2] = 'd'; fmt[3] = '\0';
    /* snprintf(buf, sizeof(buf), fmt, num); */
    OLED_ShowString(x, y, buf);
    (void)num; (void)fmt;
}

void OLED_ShowFloat(uint8_t x, uint8_t y, float val, uint8_t decimal)
{
    char buf[16];
    /* snprintf(buf, sizeof(buf), "%.*f", decimal, val); */
    OLED_ShowString(x, y, buf);
    (void)decimal;
}
