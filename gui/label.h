#pragma once

#include <stdint.h>

#include "widget.h"

typedef enum {
    LABEL_ALIGN_LEFT = 0,
    LABEL_ALIGN_CENTER = 1,
    LABEL_ALIGN_RIGHT = 2,
} label_align_t;

typedef struct label {
    widget_t base;
    char text[64];
    uint32_t color;
    label_align_t align;
} label_t;

label_t* label_create(int x, int y, const char* text);
void label_set_text(label_t* l, const char* text);
void label_set_color(label_t* l, uint32_t color);
void label_set_align(label_t* l, label_align_t align);

