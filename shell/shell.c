#include <stddef.h>
#include <stdint.h>
#include "shell.h"
#include "../memory/pmm.h"

extern void terminal_write(const char *data);
extern void terminal_putchar(char c);
extern void terminal_clear(void);
extern void terminal_backspace(void);

static int strcmp(const char *a, const char *b)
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

static char shell_buffer[256];
static int shell_index = 0;

static void clear_shell_buffer(void)
{
    for (int i = 0; i < 256; i++)
    {
        shell_buffer[i] = 0;
    }
    shell_index = 0;
}

static void newline(void)
{
    terminal_write("\n");
}

void start_shell()
{
    terminal_write("Welcome to my shell: \n");
    terminal_write("> ");
}

static void execute_command(const char *cmd)
{
    newline();
    if (strcmp(cmd, "help"))
    {
        terminal_write("Commands:\n");
        terminal_write("clear help hello heap mem\n");
    }
    else if (strcmp(cmd, "mem"))
    {
        pmm_debug();
    }
    else if (strcmp(cmd, "heap"))
    {
        terminal_write("Heap active\n");
    }
    else if (strcmp(cmd, "hello"))
    {
        terminal_write("Hi there how are you! \nHope you are having a good time using my shell!\n");
    }
    else if (strcmp(cmd, "clear"))
    {
        terminal_clear();
    }
    else
    {
        terminal_write("Unknown command: ");
        terminal_write(cmd);
    }
    newline();
    terminal_write("> ");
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
            terminal_backspace();
        }
        return;
    }
    if (shell_index < 256)
    {
        shell_buffer[shell_index++] = c;
        terminal_putchar(c);
    }
}
