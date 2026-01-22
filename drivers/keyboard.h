#pragma once

void keyboard_init(void);
int keyboard_getchar(void);

typedef enum {
    KBD_EVENT_NONE = 0,
    KBD_EVENT_DOWN = 1,
    KBD_EVENT_UP = 2,
} kbd_event_type_t;

typedef struct {
    kbd_event_type_t type;
    char ch;
} kbd_event_t;

int keyboard_poll_event(kbd_event_t* out);
