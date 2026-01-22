#include "checkbox.h"

#include <stddef.h>

#include "color.h"
#include "event.h"
#include "font.h"
#include "graphics.h"
#include "window.h"

#define CB_POOL_MAX 8

static checkbox_t g_pool[CB_POOL_MAX];
static uint8_t g_used[CB_POOL_MAX];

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

static void draw_glyph(int px, int py, char c, uint32_t fg) {
    for (int y = 0; y < FONT_HEIGHT; y++) {
        uint8_t bits = font_row_bits(c, y);
        for (int x = 0; x < FONT_WIDTH; x++) {
            uint8_t mask = (uint8_t)(0x80u >> x);
            if (bits & mask) put_pixel(px + x, py + y, fg);
        }
    }
}

static void draw_text(int px, int py, const char* s, uint32_t fg) {
    if (!s) return;
    int x = px;
    while (*s) {
        draw_glyph(x, py, *s++, fg);
        x += FONT_WIDTH;
    }
}

static void mark_dirty(checkbox_t* cb) {
    if (!cb || !cb->base.parent_window) return;
    window_mark_dirty((window_t*)cb->base.parent_window, widget_screen_rect(&cb->base));
}

static void checkbox_draw_impl(widget_t* ww) {
    checkbox_t* cb = (checkbox_t*)ww;
    rect_t r = widget_screen_rect(&cb->base);
    if (rect_empty(r)) return;

    uint32_t fg = RGB(240, 240, 240);
    uint32_t border = RGB(180, 180, 180);
    uint32_t box_bg = RGB(255, 255, 255);
    uint32_t check = RGB(20, 120, 40);

    int box = FONT_HEIGHT;
    int bx = r.x;
    int by = r.y;
    fill_rect(bx, by, box, box, box_bg);
    draw_rect(bx, by, box, box, border);
    if (cb->checked) {
        draw_glyph(bx + 2, by, 'V', check);
    }
    draw_text(bx + box + 6, by, cb->text, fg);
}

static int checkbox_event_impl(widget_t* ww, const struct event* ev) {
    checkbox_t* cb = (checkbox_t*)ww;
    if (!ev) return 0;
    if (ev->type == EVENT_MOUSE_UP && (ev->button & 1)) {
        int inside = widget_contains_point(&cb->base, ev->x, ev->y);
        if (!inside) return 0;
        checkbox_toggle(cb);
        return 1;
    }
    return 0;
}

checkbox_t* checkbox_create(int x, int y, const char* text) {
    for (int i = 0; i < CB_POOL_MAX; i++) {
        if (g_used[i]) continue;
        g_used[i] = 1;
        checkbox_t* cb = &g_pool[i];
        cb->base.type = WIDGET_CHECKBOX;
        cb->base.id = i + 1;
        cb->base.x = x;
        cb->base.y = y;
        cb->base.width = 8 * 40;
        cb->base.height = FONT_HEIGHT;
        cb->base.visible = 1;
        cb->base.enabled = 1;
        cb->base.parent_window = NULL;
        cb->base.draw = checkbox_draw_impl;
        cb->base.event_handler = checkbox_event_impl;
        cb->checked = 0;
        cb->on_change = NULL;
        str_copy(cb->text, sizeof(cb->text), text);
        return cb;
    }
    return NULL;
}

void checkbox_set_onchange(checkbox_t* cb, checkbox_onchange_fn fn) {
    if (!cb) return;
    cb->on_change = fn;
}

void checkbox_toggle(checkbox_t* cb) {
    if (!cb) return;
    cb->checked = (uint8_t)!cb->checked;
    if (cb->on_change) cb->on_change(cb, cb->checked);
    mark_dirty(cb);
}

int checkbox_is_checked(const checkbox_t* cb) { return cb ? (int)cb->checked : 0; }
