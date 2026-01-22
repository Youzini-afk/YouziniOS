#pragma once

#include <stdint.h>

#include "rect.h"

struct event;
struct widget;

typedef struct window {
    int id;
    int x, y;
    int width, height;
    char title[32];
    char content[128];
    uint16_t content_len;

    /* UI widgets (stage4c) */
    struct widget* widgets[32];
    uint8_t widget_count;
    struct widget* focused_widget;
    struct widget* capture_widget;
    struct widget* hovered_widget;

    rect_t dirty_rect;
    uint8_t dirty_valid;

    uint32_t flags;
    int is_focused;
    int (*on_event)(struct window* win, const struct event* ev);
} window_t;

enum {
    WINDOW_VISIBLE = 1u << 0,
    WINDOW_DRAGGABLE = 1u << 1,
    WINDOW_CLOSABLE = 1u << 2,
};

window_t* window_create(int x, int y, int w, int h, const char* title);
void window_destroy(window_t* win);

void window_move(window_t* win, int x, int y);
void window_set_focus(window_t* win, int focused);

void window_draw(const window_t* win);

int window_contains(const window_t* win, int x, int y);
int window_titlebar_contains(const window_t* win, int x, int y);
int window_close_contains(const window_t* win, int x, int y);

/* 包含边框在内的窗口矩形 */
rect_t window_rect(const window_t* win);

/* 内容区（不含边框/标题栏）的屏幕矩形 */
rect_t window_content_rect(const window_t* win);
void window_content_origin(const window_t* win, int* out_x, int* out_y);

int window_add_widget(window_t* win, struct widget* w);
int window_remove_widget(window_t* win, struct widget* w);

void window_mark_dirty(window_t* win, rect_t screen_rect);
int window_take_dirty(window_t* win, rect_t* out_rect);
