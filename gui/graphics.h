#pragma once

#include <stdint.h>

typedef struct __attribute__((packed)) {
    uint32_t framebuffer;
    uint16_t pitch;
    uint16_t width;
    uint16_t height;
    uint8_t bpp;
    uint8_t reserved[5];
} vbe_info_t;

void graphics_init(void);
int graphics_width(void);
int graphics_height(void);
int graphics_pitch(void);
int graphics_bpp(void);
uint8_t* graphics_framebuffer(void);
uint32_t graphics_bytes_per_pixel(void);
void graphics_use_backbuffer(int enable);
int graphics_backbuffer_enabled(void);
void graphics_present(void);
void graphics_present_rect(int x, int y, int w, int h);
void graphics_set_clip(int x, int y, int w, int h);
void graphics_reset_clip(void);
void put_pixel(int x, int y, uint32_t color);
void fill_screen(uint32_t color);
void draw_rect(int x, int y, int w, int h, uint32_t color);
void fill_rect(int x, int y, int w, int h, uint32_t color);
void draw_line(int x0, int y0, int x1, int y1, uint32_t color);
void draw_circle(int cx, int cy, int r, uint32_t color);
