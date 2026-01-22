#include "font.h"

/*
 * 字库来源：
 * - 在 boot/loader.asm（实模式）中使用 BIOS INT 10h/AX=1130h 获取 8x16 字库指针
 * - 并将 256*16 字节复制到物理地址 0x71000
 *
 * 这里在保护模式下直接读取 0x71000 的字形数据。
 */

#define FONT_DATA_ADDR ((const uint8_t*)0x71000u)

uint8_t font_row_bits(char c, int row) {
    if (row < 0 || row >= FONT_HEIGHT) return 0;
    const uint8_t* base = FONT_DATA_ADDR;
    return base[((uint8_t)c * FONT_HEIGHT) + (uint8_t)row];
}

