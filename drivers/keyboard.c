#include "keyboard.h"

#include <stdint.h>

#include "../kernel/isr.h"
#include "../kernel/pic.h"
#include "../kernel/ports.h"

#define KEYBOARD_DATA_PORT 0x60

static volatile char key_buffer[128];
static volatile uint8_t key_head = 0;
static volatile uint8_t key_tail = 0;

static volatile kbd_event_t evt_buffer[128];
static volatile uint8_t evt_head = 0;
static volatile uint8_t evt_tail = 0;

static int shift_down = 0;

static const char scancode_map[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', '\t',
    'q','w','e','r','t','y','u','i','o','p','[',']','\n', 0,
    'a','s','d','f','g','h','j','k','l',';','\'','`', 0, '\\',
    'z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' ',
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

static char apply_shift(char c) {
    if (!shift_down) return c;

    if (c >= 'a' && c <= 'z') return (char)(c - 32);

    switch (c) {
        case '1': return '!';
        case '2': return '@';
        case '3': return '#';
        case '4': return '$';
        case '5': return '%';
        case '6': return '^';
        case '7': return '&';
        case '8': return '*';
        case '9': return '(';
        case '0': return ')';
        case '-': return '_';
        case '=': return '+';
        case '[': return '{';
        case ']': return '}';
        case '\\': return '|';
        case ';': return ':';
        case '\'': return '"';
        case '`': return '~';
        case ',': return '<';
        case '.': return '>';
        case '/': return '?';
        default: return c;
    }
}

static void push_char(char c) {
    uint8_t next = (uint8_t)(key_head + 1);
    if (next == key_tail) {
        return;
    }
    key_buffer[key_head] = c;
    key_head = next;
}

static void push_evt(kbd_event_type_t type, char c) {
    uint8_t next = (uint8_t)(evt_head + 1);
    if (next == evt_tail) return;
    evt_buffer[evt_head].type = type;
    evt_buffer[evt_head].ch = c;
    evt_head = next;
}

static void keyboard_irq_handler(registers_t* regs) {
    (void)regs;
    uint8_t sc = inb(KEYBOARD_DATA_PORT);

    if (sc == 0x2A || sc == 0x36) {
        shift_down = 1;
        return;
    }
    if (sc == 0xAA || sc == 0xB6) {
        shift_down = 0;
        return;
    }

    if (sc & 0x80) {
        uint8_t code = (uint8_t)(sc & 0x7F);
        char up = scancode_map[code];
        if (!up) return;
        up = apply_shift(up);
        push_evt(KBD_EVENT_UP, up);
        return;
    }

    char c = scancode_map[sc];
    if (!c) return;

    c = apply_shift(c);
    push_char(c);
    push_evt(KBD_EVENT_DOWN, c);
}

void keyboard_init(void) {
    isr_register_interrupt_handler(33, keyboard_irq_handler);
    pic_clear_mask(1);
}

int keyboard_getchar(void) {
    if (key_head == key_tail) return -1;
    char c = key_buffer[key_tail];
    key_tail = (uint8_t)(key_tail + 1);
    return (int)c;
}

int keyboard_poll_event(kbd_event_t* out) {
    if (!out) return 0;
    if (evt_head == evt_tail) return 0;
    *out = evt_buffer[evt_tail];
    evt_tail = (uint8_t)(evt_tail + 1);
    return 1;
}
