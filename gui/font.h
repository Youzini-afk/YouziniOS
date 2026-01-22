#pragma once

#include <stdint.h>

#define FONT_WIDTH 8
#define FONT_HEIGHT 16

/* 返回某个字符在指定行（0..15）的位图（每 bit 代表一个像素，bit7 为最左像素） */
uint8_t font_row_bits(char c, int row);
