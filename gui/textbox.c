#include "textbox.h"

#include <stddef.h>

#include "../drivers/timer.h"
#include "color.h"
#include "event.h"
#include "font.h"
#include "graphics.h"
#include "theme.h"
#include "window.h"

#define TB_POOL_MAX 8

static textbox_t g_pool[TB_POOL_MAX];
static uint8_t g_used[TB_POOL_MAX];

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

static void mark_dirty(textbox_t* tb) {
    if (!tb || !tb->base.parent_window) return;
    window_mark_dirty((window_t*)tb->base.parent_window, widget_screen_rect(&tb->base));
}

static void textbox_draw_impl(widget_t* ww) {
    textbox_t* tb = (textbox_t*)ww;
    rect_t r = widget_screen_rect(&tb->base);
    if (rect_empty(r)) return;

    uint32_t bg = COLOR_WHITE;
    uint32_t border = tb->focused ? RGB(40, 120, 240) : RGB(120, 120, 120);
    uint32_t fg = RGB(10, 10, 10);

    fill_rect(r.x, r.y, r.w, r.h, bg);
    draw_rect(r.x, r.y, r.w, r.h, border);

    int tx = r.x + 4;
    int ty = r.y + (r.h - FONT_HEIGHT) / 2;
    draw_text(tx, ty, tb->text, fg);

    if (tb->focused) {
        /* blink cursor */
        uint32_t t = timer_ticks();
        if ((t / 15u) & 1u) {
            int cx = tx + (int)tb->cursor_pos * FONT_WIDTH;
            for (int yy = 2; yy < r.h - 2; yy++) {
                put_pixel(cx, r.y + yy, fg);
            }
        }
    }
}

static int textbox_event_impl(widget_t* ww, const struct event* ev) {
    textbox_t* tb = (textbox_t*)ww;
    if (!ev) return 0;

    if (ev->type == EVENT_MOUSE_DOWN && (ev->button & 1)) {
        int inside = widget_contains_point(&tb->base, ev->x, ev->y);
        if (inside && !tb->focused) {
            tb->focused = 1;
            mark_dirty(tb);
            return 1;
        }
        if (!inside && tb->focused) {
            tb->focused = 0;
            mark_dirty(tb);
            return 1;
        }
        return inside ? 1 : 0;
    }

    if ((ev->type == EVENT_KEY_DOWN) && tb->focused) {
        char c = (char)ev->key;
        if (c == '\b') {
            if (tb->cursor_pos > 0 && tb->length > 0) {
                tb->cursor_pos--;
                for (uint16_t i = tb->cursor_pos; i < tb->length; i++) {
                    tb->text[i] = tb->text[i + 1];
                }
                tb->length--;
                mark_dirty(tb);
                return 1;
            }
            return 0;
        }

        if (c < 32 || c > 126) return 0;
        if (tb->length >= tb->max_length) return 0;
        if (tb->length + 1 >= sizeof(tb->text)) return 0;

        for (uint16_t i = tb->length + 1; i > tb->cursor_pos; i--) {
            tb->text[i] = tb->text[i - 1];
        }
        tb->text[tb->cursor_pos] = c;
        tb->cursor_pos++;
        tb->length++;
        tb->text[tb->length] = '\0';
        mark_dirty(tb);
        return 1;
    }

    return 0;
}

textbox_t* textbox_create(int x, int y, int w, int h) {
    for (int i = 0; i < TB_POOL_MAX; i++) {
        if (g_used[i]) continue;
        g_used[i] = 1;
        textbox_t* tb = &g_pool[i];
        tb->base.type = WIDGET_TEXTBOX;
        tb->base.id = i + 1;
        tb->base.x = x;
        tb->base.y = y;
        tb->base.width = w;
        tb->base.height = h;
        tb->base.visible = 1;
        tb->base.enabled = 1;
        tb->base.parent_window = NULL;
        tb->base.draw = textbox_draw_impl;
        tb->base.event_handler = textbox_event_impl;

        tb->text[0] = '\0';
        tb->length = 0;
        tb->cursor_pos = 0;
        tb->max_length = (uint16_t)(sizeof(tb->text) - 1);
        tb->focused = 0;
        return tb;
    }
    return NULL;
}

const char* textbox_get_text(const textbox_t* tb) { return tb ? tb->text : ""; }

void textbox_set_text(textbox_t* tb, const char* text) {
    if (!tb) return;
    str_copy(tb->text, sizeof(tb->text), text);
    size_t n = 0;
    while (tb->text[n]) n++;
    tb->length = (uint16_t)n;
    tb->cursor_pos = tb->length;
    mark_dirty(tb);
}
