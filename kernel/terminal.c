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

void terminal_write(const char *message)
{
    while (*message != '\0')
    {
        if (*message == '\n')
        {
            column = 0;
            row++;
        }
        else
        {
            terminal_put_entry(*message);
            column++;

            if (column >= VGA_WIDTH)
            {
                column = 0;
                row++;
            }
        }

        if (row >= VGA_HEIGHT)
        {
            row = 0;
            column = 0;
        }

        message++;
    }
}

