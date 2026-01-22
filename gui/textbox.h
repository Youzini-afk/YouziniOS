#pragma once

#include <stdint.h>

#include "widget.h"

typedef struct textbox {
    widget_t base;
    char text[96];
    uint16_t length;
    uint16_t cursor_pos;
    uint16_t max_length;
    uint8_t focused;
} textbox_t;

textbox_t* textbox_create(int x, int y, int w, int h);
const char* textbox_get_text(const textbox_t* tb);
void textbox_set_text(textbox_t* tb, const char* text);

