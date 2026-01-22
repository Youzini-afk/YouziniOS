#include "label.h"

#include <stddef.h>

#include "font.h"
#include "graphics.h"
#include "window.h"

#define LABEL_POOL_MAX 16

static label_t g_pool[LABEL_POOL_MAX];
static uint8_t g_used[LABEL_POOL_MAX];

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

static void label_draw_impl(widget_t* ww) {
    label_t* l = (label_t*)ww;
    rect_t r = widget_screen_rect(&l->base);
    if (rect_empty(r)) return;

    int tw = 0;
    for (const char* p = l->text; p && *p; p++) tw += FONT_WIDTH;
    int x = r.x;
    if (l->align == LABEL_ALIGN_CENTER) x = r.x + (r.w - tw) / 2;
    else if (l->align == LABEL_ALIGN_RIGHT) x = r.x + (r.w - tw);
    int y = r.y;
    draw_text(x, y, l->text, l->color);
}

label_t* label_create(int x, int y, const char* text) {
    for (int i = 0; i < LABEL_POOL_MAX; i++) {
        if (g_used[i]) continue;
        g_used[i] = 1;
        label_t* l = &g_pool[i];
        l->base.type = WIDGET_LABEL;
        l->base.id = i + 1;
        l->base.x = x;
        l->base.y = y;
        l->base.width = 8 * 40;
        l->base.height = FONT_HEIGHT;
        l->base.visible = 1;
        l->base.enabled = 1;
        l->base.parent_window = NULL;
        l->base.draw = label_draw_impl;
        l->base.event_handler = NULL;
        l->color = 0x00FFFFFF;
        l->align = LABEL_ALIGN_LEFT;
        str_copy(l->text, sizeof(l->text), text);
        return l;
    }
    return NULL;
}

void label_set_text(label_t* l, const char* text) {
    if (!l) return;
    str_copy(l->text, sizeof(l->text), text);
    if (l->base.parent_window) window_mark_dirty((window_t*)l->base.parent_window, widget_screen_rect(&l->base));
}

void label_set_color(label_t* l, uint32_t color) {
    if (!l) return;
    l->color = color;
    if (l->base.parent_window) window_mark_dirty((window_t*)l->base.parent_window, widget_screen_rect(&l->base));
}

void label_set_align(label_t* l, label_align_t align) {
    if (!l) return;
    l->align = align;
    if (l->base.parent_window) window_mark_dirty((window_t*)l->base.parent_window, widget_screen_rect(&l->base));
}

