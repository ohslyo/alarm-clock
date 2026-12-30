#ifndef OLED_H
#define OLED_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define OLED_I2C_ADDRESS 0x3C
#define OLED_WIDTH 128
#define OLED_HEIGHT 64

bool oled_init(void);
void oled_clear(void);
void oled_draw_string(size_t x, size_t y, const char *text);
bool oled_display(void);

#endif
