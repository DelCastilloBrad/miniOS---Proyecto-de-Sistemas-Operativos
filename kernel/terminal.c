#include "terminal.h"

#define VGA_WIDTH 80
#define VGA_HEIGHT 25

#define VGA_COLOR 0x07

typedef unsigned short u16;

static volatile u16 *const VGA_MEMORY =
    (volatile u16 *)0xB8000;

static unsigned int row = 0;
static unsigned int column = 0;

static void terminal_put_entry(char character)
{
    VGA_MEMORY[row * VGA_WIDTH + column] =
        ((u16)VGA_COLOR << 8) | (unsigned char)character;
}

static void terminal_scroll(void)
{
    unsigned int r;
    unsigned int c;

    for (r = 1; r < VGA_HEIGHT; r++)
    {
        for (c = 0; c < VGA_WIDTH; c++)
        {
            VGA_MEMORY[(r - 1) * VGA_WIDTH + c] =
                VGA_MEMORY[r * VGA_WIDTH + c];
        }
    }

    for (c = 0; c < VGA_WIDTH; c++)
    {
        VGA_MEMORY[(VGA_HEIGHT - 1) * VGA_WIDTH + c] =
            ((u16)VGA_COLOR << 8) | ' ';
    }

    row = VGA_HEIGHT - 1;
    column = 0;
}

void terminal_initialize(void)
{
    row = 0;
    column = 0;

    for (unsigned int i = 0;
         i < VGA_WIDTH * VGA_HEIGHT;
         i++)
    {
        VGA_MEMORY[i] = ((u16)VGA_COLOR << 8) | ' ';
    }
}

void terminal_putchar(char character)
{
    if (character == '\n')
    {
        column = 0;
        row++;
    }
    else if (character == '\b')
    {
        if (column > 0)
        {
            column--;
            terminal_put_entry(' ');
        }
        return;
    }
    else
    {
        terminal_put_entry(character);
        column++;

        if (column >= VGA_WIDTH)
        {
            column = 0;
            row++;
        }
    }

    if (row >= VGA_HEIGHT)
    {
        terminal_scroll();
    }
}

void terminal_write(const char *message)
{
    if (message == 0)
    {
        return;
    }

    while (*message != '\0')
    {
        terminal_putchar(*message);
        message++;
    }
}
