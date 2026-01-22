#pragma once

#include <stdint.h>

#include "rect.h"

struct event;
struct window;

typedef enum {
    WIDGET_BUTTON = 1,
    WIDGET_LABEL = 2,
    WIDGET_TEXTBOX = 3,
    WIDGET_CHECKBOX = 4,
} widget_type_t;

typedef struct widget widget_t;

typedef void (*widget_draw_fn)(widget_t* w);
typedef int (*widget_event_fn)(widget_t* w, const struct event* ev);

struct widget {
    widget_type_t type;
    int id;
    int x, y, width, height; /* relative to window content area */
    uint8_t visible;
    uint8_t enabled;
    struct window* parent_window;

    widget_draw_fn draw;
    widget_event_fn event_handler;
};

widget_t* widget_create(widget_type_t type, int x, int y, int w, int h);
void widget_destroy(widget_t* w);

void widget_draw(widget_t* w);
int widget_handle_event(widget_t* w, const struct event* ev);

rect_t widget_screen_rect(const widget_t* w);
int widget_contains_point(const widget_t* w, int local_x, int local_y);

