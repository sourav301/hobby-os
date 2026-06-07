#include <stddef.h>
#include <stdint.h>
#include "../interrupt/idt.h"
#include "../interrupt/pic.h"
#include "../drivers/timer.h"
#include "../shell/shell.h"
#include "../memory/heap.h"
#include "../kernel/stdlib.h"

extern char *itoa(int value, char *str, int base);

static const size_t VGA_WIDTH = 80;
static const size_t VGA_HEIGHT = 25;

size_t terminal_row;
size_t terminal_col;
uint8_t terminal_color;
uint16_t *terminal_buffer;

enum vga_color
{
    VGA_COLOR_FG = 0xA,
    VGA_COLOR_BG = 0,
};

static inline uint8_t vga_entry_color(enum vga_color bg, enum vga_color fg)
{
    return fg | bg << 4;
}
static inline uint16_t vga_entry(unsigned char uc, uint8_t color)
{
    return (uint16_t)uc | (uint16_t)color << 8;
}
static inline void outb(uint16_t port, uint8_t value)
{
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}
void terminal_initialize(void)
{
    terminal_row = 0;
    terminal_col = 0;
    terminal_color = vga_entry_color(VGA_COLOR_BG, VGA_COLOR_FG);
    terminal_buffer = (uint16_t *)0xB8000;
    for (size_t y = 0; y < VGA_HEIGHT; y++)
    {
        for (size_t x = 0; x < VGA_WIDTH; x++)
        {
            const size_t index = y * VGA_WIDTH + x;
            terminal_buffer[index] = vga_entry(' ', terminal_color);
        }
    }
}
void move_cursor()
{
    uint16_t pos = terminal_row * VGA_WIDTH + terminal_col;
    outb(0x3D4, 14);
    outb(0x3D5, pos >> 8);
    outb(0x3D4, 15);
    outb(0x3D5, pos);
}
void terminal_putchar(char c)
{
    if (c == '\n')
    {
        terminal_row++;
        terminal_col = 0;
        return;
    }
    const size_t index = terminal_row * VGA_WIDTH + terminal_col;
    terminal_buffer[index] = vga_entry(c, terminal_color);
    terminal_col++;
    if (terminal_col >= VGA_WIDTH)
    {
        terminal_col = 0;
        terminal_row++;
    }
    if (terminal_row >= VGA_HEIGHT)
    {
        terminal_row = 0;
    }
    move_cursor();
}
void terminal_write(const char *data)
{
    size_t i = 0;
    while (data[i])
    {
        terminal_putchar(data[i++]);
    }
}
void terminal_write_hex(uint32_t val)
{
    char hex_str[32];
    terminal_write("0x");
    itoa(val, hex_str, 16);
    terminal_write(hex_str);
}
void terminal_clear(void)
{
    for (size_t y = 0; y < VGA_HEIGHT; y++)
    {
        for (size_t x = 0; x < VGA_WIDTH; x++)
        {
            const size_t index = y * VGA_WIDTH + x;
            terminal_buffer[index] = vga_entry(' ', terminal_color);
        }
    }
    terminal_row = 0;
    terminal_col = 0;
    move_cursor();
}
void terminal_backspace(void)
{
    if (terminal_col > 0)
    {
        terminal_col--;
    }
    else if (terminal_row > 0)
    {
        terminal_row--;
        terminal_col = VGA_WIDTH - 1;
    }
    else
    {
        return;
    }
    const size_t index = terminal_row * VGA_WIDTH + terminal_col;
    terminal_buffer[index] = vga_entry(' ', terminal_color);
    move_cursor();
}
void divide_by_zero_handler()
{
    terminal_write("\n!!! EXCEPTION: DIVIDE BY ZERO DETECTED !!!\n");
    terminal_write("System Halted.");
}
void kernel_main()
{
    terminal_initialize();
    heap_init();
    terminal_write("Hello world!\n");
    terminal_write("My kernel is running.\n");
    terminal_write("Initializing IDT...\n");

    pic_remap();
    idt_init();

    terminal_write("Completed...\n");
    timer_init();
    asm volatile("sti");
    terminal_write("Keyboard ready. Type keys now.\n");
    start_shell();

    terminal_write("\n");
    char *msg = (char *)kmalloc(10);
    char *msg1 = (char *)kmalloc(20);
    char *msg2 = (char *)kmalloc(30);
    kfree(msg);
    kfree(msg1);
    kfree(msg2);
    char *msg3 = (char *)kmalloc(13);

    heap_debug();
    while (1)
    {
    }
}
