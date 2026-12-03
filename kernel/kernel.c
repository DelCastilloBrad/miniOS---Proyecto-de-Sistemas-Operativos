#include "kernel.h"
#include "terminal.h"

void kernel_main(void)
{
    terminal_initialize();

    terminal_write("========================================\n");
    terminal_write("          MINI OPERATING SYSTEM         \n");
    terminal_write("========================================\n");

    terminal_write("\n");
    terminal_write("miniOS: Kernel iniciado correctamente.\n");
    terminal_write("Arquitectura: x86 de 32 bits.\n");
    terminal_write("Bootloader: GRUB + Multiboot.\n");
    terminal_write("Lenguaje: C + Assembly.\n");

    terminal_write("\n");
    terminal_write("Estado: Dia 1 - Kernel operativo.\n");
    terminal_write("Inicializacion completada.\n");

    terminal_write("\n");
    terminal_write("Esperando siguientes subsistemas...\n");

    while (1)
    {
        __asm__ volatile ("hlt");
    }
}

