#include "terminal.h"
#include "common.h"

#define VGA_WIDTH 80u
#define VGA_HEIGHT 25u

#define VGA_COLOR 0x07

#define VGA_CTRL_PORT 0x3D4
#define VGA_DATA_PORT 0x3D5
#define COM1_PORT 0x3F8

static volatile u16 *const VGA_MEMORY =
    (volatile u16 *)0xB8000;

static unsigned int row = 0;
static unsigned int column = 0;
static int serial_ready = 0;

static void port_outb(u16 port, u8 value)
{
    __asm__ volatile(
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port));
}

static u8 port_inb(u16 port)
{
    u8 value;

    __asm__ volatile(
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port));

    return value;
}

static void serial_initialize(void)
{
    port_outb(COM1_PORT + 1, 0x00); /* Disable interrupts */
    port_outb(COM1_PORT + 3, 0x80); /* Enable DLAB */
    port_outb(COM1_PORT + 0, 0x03); /* 38400 baud divisor low */
    port_outb(COM1_PORT + 1, 0x00); /* divisor high */
    port_outb(COM1_PORT + 3, 0x03); /* 8 bits, no parity, 1 stop */
    port_outb(COM1_PORT + 2, 0xC7); /* Enable FIFO */
    port_outb(COM1_PORT + 4, 0x0B); /* IRQs enabled, RTS/DSR set */

    /* Loopback check to verify UART presence safely */
    port_outb(COM1_PORT + 4, 0x1E);
    port_outb(COM1_PORT + 0, 0xAE);
    if (port_inb(COM1_PORT + 0) != 0xAE)
    {
        serial_ready = 0;
        return;
    }

    port_outb(COM1_PORT + 4, 0x0F);
    serial_ready = 1;
}

static void serial_putchar(char character)
{
    unsigned int spin = 0u;

    if (!serial_ready)
    {
        return;
    }

    while ((port_inb(COM1_PORT + 5) & 0x20) == 0)
    {
        if (++spin > 100000u)
        {
            return;
        }
    }

    port_outb(COM1_PORT, (u8)character);
}

static void terminal_update_cursor(void)
{
    u16 pos = (u16)(row * VGA_WIDTH + column);

    port_outb(VGA_CTRL_PORT, 14);
    port_outb(VGA_DATA_PORT, (u8)((pos >> 8) & 0xFF));
    port_outb(VGA_CTRL_PORT, 15);
    port_outb(VGA_DATA_PORT, (u8)(pos & 0xFF));
}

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

    if (!serial_ready)
    {
        serial_initialize();
    }

    terminal_update_cursor();
}

void terminal_putchar(char character)
{
    if (character == '\n')
    {
        serial_putchar('\r');
        serial_putchar('\n');
        column = 0;
        row++;
    }
    else if (character == '\b')
    {
        if (column > 0)
        {
            column--;
        }
        else if (row > 0)
        {
            row--;
            column = VGA_WIDTH - 1;
        }
        else
        {
            return;
        }

        terminal_put_entry(' ');
        serial_putchar('\b');
        serial_putchar(' ');
        serial_putchar('\b');
        terminal_update_cursor();
        return;
    }
    else
    {
        terminal_put_entry(character);
        serial_putchar(character);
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

    terminal_update_cursor();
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
