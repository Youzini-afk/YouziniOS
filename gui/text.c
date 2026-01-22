#include "text.h"

#include <stddef.h>

#include "font.h"
#include "graphics.h"

static int cols;
static int rows;
static int cursor_col;
static int cursor_row;
static uint32_t fg_color = 0x00FFFFFF;
static uint32_t bg_color = 0x00000000;

static void draw_char_at(int px, int py, char c, uint32_t fg, uint32_t bg) {
    for (int y = 0; y < FONT_HEIGHT; y++) {
        uint8_t bits = font_row_bits(c, y);
        for (int x = 0; x < FONT_WIDTH; x++) {
            uint8_t mask = (uint8_t)(0x80u >> x);
            put_pixel(px + x, py + y, (bits & mask) ? fg : bg);
        }
    }
}

static void scroll_if_needed(void) {
    if (cursor_row < rows) return;

    uint8_t* fb = graphics_framebuffer();
    uint32_t bpp = graphics_bytes_per_pixel();
    int pitch = graphics_pitch();
    int height = graphics_height();

    if (!fb || bpp == 0 || pitch <= 0 || height <= 0) {
        cursor_row = rows - 1;
        return;
    }

    int scroll_px = FONT_HEIGHT;
    int move_rows = height - scroll_px;
    if (move_rows <= 0) {
        cursor_row = rows - 1;
        return;
    }

    size_t move_bytes = (size_t)move_rows * (size_t)pitch;
    uint8_t* dst = fb;
    uint8_t* src = fb + (size_t)scroll_px * (size_t)pitch;

    /* memmove(dst, src, move_bytes) - 由于 dst < src，正向拷贝即可 */
    for (size_t i = 0; i < move_bytes; i++) {
        dst[i] = src[i];
    }

    /* 清空最后 FONT_HEIGHT 行 */
    for (int y = move_rows; y < height; y++) {
        for (int x = 0; x < graphics_width(); x++) {
            put_pixel(x, y, bg_color);
        }
    }

    cursor_row = rows - 1;
}

void text_init(void) {
    int w = graphics_width();
    int h = graphics_height();

    cols = (w > 0) ? (w / FONT_WIDTH) : 0;
    rows = (h > 0) ? (h / FONT_HEIGHT) : 0;

    cursor_col = 0;
    cursor_row = 0;

    text_set_color(fg_color, bg_color);
    text_clear();
}

void text_set_color(uint32_t fg, uint32_t bg) {
    fg_color = fg;
    bg_color = bg;
}

void text_clear(void) {
    fill_screen(bg_color);
    cursor_col = 0;
    cursor_row = 0;
}

void text_putchar(char c) {
    if (cols <= 0 || rows <= 0) return;

    if (c == '\r') return;

    if (c == '\n') {
        cursor_col = 0;
        cursor_row++;
        scroll_if_needed();
        return;
    }

    if (c == '\t') {
        int next = (cursor_col + 4) & ~3;
        while (cursor_col < next) {
            text_putchar(' ');
        }
        return;
    }

    if (c == '\b') {
        if (cursor_col > 0) {
            cursor_col--;
            int px = cursor_col * FONT_WIDTH;
            int py = cursor_row * FONT_HEIGHT;
            draw_char_at(px, py, ' ', fg_color, bg_color);
        }
        return;
    }

    int px = cursor_col * FONT_WIDTH;
    int py = cursor_row * FONT_HEIGHT;
    draw_char_at(px, py, c, fg_color, bg_color);

    cursor_col++;
    if (cursor_col >= cols) {
        cursor_col = 0;
        cursor_row++;
        scroll_if_needed();
    }
}

void text_print(const char* s) {
    if (!s) return;
    while (*s) {
        text_putchar(*s++);
    }
}

void text_println(const char* s) {
    text_print(s);
    text_putchar('\n');
}

