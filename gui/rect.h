#pragma once

typedef struct {
    int x;
    int y;
    int w;
    int h;
} rect_t;

static inline rect_t rect_make(int x, int y, int w, int h) {
    rect_t r = {x, y, w, h};
    return r;
}

static inline int rect_empty(rect_t r) { return r.w <= 0 || r.h <= 0; }

static inline rect_t rect_union(rect_t a, rect_t b) {
    if (rect_empty(a)) return b;
    if (rect_empty(b)) return a;
    int x0 = a.x < b.x ? a.x : b.x;
    int y0 = a.y < b.y ? a.y : b.y;
    int x1a = a.x + a.w;
    int y1a = a.y + a.h;
    int x1b = b.x + b.w;
    int y1b = b.y + b.h;
    int x1 = x1a > x1b ? x1a : x1b;
    int y1 = y1a > y1b ? y1a : y1b;
    return rect_make(x0, y0, x1 - x0, y1 - y0);
}

static inline rect_t rect_intersect(rect_t a, rect_t b) {
    if (rect_empty(a) || rect_empty(b)) return rect_make(0, 0, 0, 0);
    int x0 = a.x > b.x ? a.x : b.x;
    int y0 = a.y > b.y ? a.y : b.y;
    int x1a = a.x + a.w;
    int y1a = a.y + a.h;
    int x1b = b.x + b.w;
    int y1b = b.y + b.h;
    int x1 = x1a < x1b ? x1a : x1b;
    int y1 = y1a < y1b ? y1a : y1b;
    if (x1 <= x0 || y1 <= y0) return rect_make(0, 0, 0, 0);
    return rect_make(x0, y0, x1 - x0, y1 - y0);
}

static inline rect_t rect_clamp_to_screen(rect_t r, int sw, int sh) {
    rect_t screen = rect_make(0, 0, sw, sh);
    return rect_intersect(r, screen);
}

