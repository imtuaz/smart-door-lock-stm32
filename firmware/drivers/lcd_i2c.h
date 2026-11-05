/*
 * lcd_i2c.h - 16x2 HD44780 LCD through a PCF8574 I2C backpack.
 *
 * PCF8574 output bits -> LCD pins:
 *   P0 = RS, P1 = RW, P2 = EN, P3 = backlight, P4..P7 = D4..D7
 * The LCD runs in 4-bit mode: each byte is sent as 2 nibbles, and each
 * nibble is latched by a pulse on EN.
 */
#ifndef LCD_I2C_H
#define LCD_I2C_H

#include <stdint.h>

int  lcd_init(void);                         /* 0 = OK, -1 = no answer */
void lcd_clear(void);
void lcd_set_cursor(uint8_t col, uint8_t row);
void lcd_print(const char *s);
/* Rewrite both lines, padded with spaces (no clear -> no flicker) */
void lcd_show(const char *line0, const char *line1);

#endif /* LCD_I2C_H */
