#include <stdint.h>
#include "../ports.h"

void terminal_write(const char *data);

volatile uint32_t tick = 0;

void irq0_handler()
{
    tick++;

    // terminal_write("TICK\n");
}

void timer_init()
{
    uint32_t divisor = 1193180 / 100;
    outb(0x43, 0x36);

    outb(0x40, divisor & 0xFF);
    outb(0x40, (divisor >> 8) & 0xFF);
}