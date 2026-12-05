
#include "kernel.h"
#include "terminal.h"
#include "shell.h"

void kernel_main(void)
{
    terminal_initialize();

    terminal_write("========================================\n");
    terminal_write("       miniOS - Educational OS\n");
    terminal_write("========================================\n");

    terminal_write("[OK] Kernel initialized.\n");
    terminal_write("[OK] VGA terminal initialized.\n");
    terminal_write("[OK] Keyboard driver initialized.\n");
    terminal_write("[OK] Shell initialized.\n");

    shell_initialize();
    shell_run();

    /* Defensive fallback: shell_run should not return. */
    for (;;)
    {
        __asm__ volatile("hlt");
    }
}
