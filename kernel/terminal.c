#include "terminal.h"

#define VGA_ADDRESS 0xB8000u
#define VGA_WIDTH 80
#define VGA_HEIGHT 25

static volatile uint16_t* vga_buffer = (volatile uint16_t*)VGA_ADDRESS;
static int cursor_x = 0;
static int cursor_y = 0;
static uint8_t current_color = (uint8_t)(COLOR_WHITE | (COLOR_BLACK << 4));

static uint8_t make_color(VgaColor fg, VgaColor bg) { return (uint8_t)(fg | (bg << 4)); }

static uint16_t make_vga_entry(char c, uint8_t color) { return (uint16_t)c | ((uint16_t)color << 8); }

static void scroll_screen(void) {
    for (int y = 0; y < VGA_HEIGHT - 1; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            int from = (y + 1) * VGA_WIDTH + x;
            int to = y * VGA_WIDTH + x;
            vga_buffer[to] = vga_buffer[from];
        }
    }

    int last_row = (VGA_HEIGHT - 1) * VGA_WIDTH;
    for (int x = 0; x < VGA_WIDTH; x++) {
        vga_buffer[last_row + x] = make_vga_entry(' ', current_color);
    }

    cursor_y = VGA_HEIGHT - 1;
}

static void clear_screen(void) {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i] = make_vga_entry(' ', current_color);
    }
    cursor_x = 0;
    cursor_y = 0;
}

void terminal_initialize(void) {
    terminal_set_color(COLOR_WHITE, COLOR_BLACK);
    clear_screen();
}

void terminal_set_color(VgaColor fg, VgaColor bg) { current_color = make_color(fg, bg); }

void terminal_clear(void) { clear_screen(); }

void terminal_putchar(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\r') {
        cursor_x = 0;
    } else if (c == '\t') {
        cursor_x = (cursor_x + 4) & ~3;
    } else if (c == '\b') {
        if (cursor_x > 0) {
            cursor_x--;
            int offset = cursor_y * VGA_WIDTH + cursor_x;
            vga_buffer[offset] = make_vga_entry(' ', current_color);
        }
    } else {
        int offset = cursor_y * VGA_WIDTH + cursor_x;
        vga_buffer[offset] = make_vga_entry(c, current_color);
        cursor_x++;
    }

    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
    }

    if (cursor_y >= VGA_HEIGHT) {
        scroll_screen();
    }
}

void terminal_write(const char* str) {
    while (*str) {
        terminal_putchar(*str++);
    }
}

void terminal_writeln(const char* str) {
    terminal_write(str);
    terminal_putchar('\n');
}

void terminal_write_colored(const char* str, VgaColor fg, VgaColor bg) {
    uint8_t old = current_color;
    terminal_set_color(fg, bg);
    terminal_write(str);
    current_color = old;
}

void terminal_write_hex(uint32_t value) {
    terminal_write("0x");
    for (int i = 7; i >= 0; i--) {
        uint8_t nibble = (uint8_t)((value >> (i * 4)) & 0xF);
        char c = (nibble < 10) ? (char)('0' + nibble) : (char)('A' + (nibble - 10));
        terminal_putchar(c);
    }
}
