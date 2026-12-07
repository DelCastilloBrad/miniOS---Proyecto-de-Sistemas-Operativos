
#include "kernel.h"
#include "terminal.h"
#include "shell.h"
#include "process.h"
#include "threads.h"
#include "memory.h"
#include "io.h"
#include "filesystem.h"

void kernel_main(void)
{
    terminal_initialize();
    process_init();
    threads_init();
    memory_init();
    io_init();
    filesystem_init();
    shell_initialize();

    terminal_write("========================================\n");
    terminal_write("       miniOS - Educational OS\n");
    terminal_write("========================================\n");

    terminal_write("[OK] Kernel initialized.\n");
    terminal_write("[OK] VGA terminal initialized.\n");
    terminal_write("[OK] Process manager initialized.\n");
    terminal_write("[OK] Threads manager initialized.\n");
    terminal_write("[OK] Memory, IO & Filesystem initialized.\n");
    terminal_write("[OK] Keyboard driver initialized.\n");
    terminal_write("[OK] Shell initialized.\n");

    shell_run();

    /* Defensive fallback: shell_run should not return. */
    for (;;)
    {
        __asm__ volatile("hlt");
    }
}
