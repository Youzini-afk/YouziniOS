#include "widget.h"

#include <stddef.h>

#include "graphics.h"
#include "theme.h"
#include "window.h"

#define WIDGET_POOL_MAX 64

static widget_t g_pool[WIDGET_POOL_MAX];
static uint8_t g_used[WIDGET_POOL_MAX];
static int g_next_id = 1;

static void widget_init(widget_t* w, widget_type_t type, int x, int y, int ww, int hh) {
    w->type = type;
    w->id = g_next_id++;
    w->x = x;
    w->y = y;
    w->width = ww;
    w->height = hh;
    w->visible = 1;
    w->enabled = 1;
    w->parent_window = NULL;
    w->draw = NULL;
    w->event_handler = NULL;
}

widget_t* widget_create(widget_type_t type, int x, int y, int w, int h) {
    for (int i = 0; i < WIDGET_POOL_MAX; i++) {
        if (g_used[i]) continue;
        g_used[i] = 1;
        widget_init(&g_pool[i], type, x, y, w, h);
        return &g_pool[i];
    }
    return NULL;
}

void widget_destroy(widget_t* w) {
    if (!w) return;
    for (int i = 0; i < WIDGET_POOL_MAX; i++) {
        if (&g_pool[i] != w) continue;
        g_used[i] = 0;
        return;
    }
}

void widget_draw(widget_t* w) {
    if (!w) return;
    if (!w->visible) return;
    if (w->draw) w->draw(w);
}

int widget_handle_event(widget_t* w, const struct event* ev) {
    if (!w || !ev) return 0;
    if (!w->visible || !w->enabled) return 0;
    if (!w->event_handler) return 0;
    return w->event_handler(w, ev);
}

rect_t widget_screen_rect(const widget_t* w) {
    if (!w || !w->parent_window) return rect_make(0, 0, 0, 0);
    int ox = 0, oy = 0;
    window_content_origin((const window_t*)w->parent_window, &ox, &oy);
    rect_t r = rect_make(ox + w->x, oy + w->y, w->width, w->height);
    return rect_clamp_to_screen(r, graphics_width(), graphics_height());
}

int widget_contains_point(const widget_t* w, int local_x, int local_y) {
    if (!w) return 0;
    return local_x >= w->x && local_y >= w->y && local_x < (w->x + w->width) && local_y < (w->y + w->height);
}

