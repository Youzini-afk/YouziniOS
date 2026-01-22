#include "window.h"

#include <stddef.h>

#include "event.h"
#include "font.h"
#include "graphics.h"
#include "widget.h"
#include "theme.h"

#define MAX_WINDOWS 16

static window_t g_pool[MAX_WINDOWS];
static uint8_t g_used[MAX_WINDOWS];
static int g_next_id = 1;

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

static void draw_text(int px, int py, const char* s, uint32_t fg, uint32_t bg, int draw_bg) {
    if (!s) return;
    int x = px;
    while (*s) {
        draw_glyph(x, py, *s++, fg, bg, draw_bg);
        x += FONT_WIDTH;
    }
}

static void clamp_window(window_t* win) {
    int sw = graphics_width();
    int sh = graphics_height();
    if (sw <= 0 || sh <= 0) return;

    if (win->width < 60) win->width = 60;
    if (win->height < 40) win->height = 40;

    if (win->x < 0) win->x = 0;
    if (win->y < 0) win->y = 0;
    if (win->x + win->width > sw) win->x = sw - win->width;
    if (win->y + win->height > sh) win->y = sh - win->height;
    if (win->x < 0) win->x = 0;
    if (win->y < 0) win->y = 0;
}

rect_t window_rect(const window_t* win) {
    if (!win) return rect_make(0, 0, 0, 0);
    return rect_make(win->x, win->y, win->width, win->height);
}

void window_content_origin(const window_t* win, int* out_x, int* out_y) {
    if (!win) return;
    const theme_t* t = theme_get();
    int bw = t->border_width;
    int th = t->title_height;
    if (out_x) *out_x = win->x + bw;
    if (out_y) *out_y = win->y + bw + th;
}

rect_t window_content_rect(const window_t* win) {
    if (!win) return rect_make(0, 0, 0, 0);
    const theme_t* t = theme_get();
    int bw = t->border_width;
    int th = t->title_height;
    return rect_make(win->x + bw, win->y + bw + th, win->width - bw * 2, win->height - (bw * 2 + th));
}

void window_mark_dirty(window_t* win, rect_t screen_rect) {
    if (!win) return;
    if (!win->dirty_valid) {
        win->dirty_rect = screen_rect;
        win->dirty_valid = 1;
        return;
    }
    win->dirty_rect = rect_union(win->dirty_rect, screen_rect);
}

int window_take_dirty(window_t* win, rect_t* out_rect) {
    if (!win || !out_rect) return 0;
    if (!win->dirty_valid) return 0;
    *out_rect = win->dirty_rect;
    win->dirty_valid = 0;
    win->dirty_rect = rect_make(0, 0, 0, 0);
    return 1;
}

static widget_t* widget_at(window_t* win, int local_x, int local_y) {
    if (!win) return NULL;
    for (int i = (int)win->widget_count - 1; i >= 0; i--) {
        widget_t* w = (widget_t*)win->widgets[i];
        if (!w || !w->visible) continue;
        if (widget_contains_point(w, local_x, local_y)) return w;
    }
    return NULL;
}

static void set_focused_widget(window_t* win, widget_t* w) {
    if (!win) return;
    widget_t* prev = (widget_t*)win->focused_widget;
    if (prev && prev != w && prev->type == WIDGET_TEXTBOX) {
        event_t blur = {.type = EVENT_MOUSE_DOWN, .x = -1, .y = -1, .button = 1};
        widget_handle_event(prev, &blur);
        window_mark_dirty(win, widget_screen_rect(prev));
    }
    win->focused_widget = w;
    window_mark_dirty(win, window_rect(win));
}

static int window_widgets_on_event(window_t* win, const struct event* ev) {
    if (!win || !ev) return 0;

    rect_t content = window_content_rect(win);
    int ox = content.x;
    int oy = content.y;
    int lx = ev->x - ox;
    int ly = ev->y - oy;

    if (ev->type == EVENT_KEY_DOWN || ev->type == EVENT_KEY_UP) {
        widget_t* fw = (widget_t*)win->focused_widget;
        if (!fw) return 0;
        int handled = widget_handle_event(fw, ev);
        if (handled) window_mark_dirty(win, widget_screen_rect(fw));
        return handled;
    }

    /* Mouse events: only handle if inside content OR capture active */
    int inside = (ev->x >= content.x && ev->y >= content.y && ev->x < (content.x + content.w) &&
                  ev->y < (content.y + content.h));

    widget_t* target = (widget_t*)win->capture_widget;
    if (!target && inside) {
        target = widget_at(win, lx, ly);
    }

    event_t local = *ev;
    local.x = lx;
    local.y = ly;

    if (ev->type == EVENT_MOUSE_MOVE) {
        if (!win->capture_widget) {
            widget_t* prev = (widget_t*)win->hovered_widget;
            if (prev != target) {
                if (prev) {
                    event_t off = local;
                    off.x = -1;
                    off.y = -1;
                    widget_handle_event(prev, &off);
                    window_mark_dirty(win, widget_screen_rect(prev));
                }
                win->hovered_widget = target;
            }
        }
    }

    if (ev->type == EVENT_MOUSE_DOWN && (ev->button & 1)) {
        if (target && target->type == WIDGET_TEXTBOX) {
            set_focused_widget(win, target);
        } else if (inside) {
            set_focused_widget(win, NULL);
        }
        win->capture_widget = target;
    }

    int handled = 0;
    if (target) {
        handled = widget_handle_event(target, &local);
        if (handled) window_mark_dirty(win, widget_screen_rect(target));
    }

    if (ev->type == EVENT_MOUSE_UP && (ev->button & 1)) {
        win->capture_widget = NULL;
    }

    return handled;
}

window_t* window_create(int x, int y, int w, int h, const char* title) {
    for (int i = 0; i < MAX_WINDOWS; i++) {
        if (g_used[i]) continue;
        g_used[i] = 1;

        window_t* win = &g_pool[i];
        win->id = g_next_id++;
        win->x = x;
        win->y = y;
        win->width = w;
        win->height = h;
        win->flags = WINDOW_VISIBLE | WINDOW_DRAGGABLE | WINDOW_CLOSABLE;
        win->is_focused = 0;
        str_copy(win->title, sizeof(win->title), title);
        win->content[0] = '\0';
        win->content_len = 0;
        win->widget_count = 0;
        win->focused_widget = NULL;
        win->capture_widget = NULL;
        win->hovered_widget = NULL;
        win->dirty_valid = 0;
        win->dirty_rect = rect_make(0, 0, 0, 0);
        win->on_event = window_widgets_on_event;
        clamp_window(win);
        return win;
    }
    return NULL;
}

void window_destroy(window_t* win) {
    if (!win) return;
    for (int i = 0; i < MAX_WINDOWS; i++) {
        if (&g_pool[i] != win) continue;
        g_used[i] = 0;
        return;
    }
}

int window_add_widget(window_t* win, struct widget* w) {
    if (!win || !w) return 0;
    if (win->widget_count >= (uint8_t)(sizeof(win->widgets) / sizeof(win->widgets[0]))) return 0;
    win->widgets[win->widget_count++] = w;
    ((widget_t*)w)->parent_window = win;
    window_mark_dirty(win, window_rect(win));
    return 1;
}

int window_remove_widget(window_t* win, struct widget* w) {
    if (!win || !w) return 0;
    int idx = -1;
    for (int i = 0; i < (int)win->widget_count; i++) {
        if (win->widgets[i] == w) {
            idx = i;
            break;
        }
    }
    if (idx < 0) return 0;
    for (int i = idx; i < (int)win->widget_count - 1; i++) {
        win->widgets[i] = win->widgets[i + 1];
    }
    win->widget_count--;
    if (win->focused_widget == w) win->focused_widget = NULL;
    if (win->capture_widget == w) win->capture_widget = NULL;
    if (win->hovered_widget == w) win->hovered_widget = NULL;
    window_mark_dirty(win, window_rect(win));
    return 1;
}

void window_move(window_t* win, int x, int y) {
    if (!win) return;
    win->x = x;
    win->y = y;
    window_mark_dirty(win, window_rect(win));
    clamp_window(win);
}

void window_set_focus(window_t* win, int focused) {
    if (!win) return;
    win->is_focused = focused ? 1 : 0;
    window_mark_dirty(win, window_rect(win));
}

int window_contains(const window_t* win, int x, int y) {
    if (!win) return 0;
    if ((win->flags & WINDOW_VISIBLE) == 0) return 0;
    return x >= win->x && y >= win->y && x < (win->x + win->width) && y < (win->y + win->height);
}

int window_titlebar_contains(const window_t* win, int x, int y) {
    if (!window_contains(win, x, y)) return 0;
    const theme_t* t = theme_get();
    int th = t->title_height;
    int bw = t->border_width;
    return y >= (win->y + bw) && y < (win->y + bw + th);
}

int window_close_contains(const window_t* win, int x, int y) {
    if (!window_titlebar_contains(win, x, y)) return 0;
    if ((win->flags & WINDOW_CLOSABLE) == 0) return 0;
    const theme_t* t = theme_get();
    int bw = t->border_width;
    int th = t->title_height;
    int sz = t->close_size;

    int btn_x1 = win->x + win->width - bw - 4;
    int btn_x0 = btn_x1 - sz;
    int btn_y0 = win->y + bw + (th - sz) / 2;
    int btn_y1 = btn_y0 + sz;
    return x >= btn_x0 && x < btn_x1 && y >= btn_y0 && y < btn_y1;
}

void window_draw(const window_t* win) {
    if (!win) return;
    if ((win->flags & WINDOW_VISIBLE) == 0) return;

    const theme_t* t = theme_get();
    int bw = t->border_width;
    int th = t->title_height;

    int x = win->x;
    int y = win->y;
    int w = win->width;
    int h = win->height;

    fill_rect(x, y, w, h, t->border);
    fill_rect(x + bw, y + bw, w - bw * 2, h - bw * 2, t->window_bg);

    uint32_t title_bg = win->is_focused ? t->title_active : t->title_inactive;
    fill_rect(x + bw, y + bw, w - bw * 2, th, title_bg);

    int text_x = x + bw + 6;
    int text_y = y + bw + (th - FONT_HEIGHT) / 2;
    draw_text(text_x, text_y, win->title, t->title_text, title_bg, 0);

    if (win->flags & WINDOW_CLOSABLE) {
        int sz = t->close_size;
        int btn_x1 = x + w - bw - 4;
        int btn_x0 = btn_x1 - sz;
        int btn_y0 = y + bw + (th - sz) / 2;
        fill_rect(btn_x0, btn_y0, sz, sz, t->close_bg);

        int cx = btn_x0 + (sz - FONT_WIDTH) / 2;
        int cy = btn_y0 + (sz - FONT_HEIGHT) / 2;
        draw_glyph(cx, cy, 'X', t->close_fg, t->close_bg, 0);
    }

    /* content area (single line) */
    int cx0 = x + bw + 6;
    int cy0 = y + bw + th + 8;
    int max_chars = (w - bw * 2 - 12) / FONT_WIDTH;
    if (max_chars > 0 && win->content[0]) {
        char tmp[64];
        int n = 0;
        while (n < max_chars && n + 1 < (int)sizeof(tmp) && win->content[n]) {
            tmp[n] = win->content[n];
            n++;
        }
        tmp[n] = '\0';
        draw_text(cx0, cy0, tmp, t->title_text, t->window_bg, 0);
    }

    /* widgets */
    rect_t content = window_content_rect(win);
    graphics_set_clip(content.x, content.y, content.w, content.h);
    for (int i = 0; i < (int)win->widget_count; i++) {
        widget_draw((widget_t*)win->widgets[i]);
    }
    graphics_reset_clip();
}
