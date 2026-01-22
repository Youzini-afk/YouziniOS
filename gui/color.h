#pragma once

#include <stdint.h>

/* 32 位色：内存写入顺序为 B, G, R, A（最低字节在前） */
#define RGB(r, g, b) ((uint32_t)(b) | ((uint32_t)(g) << 8) | ((uint32_t)(r) << 16))

#define COLOR_BLACK RGB(0, 0, 0)
#define COLOR_WHITE RGB(255, 255, 255)
#define COLOR_RED RGB(255, 0, 0)
#define COLOR_GREEN RGB(0, 255, 0)
#define COLOR_BLUE RGB(0, 0, 255)
#define COLOR_YELLOW RGB(255, 255, 0)
#define COLOR_CYAN RGB(0, 255, 255)
#define COLOR_MAGENTA RGB(255, 0, 255)
#define COLOR_DARK_GREY RGB(32, 32, 32)

