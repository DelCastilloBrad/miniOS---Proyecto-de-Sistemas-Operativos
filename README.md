# miniOS

Sistema operativo educativo de 32 bits para arquitectura x86 desarrollado en **C (`gnu99` *freestanding*)** y **NASM**, arrancado mediante **GRUB Multiboot 1** y ejecutado en **QEMU**.

## Arquitectura y Alcance Técnico

### Hardware real emulado en QEMU
- **Arranque Multiboot 1 y enlazado:** [boot/boot.asm](boot/boot.asm) define la cabecera Multiboot 1 (`0x1BADB002`), reserva una pila de 16 KiB alineada a 16 bytes en `.bss` e invoca `kernel_main()`. [linker.ld](linker.ld) enlaza el binario en la dirección física `1M` (`0x100000`).
- **Terminal VGA:** [kernel/terminal.c](kernel/terminal.c) escribe directamente en el búfer de texto VGA `0xB8000` (80×25), con soporte de salto de línea (`\n`), retroceso (`\b`) y desplazamiento vertical (*scroll*) al alcanzar la fila 25.
- **Teclado PS/2 español Latinoamérica:** [shell/keyboard.c](shell/keyboard.c) realiza *polling* directo sobre los puertos `0x64` y `0x60` con mapa español Latinoamérica en codificación **CP437** (`ñ`/`Ñ`, `°`, Shift, Caps Lock, `AltGr + Q = @`, tecla muerta `´`/`¨` para vocales acentuadas y `ü`/`Ü`, Backspace `0x0E` y descarte de secuencias `0xE0`/`0xE1` no mapeadas).

### Simulaciones por software integradas
- **Procesos y planificación (`process/`):** Tabla estática de 16 PCBs, asignación monotónica de PIDs, validación de transiciones de estado y simuladores deterministas **FCFS** y **Round Robin** (sin cambio de contexto hardware ni interrupciones de temporizador).
- **Hilos, sincronización y deadlocks (`threads/`, `deadlock/`):** Hilos cooperativos por *callbacks* (máx. 8, sin multitarea apropiativa), `KernelMutex` con propiedad estricta, `KernelSemaphore` acotado y detector de interbloqueos `Work`/`Finish` (máx. 4 procesos × 4 recursos).
- **Memoria, E/S y sistema de archivos (`memory/`, `io/`, `filesystem/`):** Paginación virtual simulada con 16 páginas, 4 marcos físicos y reemplazo **FIFO** (sin configurar la MMU x86), búferes lógicos de E/S de 128 bytes en RAM y sistema de archivos volátil en RAM (máx. 8 archivos).

## Estructura del Repositorio

```text
miniOS/
├── boot/           # Arranque NASM Multiboot 1 y configuración de GRUB
├── kernel/         # kernel_main() y driver VGA (0xB8000)
├── include/        # Cabeceras base del kernel (kernel.h, terminal.h)
├── shell/          # Teclado PS/2 LatAm e intérprete de 20 comandos
├── process/        # Gestión de PCBs, estados y planificadores FCFS / RR
├── threads/        # Hilos cooperativos, mutex, semáforos y demos
├── deadlock/       # Algoritmo de detección de interbloqueos (Work/Finish)
├── memory/         # Simulación de memoria virtual y reemplazo FIFO
├── io/             # Búferes lógicos de entrada/salida en RAM
├── filesystem/     # Sistema de archivos virtual volátil en RAM
├── tests/          # Pruebas unitarias por módulo (host)
├── docs/           # Guía de demostración para presentación
├── linker.ld       # Script de enlazado ELF 32-bit en 1M
└── Makefile        # Compilación freestanding, validación Multiboot e ISO
```

## Requisitos

- `gcc` con soporte 32 bits (`-m32` / `gcc-multilib`)
- `nasm`
- GNU `ld` (`binutils`)
- `grub-file` y `grub-mkrescue` (`grub-pc-bin` / `grub-common`)
- `xorriso`
- `qemu-system-i386`
- `make`

## Compilación y Ejecución

```bash
# Limpiar, compilar el kernel freestanding (-m32 -Werror), validar Multiboot y generar ISO
make clean && make

# Verificar manualmente cabecera Multiboot 1
grub-file --is-x86-multiboot build/kernel.elf

# Ejecutar en QEMU (ventana VGA interactiva)
make run
# Equivalente directo:
qemu-system-i386 -cdrom build/minios.iso -m 128M -no-reboot -no-shutdown
```

### Pruebas Unitarias (en `build/`)

```bash
mkdir -p build/tests

# Módulo de procesos y planificación (RupaRupa)
gcc -std=gnu99 -Wall -Wextra -Werror -pedantic -Iprocess \
    process/process.c tests/process_test.c -o build/tests/process_test
./build/tests/process_test

# Módulo de hilos, sincronización y deadlocks (Santiago)
gcc -std=gnu99 -Wall -Wextra -Werror -Ithreads -Ideadlock \
    threads/threads.c threads/sync.c threads/demo.c deadlock/deadlock.c \
    tests/santiago_test.c -o build/tests/santiago_test
./build/tests/santiago_test

# Módulos de memoria, E/S y sistema de archivos (Winki)
gcc -std=gnu99 -Wall -Wextra -Werror -Imemory -Iio -Ifilesystem \
    memory/memory.c io/io.c filesystem/filesystem.c \
    tests/jose_dia2_test.c -o build/tests/jose_dia2_test
./build/tests/jose_dia2_test
```

## Comandos de la Shell (20 comandos)

| Comando | Sintaxis | Descripción | Ejemplo |
| :--- | :--- | :--- | :--- |
| `help` | `help` | Lista todos los comandos agrupados por módulo | `help` |
| `clear` | `clear` | Limpia la pantalla VGA | `clear` |
| `about` | `about` | Muestra información general de miniOS | `about` |
| `ps` | `ps` | Lista procesos activos (PID, nombre, estado y métricas) | `ps` |
| `run` | `run <nombre> [arrival] [burst]` | Crea un proceso y registra su ráfaga (defecto `0`, `4`) | `run p1 0 5` |
| `kill` | `kill <pid>` | Termina el proceso indicado por PID | `kill 1` |
| `sched` | `sched <fcfs\|rr> [quantum]` | Ejecuta simulación FCFS o Round Robin (defecto `q=2`) | `sched rr 2` |
| `threads` | `threads` | Ejecuta demostración de 2 hilos con contador protegido | `threads` |
| `sync` | `sync` | Valida exclusión mutua y semáforo contador | `sync` |
| `deadlock` | `deadlock` | Ejecuta detección de deadlock (escenario seguro y bloqueo) | `deadlock` |
| `mem` | `mem` | Muestra páginas asignadas, residentes, marcos, fallos y FIFO | `mem` |
| `paging` | `paging` | Lista tabla de páginas asignadas y su marco asignado | `paging` |
| `alloc` | `alloc <n>` | Reserva `n` páginas contiguas y las accede (muestra FIFO) | `alloc 5` |
| `free` | `free <inicio> <n>` | Libera `n` páginas contiguas desde `inicio` | `free 0 5` |
| `io` | `io <texto>` | Envía, lee y recupera texto mediante los búferes E/S | `io hola miniOS` |
| `ls` | `ls` | Lista archivos en RAM y su tamaño en bytes | `ls` |
| `touch` | `touch <nombre>` | Crea un archivo vacío en el FS virtual | `touch notas.txt` |
| `write` | `write <nombre> <contenido>` | Sobrescribe el contenido de un archivo existente | `write notas.txt hola` |
| `cat` | `cat <nombre>` | Muestra el contenido de un archivo | `cat notas.txt` |
| `rm` | `rm <nombre>` | Elimina un archivo del FS virtual | `rm notas.txt` |

## Equipo y División de Módulos

- **Renato:** `boot/`, `kernel/`, `shell/`, `Makefile`, `linker.ld` — arranque, VGA, teclado LatAm, Shell e integración.
- **RupaRupa (Christopher):** `process/` — tabla PCB, estados, asignación de PID y planificadores FCFS / Round Robin.
- **Santiago:** `threads/`, `deadlock/` — hilos cooperativos, mutex, semáforos y algoritmo de detección de deadlocks.
- **Winki (Jose):** `memory/`, `io/`, `filesystem/` — paginación FIFO simulada, búferes de E/S y sistema de archivos en RAM.

## Limitaciones Conocidas

- No existe asignador dinámico (`malloc`/`free`), interrupciones de hardware (IDT/PIC/PIT) ni cambio de contexto a nivel de CPU.
- La paginación no configura tablas de páginas reales ni habilita la MMU x86.
- El sistema de archivos y los búferes de E/S residen únicamente en RAM y son volátiles al reiniciar QEMU.
- La salida del kernel es únicamente por modo texto VGA (`0xB8000`), sin consola serial COM1.
