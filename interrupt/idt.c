#include "idt.h"

extern void idt_load(struct idt_ptr *idt_ptr);
extern void isr0();
extern void isr32();
extern void isr33();

struct idt_entry idt[256];
struct idt_ptr idtp;

static void idt_set_gate(
    uint8_t num,
    uint32_t base,
    uint16_t sel,
    uint8_t flags)
{
    idt[num].base_low = base & 0xFFFF;
    idt[num].base_high = (base >> 16) & 0xFFFF;

    idt[num].selector = sel;
    idt[num].zero = 0;
    idt[num].flags = flags;
}

void idt_init()
{
    idtp.limit =
        (sizeof(struct idt_entry) * 256) - 1;

    idtp.base = (uint32_t)&idt;

    for (int i = 0; i < 256; i++)
    {
        idt_set_gate(i, 0, 0, 0);
    }
    uint16_t current_cs;
    __asm__ volatile("mov %%cs, %0" : "=r"(current_cs));

    idt_set_gate(
        0,
        (uint32_t)isr0,
        current_cs,
        0x8E);

    idt_set_gate(
        32,
        (uint32_t)isr32,
        current_cs,
        0x8E);

    idt_set_gate(
        33,
        (uint32_t)isr33,
        current_cs,
        0x8E);

    idt_load(&idtp);
}