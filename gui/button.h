#pragma once

#include "widget.h"

typedef struct button button_t;
typedef void (*button_onclick_fn)(button_t* b);

struct button {
    widget_t base;
    char text[32];
    uint8_t state; /* 0 normal, 1 hover, 2 down */
    button_onclick_fn on_click;
};

button_t* button_create(int x, int y, int w, int h, const char* text);
void button_set_onclick(button_t* b, button_onclick_fn fn);

