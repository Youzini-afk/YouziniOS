#include "event.h"

#include <stddef.h>

#include "../drivers/keyboard.h"
#include "../drivers/mouse.h"

#define EVENT_Q_SIZE 256

static volatile uint16_t q_head = 0;
static volatile uint16_t q_tail = 0;
static event_t q_buf[EVENT_Q_SIZE];

void event_init(void) {
    q_head = 0;
    q_tail = 0;
}

int event_queue_empty(void) { return q_head == q_tail; }

int event_push(const event_t* ev) {
    if (!ev) return 0;

    /* 高频事件合并：连续 mouse move 只保留最后一个 */
    if (ev->type == EVENT_MOUSE_MOVE && q_head != q_tail) {
        uint16_t prev = q_head == 0 ? (uint16_t)(EVENT_Q_SIZE - 1) : (uint16_t)(q_head - 1u);
        if (q_buf[prev].type == EVENT_MOUSE_MOVE) {
            q_buf[prev].x = ev->x;
            q_buf[prev].y = ev->y;
            q_buf[prev].buttons = ev->buttons;
            return 1;
        }
    }

    uint16_t next = (uint16_t)(q_head + 1u);
    if (next >= EVENT_Q_SIZE) next = 0;
    if (next == q_tail) {
        return 0; /* full */
    }
    q_buf[q_head] = *ev;
    q_head = next;
    return 1;
}

int event_peek(event_t* out) {
    if (!out) return 0;
    if (q_head == q_tail) {
        return 0;
    }
    *out = q_buf[q_tail];
    return 1;
}

int event_poll(event_t* out) {
    if (!out) return 0;
    if (q_head == q_tail) {
        return 0;
    }
    *out = q_buf[q_tail];
    uint16_t next = (uint16_t)(q_tail + 1u);
    if (next >= EVENT_Q_SIZE) next = 0;
    q_tail = next;
    return 1;
}

void event_pump_devices(void) {
    /* Keyboard */
    kbd_event_t ke;
    while (keyboard_poll_event(&ke)) {
        event_t ev = {
            .type = ke.type == KBD_EVENT_UP ? EVENT_KEY_UP : EVENT_KEY_DOWN,
            .window = 0,
            .key = (uint16_t)(uint8_t)ke.ch,
        };
        event_push(&ev);
    }

    /* Mouse (sample state and diff) */
    static int last_x = -1;
    static int last_y = -1;
    static uint8_t last_buttons = 0;

    int x = mouse_get_x();
    int y = mouse_get_y();
    uint8_t buttons = mouse_get_buttons();

    if (last_x < 0 || last_y < 0) {
        last_x = x;
        last_y = y;
        last_buttons = buttons;
        return;
    }

    if (x != last_x || y != last_y) {
        event_t mv = {.type = EVENT_MOUSE_MOVE, .x = x, .y = y, .buttons = buttons};
        event_push(&mv);
        last_x = x;
        last_y = y;
    }

    uint8_t changed = (uint8_t)(buttons ^ last_buttons);
    if (changed) {
        uint8_t masks[3] = {1, 2, 4};
        for (int i = 0; i < 3; i++) {
            uint8_t m = masks[i];
            if ((changed & m) == 0) continue;

            if (buttons & m) {
                event_t dn = {.type = EVENT_MOUSE_DOWN, .x = x, .y = y, .button = m, .buttons = buttons};
                event_push(&dn);
            } else {
                event_t up = {.type = EVENT_MOUSE_UP, .x = x, .y = y, .button = m, .buttons = buttons};
                event_push(&up);
                event_t click = up;
                click.type = EVENT_MOUSE_CLICK;
                event_push(&click);
            }
        }
        last_buttons = buttons;
    }
}
