#include "cursor.h"

#include <stdint.h>

#include "../drivers/mouse.h"
#include "color.h"
#include "graphics.h"

/* 12x20 简易箭头光标（1=前景, 2=描边, 0=透明） */
#define CURSOR_W 12
#define CURSOR_H 20

static const uint8_t cursor_shape[CURSOR_H][CURSOR_W] = {
    {2,0,0,0,0,0,0,0,0,0,0,0},
    {2,2,0,0,0,0,0,0,0,0,0,0},
    {2,1,2,0,0,0,0,0,0,0,0,0},
    {2,1,1,2,0,0,0,0,0,0,0,0},
    {2,1,1,1,2,0,0,0,0,0,0,0},
    {2,1,1,1,1,2,0,0,0,0,0,0},
    {2,1,1,1,1,1,2,0,0,0,0,0},
    {2,1,1,1,1,1,1,2,0,0,0,0},
    {2,1,1,1,1,1,1,1,2,0,0,0},
    {2,1,1,1,1,1,1,1,1,2,0,0},
    {2,1,1,1,1,1,1,1,1,1,2,0},
    {2,1,1,1,1,1,1,1,1,1,1,2},
    {2,1,1,1,1,1,1,1,2,2,2,2},
    {2,1,1,2,2,2,2,2,0,0,0,0},
    {2,1,2,0,0,0,0,0,0,0,0,0},
    {2,2,0,0,0,0,0,0,0,0,0,0},
    {2,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0},
};

static int last_x = -1;
static int last_y = -1;
static int have_bg = 0;

static uint32_t bg_buf[CURSOR_W * CURSOR_H];

static uint32_t read_pixel(int x, int y) {
    uint32_t bpp = graphics_bytes_per_pixel();
    uint8_t* fb = graphics_framebuffer();
    int pitch = graphics_pitch();
    if (!fb || bpp == 0 || pitch <= 0) return 0;
    uint32_t off = (uint32_t)y * (uint32_t)pitch + (uint32_t)x * bpp;
    if (bpp == 4) {
        return *(uint32_t*)(fb + off);
    }
    if (bpp == 2) {
        uint16_t v = *(uint16_t*)(fb + off);
        uint32_t r = (uint32_t)((v >> 11) & 0x1F) << 3;
        uint32_t g = (uint32_t)((v >> 5) & 0x3F) << 2;
        uint32_t b = (uint32_t)(v & 0x1F) << 3;
        return b | (g << 8) | (r << 16);
    }
    /* 24bpp */
    uint32_t b = fb[off + 0];
    uint32_t g = fb[off + 1];
    uint32_t r = fb[off + 2];
    return b | (g << 8) | (r << 16);
}

static void write_pixel_fb(int x, int y, uint32_t color) {
    uint32_t bpp = graphics_bytes_per_pixel();
    uint8_t* fb = graphics_framebuffer();
    int pitch = graphics_pitch();
    if (!fb || bpp == 0 || pitch <= 0) return;
    uint32_t off = (uint32_t)y * (uint32_t)pitch + (uint32_t)x * bpp;
    if (bpp == 4) {
        *(uint32_t*)(fb + off) = color;
        return;
    }
    if (bpp == 2) {
        uint32_t b = (color & 0xFFu);
        uint32_t g = (color >> 8) & 0xFFu;
        uint32_t r = (color >> 16) & 0xFFu;
        uint16_t rgb565 = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        *(uint16_t*)(fb + off) = rgb565;
        return;
    }
    if (bpp == 3) {
        fb[off + 0] = (uint8_t)(color & 0xFF);
        fb[off + 1] = (uint8_t)((color >> 8) & 0xFF);
        fb[off + 2] = (uint8_t)((color >> 16) & 0xFF);
        return;
    }
}

static void save_background(int x, int y) {
    int w = graphics_width();
    int h = graphics_height();
    for (int yy = 0; yy < CURSOR_H; yy++) {
        for (int xx = 0; xx < CURSOR_W; xx++) {
            int px = x + xx;
            int py = y + yy;
            uint32_t c = 0;
            if (px >= 0 && py >= 0 && px < w && py < h) {
                c = read_pixel(px, py);
            }
            bg_buf[yy * CURSOR_W + xx] = c;
        }
    }
    have_bg = 1;
}

static void restore_background(int x, int y) {
    if (!have_bg) return;
    int w = graphics_width();
    int h = graphics_height();
    for (int yy = 0; yy < CURSOR_H; yy++) {
        for (int xx = 0; xx < CURSOR_W; xx++) {
            int px = x + xx;
            int py = y + yy;
            if (px >= 0 && py >= 0 && px < w && py < h) {
                write_pixel_fb(px, py, bg_buf[yy * CURSOR_W + xx]);
            }
        }
    }
}

static void draw_cursor(int x, int y) {
    uint32_t fg = COLOR_WHITE;
    uint32_t outline = COLOR_BLACK;

    int w = graphics_width();
    int h = graphics_height();
    for (int yy = 0; yy < CURSOR_H; yy++) {
        for (int xx = 0; xx < CURSOR_W; xx++) {
            int px = x + xx;
            int py = y + yy;
            if (px < 0 || py < 0 || px >= w || py >= h) continue;
            uint8_t s = cursor_shape[yy][xx];
            if (s == 1) write_pixel_fb(px, py, fg);
            else if (s == 2) write_pixel_fb(px, py, outline);
        }
    }
}

void cursor_init(void) {
    last_x = -1;
    last_y = -1;
    have_bg = 0;
}

void cursor_update(void) {
    int x = mouse_get_x();
    int y = mouse_get_y();

    if (x == last_x && y == last_y) return;

    if (last_x >= 0 && last_y >= 0) {
        restore_background(last_x, last_y);
    }

    save_background(x, y);
    draw_cursor(x, y);

    last_x = x;
    last_y = y;
}
