#include "mouse.h"

#include <stdint.h>

#include "../kernel/isr.h"
#include "../kernel/pic.h"
#include "../kernel/ports.h"
#include "../gui/graphics.h"

#define PS2_DATA_PORT 0x60
#define PS2_STATUS_PORT 0x64
#define PS2_COMMAND_PORT 0x64

static volatile int mouse_x = 0;
static volatile int mouse_y = 0;
static volatile uint8_t mouse_buttons = 0;

static volatile uint8_t packet[3];
static volatile uint8_t packet_index = 0;
static int screen_w = 0;
static int screen_h = 0;

static void ps2_wait_input(void) {
    /* 等待输入缓冲区为空（可以写命令） */
    for (int i = 0; i < 100000; i++) {
        if ((inb(PS2_STATUS_PORT) & 0x02) == 0) return;
    }
}

static void ps2_wait_output(void) {
    /* 等待输出缓冲区有数据（可以读数据） */
    for (int i = 0; i < 100000; i++) {
        if ((inb(PS2_STATUS_PORT) & 0x01) != 0) return;
    }
}

static void mouse_write(uint8_t value) {
    ps2_wait_input();
    outb(PS2_COMMAND_PORT, 0xD4); /* 告诉控制器下一个字节发送到鼠标 */
    ps2_wait_input();
    outb(PS2_DATA_PORT, value);
}

static uint8_t mouse_read(void) {
    ps2_wait_output();
    return inb(PS2_DATA_PORT);
}

static void mouse_irq_handler(registers_t* regs) {
    (void)regs;

    uint8_t status = inb(PS2_STATUS_PORT);
    if ((status & 0x20) == 0) {
        return; /* 不是鼠标数据 */
    }

    uint8_t data = inb(PS2_DATA_PORT);

    /* 第一个字节 bit3 必须为 1，用于同步 */
    if (packet_index == 0 && (data & 0x08) == 0) {
        return;
    }

    packet[packet_index++] = data;
    if (packet_index < 3) return;
    packet_index = 0;

    /* 丢弃溢出包 */
    if (packet[0] & 0xC0) {
        return;
    }

    mouse_buttons = (uint8_t)(packet[0] & 0x07);

    int dx = (int)(int8_t)packet[1];
    int dy = (int)(int8_t)packet[2];

    /* PS/2 鼠标：Y 方向与屏幕坐标相反，向上移动 dy 为正 */
    mouse_x += dx;
    mouse_y -= dy;

    if (screen_w > 0) {
        if (mouse_x < 0) mouse_x = 0;
        if (mouse_x >= screen_w) mouse_x = screen_w - 1;
    }
    if (screen_h > 0) {
        if (mouse_y < 0) mouse_y = 0;
        if (mouse_y >= screen_h) mouse_y = screen_h - 1;
    }
}

void mouse_init(void) {
    /* 初始位置：屏幕中心 */
    int w = graphics_width();
    int h = graphics_height();
    screen_w = w;
    screen_h = h;
    mouse_x = (w > 0) ? (w / 2) : 0;
    mouse_y = (h > 0) ? (h / 2) : 0;
    mouse_buttons = 0;
    packet_index = 0;

    /* 启用辅助设备 */
    ps2_wait_input();
    outb(PS2_COMMAND_PORT, 0xA8);

    /* 读取控制器配置字节 */
    ps2_wait_input();
    outb(PS2_COMMAND_PORT, 0x20);
    ps2_wait_output();
    uint8_t status = inb(PS2_DATA_PORT);

    /* 开启鼠标 IRQ12（bit1），并保持键盘 IRQ1（bit0） */
    status |= 0x02;
    status |= 0x01;

    ps2_wait_input();
    outb(PS2_COMMAND_PORT, 0x60);
    ps2_wait_input();
    outb(PS2_DATA_PORT, status);

    /* 鼠标默认参数 */
    mouse_write(0xF6);
    (void)mouse_read(); /* ACK */

    /* 降低采样率，减少中断压力（尤其是 QEMU/Win11 软件渲染） */
    mouse_write(0xF3);
    (void)mouse_read(); /* ACK */
    mouse_write(40);    /* sample rate = 40 */
    (void)mouse_read(); /* ACK */

    /* 设置分辨率（0=1 count/mm） */
    mouse_write(0xE8);
    (void)mouse_read(); /* ACK */
    mouse_write(0x00);
    (void)mouse_read(); /* ACK */

    /* 开启数据上报 */
    mouse_write(0xF4);
    (void)mouse_read(); /* ACK */

    isr_register_interrupt_handler(44, mouse_irq_handler); /* IRQ12 -> int 44 */
    pic_clear_mask(12);
}

int mouse_get_x(void) { return (int)mouse_x; }

int mouse_get_y(void) { return (int)mouse_y; }

uint8_t mouse_get_buttons(void) { return (uint8_t)mouse_buttons; }
