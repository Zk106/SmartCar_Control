#ifndef __OLED_H
#define __OLED_H

#include <stdint.h>

/* OLED size */
#define OLED_WIDTH   128
#define OLED_HEIGHT  64

/**
 * @brief  Initialize OLED display (SSD1306, IIC)
 */
void OLED_Init(void);

/**
 * @brief  Clear the display buffer
 */
void OLED_Clear(void);

/**
 * @brief  Refresh display (flush buffer to OLED)
 */
void OLED_Refresh(void);

/**
 * @brief  Show a string at (x, y)
 * @param  x     Column (0-127)
 * @param  y     Page (0-7, each page = 8 pixels)
 * @param  str   Null-terminated string
 */
void OLED_ShowString(uint8_t x, uint8_t y, const char *str);

/**
 * @brief  Show a signed integer at (x, y)
 */
void OLED_ShowNum(uint8_t x, uint8_t y, int32_t num, uint8_t digits);

/**
 * @brief  Show a float at (x, y) with decimal places
 */
void OLED_ShowFloat(uint8_t x, uint8_t y, float val, uint8_t decimal);

#endif /* __OLED_H */
