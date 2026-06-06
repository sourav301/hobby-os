#include <stdint.h>
#include "ports.h"

extern void shell_handle_input(char c);
void terminal_putchar(char c);

static char keyboard_map[128] = {
    0,
    27,
    '1',
    '2',
    '3',
    '4',
    '5',
    '6',
    '7',
    '8',
    '9',
    '0',
    '-',
    '=',
    '\b',
    '\t',
    'q',
    'w',
    'e',
    'r',
    't',
    'y',
    'u',
    'i',
    'o',
    'p',
    '[',
    ']',
    '\n',
    0,
    'a',
    's',
    'd',
    'f',
    'g',
    'h',
    'j',
    'k',
    'l',
    ';',
    '\'',
    '`',
    0,
    '\\',
    'z',
    'x',
    'c',
    'v',
    'b',
    'n',
    'm',
    ',',
    '.',
    '/',
    0,
    '*',
    0,
    ' ',
};

void irq1_handler()
{
    uint8_t scancode = inb(0x60);
    if (scancode > 58)
    {
        return;
    }
    char c = keyboard_map[scancode];
    if (c)
    {
        // terminal_putchar(c);
        shell_handle_input(c);
    }
}
