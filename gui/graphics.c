#include "graphics.h"

#include <stddef.h>

#include "color.h"

static vbe_info_t g_vbe;
static volatile uint8_t* g_fb;
static int g_use_backbuf = 0;
static int g_clip_enabled = 0;
static int g_clip_x0 = 0;
static int g_clip_y0 = 0;
static int g_clip_x1 = 0;
static int g_clip_y1 = 0;

/*
 * Backbuffer memory placement:
 * - Do NOT put a multi-megabyte buffer in .bss, otherwise it will overlap the
 *   real-mode scratch areas used by the loader (0x70000 VBE info, 0x71000 font).
 * - Use a fixed physical address well above those regions.
 */
#define BACKBUF_ADDR (0x200000u)
#define BACKBUF_MAX (4u * 1024u * 1024u)
static uint8_t* const g_backbuf = (uint8_t*)(uintptr_t)BACKBUF_ADDR;

#define VBE_INFO_ADDR ((const vbe_info_t*)0x70000u)

uint32_t graphics_bytes_per_pixel(void) {
    if (g_vbe.bpp == 0) return 0;
    return (uint32_t)((g_vbe.bpp + 7) / 8);
}

static size_t frame_bytes(void) {
    if (g_vbe.width == 0 || g_vbe.height == 0 || g_vbe.pitch == 0) return 0;
    return (size_t)g_vbe.pitch * (size_t)g_vbe.height;
}

void graphics_init(void) {
    g_vbe = *VBE_INFO_ADDR;
    g_fb = (volatile uint8_t*)(uintptr_t)g_vbe.framebuffer;
    g_use_backbuf = 0;
    g_clip_enabled = 0;

    /* 如果 VBE 信息无效，避免写到 0 */
    if (g_vbe.framebuffer == 0 || g_vbe.width == 0 || g_vbe.height == 0 || g_vbe.pitch == 0) {
        g_vbe.width = 0;
        g_vbe.height = 0;
        return;
    }

    fill_screen(COLOR_DARK_GREY);
}

int graphics_width(void) { return (int)g_vbe.width; }

int graphics_height(void) { return (int)g_vbe.height; }

int graphics_pitch(void) { return (int)g_vbe.pitch; }

int graphics_bpp(void) { return (int)g_vbe.bpp; }

uint8_t* graphics_framebuffer(void) { return (uint8_t*)(uintptr_t)g_vbe.framebuffer; }

void graphics_use_backbuffer(int enable) {
    if (!enable) {
        g_use_backbuf = 0;
        return;
    }

    size_t need = frame_bytes();
    if (need == 0 || need > (size_t)BACKBUF_MAX) {
        g_use_backbuf = 0;
        return;
    }

    g_use_backbuf = 1;
}

int graphics_backbuffer_enabled(void) { return g_use_backbuf; }

void graphics_present(void) {
    if (!g_use_backbuf) return;

    graphics_present_rect(0, 0, (int)g_vbe.width, (int)g_vbe.height);
}

void graphics_present_rect(int x, int y, int w, int h) {
    if (!g_use_backbuf) return;
    if (g_vbe.width == 0 || g_vbe.height == 0) return;
    if (w <= 0 || h <= 0) return;

    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w;
    int y1 = y + h;
    if (x1 > (int)g_vbe.width) x1 = (int)g_vbe.width;
    if (y1 > (int)g_vbe.height) y1 = (int)g_vbe.height;
    if (x1 <= x0 || y1 <= y0) return;

    uint32_t bpp = graphics_bytes_per_pixel();
    if (bpp == 0) return;

    size_t row_bytes = (size_t)(x1 - x0) * (size_t)bpp;
    for (int yy = y0; yy < y1; yy++) {
        size_t off = (size_t)yy * (size_t)g_vbe.pitch + (size_t)x0 * (size_t)bpp;
        volatile uint8_t* dst = g_fb + off;
        const uint8_t* src = g_backbuf + off;

        size_t dwords = row_bytes / 4u;
        volatile uint32_t* d32 = (volatile uint32_t*)dst;
        const uint32_t* s32 = (const uint32_t*)src;
        for (size_t i = 0; i < dwords; i++) d32[i] = s32[i];
        for (size_t i = dwords * 4u; i < row_bytes; i++) dst[i] = src[i];
    }
}

void graphics_set_clip(int x, int y, int w, int h) {
    if (g_vbe.width == 0 || g_vbe.height == 0) return;
    if (w <= 0 || h <= 0) {
        g_clip_enabled = 0;
        return;
    }

    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w;
    int y1 = y + h;
    if (x1 > (int)g_vbe.width) x1 = (int)g_vbe.width;
    if (y1 > (int)g_vbe.height) y1 = (int)g_vbe.height;
    if (x1 <= x0 || y1 <= y0) {
        g_clip_enabled = 0;
        return;
    }

    g_clip_enabled = 1;
    g_clip_x0 = x0;
    g_clip_y0 = y0;
    g_clip_x1 = x1;
    g_clip_y1 = y1;
}

void graphics_reset_clip(void) { g_clip_enabled = 0; }

void put_pixel(int x, int y, uint32_t color) {
    if (g_vbe.width == 0 || g_vbe.height == 0) return;
    if (x < 0 || y < 0) return;
    if ((uint16_t)x >= g_vbe.width || (uint16_t)y >= g_vbe.height) return;
    if (g_clip_enabled) {
        if (x < g_clip_x0 || x >= g_clip_x1 || y < g_clip_y0 || y >= g_clip_y1) return;
    }

    uint32_t bpp_bytes = graphics_bytes_per_pixel();
    if (bpp_bytes == 0) return;
    uint32_t offset = (uint32_t)y * (uint32_t)g_vbe.pitch + (uint32_t)x * bpp_bytes;

    if (g_use_backbuf) {
        uint8_t* buf = g_backbuf;
        if (bpp_bytes == 4) {
            *(uint32_t*)(buf + offset) = color;
            return;
        }
        if (bpp_bytes == 2) {
            uint32_t b = (color & 0xFFu);
            uint32_t g = (color >> 8) & 0xFFu;
            uint32_t r = (color >> 16) & 0xFFu;
            uint16_t rgb565 = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
            *(uint16_t*)(buf + offset) = rgb565;
            return;
        }
        if (bpp_bytes == 3) {
            buf[offset + 0] = (uint8_t)(color & 0xFF);
            buf[offset + 1] = (uint8_t)((color >> 8) & 0xFF);
            buf[offset + 2] = (uint8_t)((color >> 16) & 0xFF);
            return;
        }
        return;
    }

    if (bpp_bytes == 4) {
        *(volatile uint32_t*)(g_fb + offset) = color;
        return;
    }

    /* 16bpp (RGB565) */
    if (bpp_bytes == 2) {
        uint32_t b = (color & 0xFFu);
        uint32_t g = (color >> 8) & 0xFFu;
        uint32_t r = (color >> 16) & 0xFFu;
        uint16_t rgb565 = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        *(volatile uint16_t*)(g_fb + offset) = rgb565;
        return;
    }

    /* 24bpp：写 B, G, R */
    if (bpp_bytes == 3) {
        g_fb[offset + 0] = (uint8_t)(color & 0xFF);
        g_fb[offset + 1] = (uint8_t)((color >> 8) & 0xFF);
        g_fb[offset + 2] = (uint8_t)((color >> 16) & 0xFF);
        return;
    }
}

void fill_screen(uint32_t color) { fill_rect(0, 0, (int)g_vbe.width, (int)g_vbe.height, color); }

void draw_rect(int x, int y, int w, int h, uint32_t color) {
    draw_line(x, y, x + w - 1, y, color);
    draw_line(x, y, x, y + h - 1, color);
    draw_line(x + w - 1, y, x + w - 1, y + h - 1, color);
    draw_line(x, y + h - 1, x + w - 1, y + h - 1, color);
}

void fill_rect(int x, int y, int w, int h, uint32_t color) {
    if (g_vbe.width == 0 || g_vbe.height == 0) return;
    if (w <= 0 || h <= 0) return;

    uint32_t bpp_bytes = graphics_bytes_per_pixel();
    if (bpp_bytes == 0) return;

    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w;
    int y1 = y + h;
    if (x1 > (int)g_vbe.width) x1 = (int)g_vbe.width;
    if (y1 > (int)g_vbe.height) y1 = (int)g_vbe.height;

    if (g_clip_enabled) {
        if (x0 < g_clip_x0) x0 = g_clip_x0;
        if (y0 < g_clip_y0) y0 = g_clip_y0;
        if (x1 > g_clip_x1) x1 = g_clip_x1;
        if (y1 > g_clip_y1) y1 = g_clip_y1;
    }
    if (x1 <= x0 || y1 <= y0) return;

    if (g_use_backbuf) {
        uint8_t* buf = g_backbuf;
        uint16_t c16 = 0;
        if (bpp_bytes == 2) {
            uint32_t b = (color & 0xFFu);
            uint32_t g = (color >> 8) & 0xFFu;
            uint32_t r = (color >> 16) & 0xFFu;
            c16 = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        }
        for (int yy = y0; yy < y1; yy++) {
            uint32_t row = (uint32_t)yy * (uint32_t)g_vbe.pitch;
            for (int xx = x0; xx < x1; xx++) {
                uint32_t off = row + (uint32_t)xx * bpp_bytes;
                if (bpp_bytes == 4) {
                    *(uint32_t*)(buf + off) = color;
                } else if (bpp_bytes == 2) {
                    *(uint16_t*)(buf + off) = c16;
                } else if (bpp_bytes == 3) {
                    buf[off + 0] = (uint8_t)(color & 0xFF);
                    buf[off + 1] = (uint8_t)((color >> 8) & 0xFF);
                    buf[off + 2] = (uint8_t)((color >> 16) & 0xFF);
                }
            }
        }
        return;
    }

    uint16_t c16 = 0;
    if (bpp_bytes == 2) {
        uint32_t b = (color & 0xFFu);
        uint32_t g = (color >> 8) & 0xFFu;
        uint32_t r = (color >> 16) & 0xFFu;
        c16 = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
    }

    for (int yy = y0; yy < y1; yy++) {
        uint32_t row = (uint32_t)yy * (uint32_t)g_vbe.pitch;
        for (int xx = x0; xx < x1; xx++) {
            uint32_t off = row + (uint32_t)xx * bpp_bytes;
            if (bpp_bytes == 4) {
                *(volatile uint32_t*)(g_fb + off) = color;
            } else if (bpp_bytes == 2) {
                *(volatile uint16_t*)(g_fb + off) = c16;
            } else if (bpp_bytes == 3) {
                g_fb[off + 0] = (uint8_t)(color & 0xFF);
                g_fb[off + 1] = (uint8_t)((color >> 8) & 0xFF);
                g_fb[off + 2] = (uint8_t)((color >> 16) & 0xFF);
            }
        }
    }
}

static int iabs(int v) { return v < 0 ? -v : v; }

void draw_line(int x0, int y0, int x1, int y1, uint32_t color) {
    int dx = iabs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -iabs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (1) {
        put_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void draw_circle(int cx, int cy, int r, uint32_t color) {
    int x = r;
    int y = 0;
    int err = 0;

    while (x >= y) {
        put_pixel(cx + x, cy + y, color);
        put_pixel(cx + y, cy + x, color);
        put_pixel(cx - y, cy + x, color);
        put_pixel(cx - x, cy + y, color);
        put_pixel(cx - x, cy - y, color);
        put_pixel(cx - y, cy - x, color);
        put_pixel(cx + y, cy - x, color);
        put_pixel(cx + x, cy - y, color);

        y++;
        err += 1 + 2 * y;
        if (2 * (err - x) + 1 > 0) {
            x--;
            err += 1 - 2 * x;
        }
    }
}
