#pragma once

#include <stdint.h>

#include "widget.h"

typedef struct checkbox checkbox_t;
typedef void (*checkbox_onchange_fn)(checkbox_t* cb, int checked);

struct checkbox {
    widget_t base;
    char text[48];
    uint8_t checked;
    checkbox_onchange_fn on_change;
};

checkbox_t* checkbox_create(int x, int y, const char* text);
void checkbox_set_onchange(checkbox_t* cb, checkbox_onchange_fn fn);
void checkbox_toggle(checkbox_t* cb);
int checkbox_is_checked(const checkbox_t* cb);

