#include <stddef.h>
#include <stdint.h>
#include "idt.h"
#include "pic.h"
#include "timer.h"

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
void divide_by_zero_handler()
{
    terminal_write("\n!!! EXCEPTION: DIVIDE BY ZERO DETECTED !!!\n");
    terminal_write("System Halted.");
}
int strcmp(const char *a, const char *b)
{
    int i = 0;
    while (a[i] && b[i])
    {
        if (a[i] != b[i])
        {
            return 0;
        }
        i += 1;
    }
    return a[i] == b[i];
}
void newline()
{
    terminal_row += 1;
    terminal_col = 0;
}
char shell_buffer[256];
int shell_index = 0;
void start_shell()
{
    terminal_write("Welcome to my shell: \n");
    terminal_write("> ");
}

void execute_command(const char *cmd)
{
    newline();
    if (strcmp(cmd, "help"))
    {
        terminal_write("Commands:");
        terminal_write("help clear hello");
    }
    else if (strcmp(cmd, "hello"))
    {
        terminal_write("Hi there how are you! \nHope you are having a good time using my shell!\n");
    }
    else if (strcmp(cmd, "clear"))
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
    }
    else
    {
        terminal_write("Unknown command: ");
        terminal_write(cmd);
    }
    newline();
    terminal_write("> ");
}
void clear_shell_buffer()
{
    for (int i = 0; i < 256; i++)
    {
        shell_buffer[i] = 0;
    }
    shell_index = 0;
}
void shell_handle_input(char c)
{
    if (c == '\n')
    {
        shell_buffer[shell_index++] = '\0';
        execute_command(shell_buffer);
        clear_shell_buffer();
        return;
    }
    if (c == '\b')
    {
        if (shell_index > 0)
        {
            shell_index--;
            if (terminal_col > 0)
            {
                terminal_col--;
                const size_t index =
                    terminal_row * VGA_WIDTH + terminal_col;

                terminal_buffer[index] =
                    vga_entry(' ', terminal_color);
                move_cursor();
            }
        }
        return;
    }
    if (shell_index < 256)
    {
        shell_buffer[shell_index++] = c;
        terminal_putchar(c);
    }
}
void kernel_main()
{
    terminal_initialize();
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
    // terminal_write("Triggering divide by zero...\n");
    // volatile int local_zero = 0;
    // int x = 1 / local_zero;
    // (void)x;

    while (1)
    {
    }
}
