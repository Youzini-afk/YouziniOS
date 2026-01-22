#include "timer.h"

#include <stdint.h>

#include "../kernel/isr.h"
#include "../kernel/pic.h"
#include "../kernel/ports.h"

#define PIT_BASE_FREQUENCY 1193182u
#define PIT_COMMAND_PORT 0x43
#define PIT_CHANNEL0_PORT 0x40

static volatile uint32_t g_ticks = 0;

static void timer_irq_handler(registers_t* regs) {
    (void)regs;
    g_ticks++;
}

uint32_t timer_ticks(void) { return (uint32_t)g_ticks; }

void timer_init(uint32_t hz) {
    if (hz == 0) hz = 60;
    uint32_t divisor = PIT_BASE_FREQUENCY / hz;
    if (divisor == 0) divisor = 1;
    if (divisor > 0xFFFFu) divisor = 0xFFFFu;

    /* 0x36 = channel0 | lobyte/hibyte | square wave */
    outb(PIT_COMMAND_PORT, 0x36);
    outb(PIT_CHANNEL0_PORT, (uint8_t)(divisor & 0xFFu));
    outb(PIT_CHANNEL0_PORT, (uint8_t)((divisor >> 8) & 0xFFu));

    isr_register_interrupt_handler(32, timer_irq_handler); /* IRQ0 -> int 32 */
    pic_clear_mask(0);
}

