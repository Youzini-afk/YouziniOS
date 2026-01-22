#pragma once

#include <stdint.h>

void text_init(void);
void text_set_color(uint32_t fg, uint32_t bg);
void text_clear(void);

void text_putchar(char c);
void text_print(const char* s);
void text_println(const char* s);

