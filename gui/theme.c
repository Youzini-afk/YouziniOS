#include "theme.h"

#include "color.h"

static const theme_t g_theme = {
    .desktop_bg = COLOR_DARK_GREY,

    .window_bg = RGB(48, 48, 56),
    .border = RGB(220, 220, 220),
    .title_active = RGB(40, 120, 240),
    .title_inactive = RGB(80, 80, 90),
    .title_text = COLOR_WHITE,

    .close_bg = RGB(220, 60, 60),
    .close_fg = COLOR_WHITE,

    .title_height = 24,
    .border_width = 2,
    .close_size = 18,
};

const theme_t* theme_get(void) { return &g_theme; }

