
#include "shell.h"
#include "keyboard.h"
#include "terminal.h"

#define SHELL_INPUT_SIZE 80

static int string_equals(const char *a, const char *b)
{
    unsigned int i = 0;

    if (a == 0 || b == 0)
    {
        return 0;
    }

    while (a[i] != '\0' && b[i] != '\0')
    {
        if (a[i] != b[i])
        {
            return 0;
        }

        i++;
    }

    return a[i] == b[i];
}

static int is_space(char character)
{
    return character == ' ' || character == '\t';
}

static void shell_read_line(char *buffer, unsigned int capacity)
{
    unsigned int length = 0;
    char character;
    char echo[2];

    if (buffer == 0 || capacity == 0)
    {
        return;
    }

    for (;;)
    {
        character = keyboard_getchar();

        if (character == '\n')
        {
            terminal_write("\n");
            break;
        }

        if ((unsigned char)character >= 32 &&
            (unsigned char)character != 127 &&
            length + 1 < capacity)
        {
            buffer[length++] = character;

            echo[0] = character;
            echo[1] = '\0';
            terminal_write(echo);
        }
    }

    buffer[length] = '\0';
}

static void shell_print_help(void)
{
    terminal_write("\nAvailable commands:\n");
    terminal_write("  help   - Show available commands\n");
    terminal_write("  clear  - Clear the terminal\n");
    terminal_write("  about  - Show miniOS information\n");
    terminal_write("\n");
}

static void shell_print_about(void)
{
    terminal_write("\n");
    terminal_write("miniOS - Educational Operating System\n");
    terminal_write("Architecture: x86 32-bit\n");
    terminal_write("Bootloader: GRUB Multiboot 1\n");
    terminal_write("Language: C and Assembly\n");
    terminal_write("Environment: QEMU\n");
    terminal_write("Version: 0.2.0\n");
    terminal_write("\n");
}

void shell_initialize(void)
{
    keyboard_init();
}

void shell_execute_line(const char *line)
{
    char command[SHELL_INPUT_SIZE];
    unsigned int start = 0;
    unsigned int end;
    unsigned int length;
    unsigned int i;

    if (line == 0)
    {
        return;
    }

    /* Remove leading spaces. */
    while (is_space(line[start]))
    {
        start++;
    }

    end = start;

    while (line[end] != '\0')
    {
        end++;
    }

    /* Remove trailing spaces. */
    while (end > start && is_space(line[end - 1]))
    {
        end--;
    }

    length = end - start;

    if (length == 0)
    {
        return;
    }

    if (length >= SHELL_INPUT_SIZE)
    {
        terminal_write("Error: command too long.\n");
        return;
    }

    for (i = 0; i < length; i++)
    {
        command[i] = line[start + i];
    }

    command[length] = '\0';

    if (string_equals(command, "help"))
    {
        shell_print_help();
    }
    else if (string_equals(command, "clear"))
    {
        terminal_initialize();
    }
    else if (string_equals(command, "about"))
    {
        shell_print_about();
    }
    else
    {
        terminal_write("Unknown command: ");
        terminal_write(command);
        terminal_write("\nType 'help' to see available commands.\n");
    }
}

void shell_run(void)
{
    char input[SHELL_INPUT_SIZE];

    terminal_write("Type 'help' to see available commands.\n\n");

    for (;;)
    {
        terminal_write("miniOS> ");

        shell_read_line(input, SHELL_INPUT_SIZE);
        shell_execute_line(input);
    }
}
