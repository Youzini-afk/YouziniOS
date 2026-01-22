#include "isr.h"

#include "idt.h"
#include "pic.h"
#include "terminal.h"

/* Optional graphics-mode exception screen (useful when VGA text isn't visible in VBE). */
#include <stdint.h>

#include "../gui/graphics.h"

static isr_t interrupt_handlers[256];

static const char* exception_messages[32] = {
    "Division By Zero",
    "Debug",
    "Non Maskable Interrupt",
    "Breakpoint",
    "Into Detected Overflow",
    "Out of Bounds",
    "Invalid Opcode",
    "No Coprocessor",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Bad TSS",
    "Segment Not Present",
    "Stack Fault",
    "General Protection Fault",
    "Page Fault",
    "Unknown Interrupt",
    "Coprocessor Fault",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating-Point",
    "Virtualization",
    "Control Protection",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Hypervisor Injection",
    "VMM Communication",
    "Security",
    "Reserved",
};

static int panic_vbe_valid(const vbe_info_t* v) {
    if (!v) return 0;
    if (v->framebuffer == 0 || v->pitch == 0 || v->width == 0 || v->height == 0) return 0;
    if (v->bpp != 16 && v->bpp != 24 && v->bpp != 32) return 0;
    return 1;
}

static void panic_put_pixel(const vbe_info_t* v, int x, int y, uint32_t color) {
    if (!panic_vbe_valid(v)) return;
    if (x < 0 || y < 0 || x >= (int)v->width || y >= (int)v->height) return;

    uint32_t bpp = (uint32_t)((v->bpp + 7u) / 8u);
    uint8_t* fb = (uint8_t*)(uintptr_t)v->framebuffer;
    uint32_t off = (uint32_t)y * (uint32_t)v->pitch + (uint32_t)x * bpp;

    if (bpp == 4) {
        *(volatile uint32_t*)(fb + off) = color;
        return;
    }
    if (bpp == 3) {
        fb[off + 0] = (uint8_t)(color & 0xFFu);
        fb[off + 1] = (uint8_t)((color >> 8) & 0xFFu);
        fb[off + 2] = (uint8_t)((color >> 16) & 0xFFu);
        return;
    }
    if (bpp == 2) {
        uint32_t b = (color & 0xFFu);
        uint32_t g = (color >> 8) & 0xFFu;
        uint32_t r = (color >> 16) & 0xFFu;
        uint16_t rgb565 = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        *(volatile uint16_t*)(fb + off) = rgb565;
        return;
    }
}

static void panic_fill_rect(const vbe_info_t* v, int x, int y, int w, int h, uint32_t color) {
    if (!panic_vbe_valid(v)) return;
    if (w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w;
    int y1 = y + h;
    if (x1 > (int)v->width) x1 = (int)v->width;
    if (y1 > (int)v->height) y1 = (int)v->height;
    if (x1 <= x0 || y1 <= y0) return;
    for (int yy = y0; yy < y1; yy++) {
        for (int xx = x0; xx < x1; xx++) {
            panic_put_pixel(v, xx, yy, color);
        }
    }
}

static uint8_t panic_font_row_bits(char c, int row) {
    const uint8_t* font = (const uint8_t*)0x71000u; /* copied by boot/loader.asm */
    if (row < 0 || row >= 16) return 0;
    return font[((uint8_t)c * 16u) + (uint8_t)row];
}

static void panic_draw_char(const vbe_info_t* v, int px, int py, char c, uint32_t fg, uint32_t bg) {
    for (int y = 0; y < 16; y++) {
        uint8_t bits = panic_font_row_bits(c, y);
        for (int x = 0; x < 8; x++) {
            uint8_t mask = (uint8_t)(0x80u >> x);
            panic_put_pixel(v, px + x, py + y, (bits & mask) ? fg : bg);
        }
    }
}

static void panic_draw_string(const vbe_info_t* v, int px, int py, const char* s, uint32_t fg, uint32_t bg) {
    if (!s) return;
    int x = px;
    for (; *s; s++) {
        char c = *s;
        if (c == '\n') {
            x = px;
            py += 16;
            continue;
        }
        panic_draw_char(v, x, py, c, fg, bg);
        x += 8;
    }
}

static void panic_draw_hex32(const vbe_info_t* v, int px, int py, uint32_t value, uint32_t fg, uint32_t bg) {
    static const char* hex = "0123456789ABCDEF";
    char buf[11];
    buf[0] = '0';
    buf[1] = 'x';
    for (int i = 0; i < 8; i++) {
        buf[2 + i] = hex[(value >> (28 - i * 4)) & 0xFu];
    }
    buf[10] = '\0';
    panic_draw_string(v, px, py, buf, fg, bg);
}

static void panic_graphics_exception(registers_t* regs) {
    const vbe_info_t* v = (const vbe_info_t*)0x70000u; /* written by boot/loader.asm */
    if (!panic_vbe_valid(v)) return;

    uint32_t bg = 0x00202020u;
    uint32_t fg = 0x00FFFFFFu;
    uint32_t accent = 0x00E04040u;

    /* Banner */
    panic_fill_rect(v, 0, 0, (int)v->width, 16 * 4, bg);
    panic_fill_rect(v, 0, 0, (int)v->width, 2, accent);
    panic_draw_string(v, 8, 8, "KERNEL EXCEPTION", fg, bg);
    if (!regs) return;
    panic_draw_string(v, 8, 24, "int:", fg, bg);
    panic_draw_hex32(v, 8 + 5 * 8, 24, regs->int_no, fg, bg);
    panic_draw_string(v, 8 + 18 * 8, 24, "eip:", fg, bg);
    panic_draw_hex32(v, 8 + 23 * 8, 24, regs->eip, fg, bg);
}

extern void isr0(void);
extern void isr1(void);
extern void isr2(void);
extern void isr3(void);
extern void isr4(void);
extern void isr5(void);
extern void isr6(void);
extern void isr7(void);
extern void isr8(void);
extern void isr9(void);
extern void isr10(void);
extern void isr11(void);
extern void isr12(void);
extern void isr13(void);
extern void isr14(void);
extern void isr15(void);
extern void isr16(void);
extern void isr17(void);
extern void isr18(void);
extern void isr19(void);
extern void isr20(void);
extern void isr21(void);
extern void isr22(void);
extern void isr23(void);
extern void isr24(void);
extern void isr25(void);
extern void isr26(void);
extern void isr27(void);
extern void isr28(void);
extern void isr29(void);
extern void isr30(void);
extern void isr31(void);

extern void irq0(void);
extern void irq1(void);
extern void irq2(void);
extern void irq3(void);
extern void irq4(void);
extern void irq5(void);
extern void irq6(void);
extern void irq7(void);
extern void irq8(void);
extern void irq9(void);
extern void irq10(void);
extern void irq11(void);
extern void irq12(void);
extern void irq13(void);
extern void irq14(void);
extern void irq15(void);

void isr_install(void) {
    idt_set_gate(0, (uint32_t)isr0, 0x08, 0x8E);
    idt_set_gate(1, (uint32_t)isr1, 0x08, 0x8E);
    idt_set_gate(2, (uint32_t)isr2, 0x08, 0x8E);
    idt_set_gate(3, (uint32_t)isr3, 0x08, 0x8E);
    idt_set_gate(4, (uint32_t)isr4, 0x08, 0x8E);
    idt_set_gate(5, (uint32_t)isr5, 0x08, 0x8E);
    idt_set_gate(6, (uint32_t)isr6, 0x08, 0x8E);
    idt_set_gate(7, (uint32_t)isr7, 0x08, 0x8E);
    idt_set_gate(8, (uint32_t)isr8, 0x08, 0x8E);
    idt_set_gate(9, (uint32_t)isr9, 0x08, 0x8E);
    idt_set_gate(10, (uint32_t)isr10, 0x08, 0x8E);
    idt_set_gate(11, (uint32_t)isr11, 0x08, 0x8E);
    idt_set_gate(12, (uint32_t)isr12, 0x08, 0x8E);
    idt_set_gate(13, (uint32_t)isr13, 0x08, 0x8E);
    idt_set_gate(14, (uint32_t)isr14, 0x08, 0x8E);
    idt_set_gate(15, (uint32_t)isr15, 0x08, 0x8E);
    idt_set_gate(16, (uint32_t)isr16, 0x08, 0x8E);
    idt_set_gate(17, (uint32_t)isr17, 0x08, 0x8E);
    idt_set_gate(18, (uint32_t)isr18, 0x08, 0x8E);
    idt_set_gate(19, (uint32_t)isr19, 0x08, 0x8E);
    idt_set_gate(20, (uint32_t)isr20, 0x08, 0x8E);
    idt_set_gate(21, (uint32_t)isr21, 0x08, 0x8E);
    idt_set_gate(22, (uint32_t)isr22, 0x08, 0x8E);
    idt_set_gate(23, (uint32_t)isr23, 0x08, 0x8E);
    idt_set_gate(24, (uint32_t)isr24, 0x08, 0x8E);
    idt_set_gate(25, (uint32_t)isr25, 0x08, 0x8E);
    idt_set_gate(26, (uint32_t)isr26, 0x08, 0x8E);
    idt_set_gate(27, (uint32_t)isr27, 0x08, 0x8E);
    idt_set_gate(28, (uint32_t)isr28, 0x08, 0x8E);
    idt_set_gate(29, (uint32_t)isr29, 0x08, 0x8E);
    idt_set_gate(30, (uint32_t)isr30, 0x08, 0x8E);
    idt_set_gate(31, (uint32_t)isr31, 0x08, 0x8E);
}

void irq_install(void) {
    pic_init();

    idt_set_gate(32, (uint32_t)irq0, 0x08, 0x8E);
    idt_set_gate(33, (uint32_t)irq1, 0x08, 0x8E);
    idt_set_gate(34, (uint32_t)irq2, 0x08, 0x8E);
    idt_set_gate(35, (uint32_t)irq3, 0x08, 0x8E);
    idt_set_gate(36, (uint32_t)irq4, 0x08, 0x8E);
    idt_set_gate(37, (uint32_t)irq5, 0x08, 0x8E);
    idt_set_gate(38, (uint32_t)irq6, 0x08, 0x8E);
    idt_set_gate(39, (uint32_t)irq7, 0x08, 0x8E);
    idt_set_gate(40, (uint32_t)irq8, 0x08, 0x8E);
    idt_set_gate(41, (uint32_t)irq9, 0x08, 0x8E);
    idt_set_gate(42, (uint32_t)irq10, 0x08, 0x8E);
    idt_set_gate(43, (uint32_t)irq11, 0x08, 0x8E);
    idt_set_gate(44, (uint32_t)irq12, 0x08, 0x8E);
    idt_set_gate(45, (uint32_t)irq13, 0x08, 0x8E);
    idt_set_gate(46, (uint32_t)irq14, 0x08, 0x8E);
    idt_set_gate(47, (uint32_t)irq15, 0x08, 0x8E);
}

void isr_register_interrupt_handler(uint8_t n, isr_t handler) { interrupt_handlers[n] = handler; }

static void handle_exception(registers_t* regs) {
    /* Prefer on-screen debug for VBE stages. */
    panic_graphics_exception(regs);

    terminal_write_colored("\n[EXCEPTION] ", COLOR_LIGHT_RED, COLOR_BLACK);
    terminal_write(exception_messages[regs->int_no]);
    terminal_write(" (int=");
    terminal_write_hex((uint32_t)regs->int_no);
    terminal_write(")\n");
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}

void isr_handler(registers_t* regs) {
    if (regs->int_no < 32) {
        handle_exception(regs);
        return;
    }

    if (interrupt_handlers[regs->int_no]) {
        interrupt_handlers[regs->int_no](regs);
    }

    if (regs->int_no >= 32 && regs->int_no <= 47) {
        pic_send_eoi((uint8_t)(regs->int_no - 32));
    }
}
