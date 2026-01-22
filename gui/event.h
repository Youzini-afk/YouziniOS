#pragma once

#include <stdint.h>

#include "window.h"

typedef enum {
    EVENT_NONE = 0,
    EVENT_KEY_DOWN,
    EVENT_KEY_UP,
    EVENT_MOUSE_MOVE,
    EVENT_MOUSE_DOWN,
    EVENT_MOUSE_UP,
    EVENT_MOUSE_CLICK,
    EVENT_WINDOW_CLOSE,
    EVENT_WINDOW_FOCUS,
    EVENT_WINDOW_BLUR,
} event_type_t;

typedef struct event {
    event_type_t type;
    window_t* window;
    uint16_t key;
    int x;
    int y;
    uint8_t button;  /* bit mask: 1=L, 2=R, 4=M */
    uint8_t buttons; /* current button state */
} event_t;

void event_init(void);
int event_push(const event_t* ev);
int event_poll(event_t* out);
int event_peek(event_t* out);
int event_queue_empty(void);

/* 由主循环定期调用：从驱动缓冲区采样并转换为事件 */
void event_pump_devices(void);
