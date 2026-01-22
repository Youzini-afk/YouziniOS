#pragma once

#include <stdint.h>

typedef struct {
    uint32_t desktop_bg;

    uint32_t window_bg;
    uint32_t border;
    uint32_t title_active;
    uint32_t title_inactive;
    uint32_t title_text;

    uint32_t close_bg;
    uint32_t close_fg;

    int title_height;
    int border_width;
    int close_size;
} theme_t;

const theme_t* theme_get(void);

