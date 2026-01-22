#include "pic.h"

#include "ports.h"

#define PIC1_COMMAND 0x20
#define PIC1_DATA 0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA 0xA1

#define ICW1_INIT 0x10
#define ICW1_ICW4 0x01
#define ICW4_8086 0x01

static uint8_t pic_read_data(uint16_t data_port) { return inb(data_port); }

static void pic_write_data(uint16_t data_port, uint8_t value) { outb(data_port, value); }

void pic_set_mask(uint8_t irq_line) {
    uint16_t port = (irq_line < 8) ? PIC1_DATA : PIC2_DATA;
    uint8_t line = (irq_line < 8) ? irq_line : (uint8_t)(irq_line - 8);
    uint8_t value = pic_read_data(port) | (uint8_t)(1u << line);
    pic_write_data(port, value);
}

void pic_clear_mask(uint8_t irq_line) {
    uint16_t port = (irq_line < 8) ? PIC1_DATA : PIC2_DATA;
    uint8_t line = (irq_line < 8) ? irq_line : (uint8_t)(irq_line - 8);
    uint8_t value = pic_read_data(port) & (uint8_t)~(1u << line);
    pic_write_data(port, value);
}

void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_COMMAND, 0x20);
    }
    outb(PIC1_COMMAND, 0x20);
}

void pic_init(void) {
    outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();
    outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();

    outb(PIC1_DATA, 0x20); /* 主 PIC 向量偏移：32 */
    io_wait();
    outb(PIC2_DATA, 0x28); /* 从 PIC 向量偏移：40 */
    io_wait();

    outb(PIC1_DATA, 0x04); /* 从 PIC 在 IRQ2 */
    io_wait();
    outb(PIC2_DATA, 0x02); /* 从 PIC 级联标识 */
    io_wait();

    outb(PIC1_DATA, ICW4_8086);
    io_wait();
    outb(PIC2_DATA, ICW4_8086);
    io_wait();

    /* 默认先屏蔽所有 IRQ，只保留级联 IRQ2（后续可按需取消屏蔽） */
    outb(PIC1_DATA, 0xFB); /* 11111011: unmask IRQ2 */
    outb(PIC2_DATA, 0xFF);
}
