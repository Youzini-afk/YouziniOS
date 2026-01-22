#include "button.h"

#include <stddef.h>

#include "color.h"
#include "event.h"
#include "font.h"
#include "graphics.h"
#include "theme.h"
#include "window.h"

#define BTN_POOL_MAX 16

static button_t g_pool[BTN_POOL_MAX];
static uint8_t g_used[BTN_POOL_MAX];

static void str_copy(char* dst, size_t dst_size, const char* src) {
    if (!dst || dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    for (; i + 1 < dst_size && src[i]; i++) dst[i] = src[i];
    dst[i] = '\0';
}

static void draw_glyph(int px, int py, char c, uint32_t fg, uint32_t bg, int draw_bg) {
    for (int y = 0; y < FONT_HEIGHT; y++) {
        uint8_t bits = font_row_bits(c, y);
        for (int x = 0; x < FONT_WIDTH; x++) {
            uint8_t mask = (uint8_t)(0x80u >> x);
            if (bits & mask) put_pixel(px + x, py + y, fg);
            else if (draw_bg) put_pixel(px + x, py + y, bg);
        }
    }
}

static void draw_text(int px, int py, const char* s, uint32_t fg) {
    if (!s) return;
    int x = px;
    while (*s) {
        draw_glyph(x, py, *s++, fg, 0, 0);
        x += FONT_WIDTH;
    }
}

static void mark_dirty(widget_t* w) {
    if (!w || !w->parent_window) return;
    window_mark_dirty((window_t*)w->parent_window, widget_screen_rect(w));
}

static void button_draw_impl(widget_t* ww) {
    button_t* b = (button_t*)ww;
    rect_t r = widget_screen_rect(&b->base);
    if (rect_empty(r)) return;

    uint32_t bg = RGB(200, 200, 200);
    uint32_t border = RGB(80, 80, 80);
    uint32_t text = RGB(20, 20, 20);

    if (!b->base.enabled) {
        bg = RGB(160, 160, 160);
        text = RGB(80, 80, 80);
    } else if (b->state == 1) {
        bg = RGB(220, 220, 220);
    } else if (b->state == 2) {
        bg = RGB(150, 150, 150);
    }

    fill_rect(r.x, r.y, r.w, r.h, bg);
    draw_rect(r.x, r.y, r.w, r.h, border);

    int tw = 0;
    for (const char* p = b->text; p && *p; p++) tw += FONT_WIDTH;
    int tx = r.x + (r.w - tw) / 2;
    int ty = r.y + (r.h - FONT_HEIGHT) / 2;
    draw_text(tx, ty, b->text, text);
}

static int button_event_impl(widget_t* ww, const struct event* ev) {
    button_t* b = (button_t*)ww;
    if (!ev) return 0;

    int inside = widget_contains_point(&b->base, ev->x, ev->y);

    if (ev->type == EVENT_MOUSE_MOVE) {
        uint8_t new_state = b->state;
        if (b->state == 2) {
            new_state = inside ? 2 : 2;
        } else {
            new_state = inside ? 1 : 0;
        }
        if (new_state != b->state) {
            b->state = new_state;
            mark_dirty(&b->base);
            return 1;
        }
        return 0;
    }

    if (ev->type == EVENT_MOUSE_DOWN && (ev->button & 1)) {
        if (!inside) return 0;
        if (b->state != 2) {
            b->state = 2;
            mark_dirty(&b->base);
        }
        return 1;
    }

    if (ev->type == EVENT_MOUSE_UP && (ev->button & 1)) {
        int was_down = (b->state == 2);
        uint8_t new_state = inside ? 1 : 0;
        if (new_state != b->state) {
            b->state = new_state;
            mark_dirty(&b->base);
        }
        if (was_down && inside && b->on_click) {
            b->on_click(b);
            mark_dirty(&b->base);
            return 1;
        }
        return was_down ? 1 : 0;
    }

    return 0;
}

button_t* button_create(int x, int y, int w, int h, const char* text) {
    for (int i = 0; i < BTN_POOL_MAX; i++) {
        if (g_used[i]) continue;
        g_used[i] = 1;
        button_t* b = &g_pool[i];
        b->base.type = WIDGET_BUTTON;
        b->base.id = i + 1;
        b->base.x = x;
        b->base.y = y;
        b->base.width = w;
        b->base.height = h;
        b->base.visible = 1;
        b->base.enabled = 1;
        b->base.parent_window = NULL;
        b->base.draw = button_draw_impl;
        b->base.event_handler = button_event_impl;
        b->state = 0;
        b->on_click = NULL;
        str_copy(b->text, sizeof(b->text), text);
        return b;
    }
    return NULL;
}

void button_set_onclick(button_t* b, button_onclick_fn fn) {
    if (!b) return;
    b->on_click = fn;
}
