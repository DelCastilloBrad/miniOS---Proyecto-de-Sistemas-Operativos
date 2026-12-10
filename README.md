# miniOS

Sistema operativo educativo de 32 bits para arquitectura x86 desarrollado en **C (`gnu99` *freestanding*)** y **NASM**, arrancado mediante **GRUB Multiboot 1** y ejecutado en **QEMU**.

## Arquitectura y Alcance Técnico

### Hardware real emulado en QEMU
- **Arranque Multiboot 1 y enlazado:** [boot/boot.asm](boot/boot.asm) define la cabecera Multiboot 1 (`0x1BADB002`), reserva una pila de 16 KiB alineada a 16 bytes en `.bss` e invoca `kernel_main()`. [linker.ld](linker.ld) enlaza el binario en la dirección física `1M` (`0x100000`).
- **Terminal VGA y Puerto Serie COM1:** [kernel/terminal.c](kernel/terminal.c) escribe directamente en el búfer de texto VGA `0xB8000` (80×25), con soporte de salto de línea (`\n`), retroceso multilínea (`\b`), cursor hardware (`0x3D4`/`0x3D5`), desplazamiento vertical (*scroll*) al alcanzar la fila 25 y espejo de salida por puerto serie `COM1` (`0x3F8`).
- **Teclado PS/2 español Latinoamérica y entrada serial:** [shell/keyboard.c](shell/keyboard.c) realiza *polling* sobre los puertos `0x64` y `0x60` con mapa español Latinoamérica en codificación **CP437** (`ñ`/`Ñ`, `°`, Shift, Caps Lock, `AltGr + Q = @`, tecla muerta `´`/`¨` para vocales acentuadas y `ü`/`Ü`, Backspace `0x0E` y descarte de secuencias `0xE0`/`0xE1` no mapeadas), además de lectura opcional por `COM1` (`0x3F8`) para automatización en QEMU.

### Simulaciones por software integradas
- **Procesos y planificación (`process/`):** Tabla estática de 16 PCBs, asignación monotónica de PIDs, validación de transiciones de estado y simuladores deterministas **FCFS** y **Round Robin** con cálculo de tiempos de espera, retorno y promedios comparativos (sin cambio de contexto hardware ni interrupciones de temporizador).
- **Hilos, sincronización y deadlocks (`threads/`, `deadlock/`):** Hilos cooperativos por *callbacks* (máx. 8, sin multitarea apropiativa), `KernelMutex` con propiedad estricta, `KernelSemaphore` acotado, comparación observable de contador compartido sin protección (*race condition*) vs protegido, y detector de interbloqueos `Work`/`Finish` (máx. 4 procesos × 4 recursos) con matrices y escenario de recuperación.
- **Memoria, E/S y sistema de archivos (`memory/`, `io/`, `filesystem/`):** Paginación virtual simulada con 16 páginas, 4 marcos físicos, reemplazo **FIFO**, visualización de tabla de marcos y acceso página a página (`access`); búferes circulares (*ring buffers*) de E/S de 128 bytes (`127` bytes útiles + `'\0'`) en RAM y sistema de archivos volátil en RAM (máx. 8 archivos).

## Estructura del Repositorio

```text
miniOS/
├── boot/           # Arranque NASM Multiboot 1 y configuración de GRUB
├── kernel/         # kernel_main(), driver VGA (0xB8000) y espejo COM1
├── include/        # Cabeceras base (common.h, kernel.h, terminal.h)
├── shell/          # Teclado PS/2 LatAm e intérprete de 21 comandos
├── process/        # Gestión de PCBs, estados y planificadores FCFS / RR
├── threads/        # Hilos cooperativos, mutex, semáforos y demos reportables
├── deadlock/       # Algoritmo de detección de interbloqueos (Work/Finish)
├── memory/         # Simulación de memoria virtual, marcos y reemplazo FIFO
├── io/             # Búferes circulares lógicos de entrada/salida en RAM
├── filesystem/     # Sistema de archivos virtual volátil en RAM
├── tests/          # Pruebas unitarias (host) y prueba integral QEMU (qemu_test.py)
├── docs/           # Guía de demo, Informe Técnico, Manual e Informe de Pruebas
├── linker.ld       # Script de enlazado ELF 32-bit en 1M
└── Makefile        # Compilación freestanding, validación Multiboot, ISO y tests
```

## Requisitos

- `gcc` con soporte 32 bits (`-m32`)
- `nasm`
- GNU `ld` (`binutils`)
- `grub-file` y `grub-mkrescue` (`grub-pc-bin` / `grub-common`)
- `xorriso`
- `qemu-system-i386`
- `make` y `python3` (para pruebas automatizadas en QEMU)

## Compilación, Ejecución y Pruebas

```bash
# Limpiar, compilar el kernel freestanding (-m32 -Werror), validar Multiboot y generar ISO
make clean && make

# Verificar manualmente cabecera Multiboot 1
grub-file --is-x86-multiboot build/kernel.elf

# Ejecutar en QEMU (ventana VGA interactiva)
make run

# Ejecutar batería completa: pruebas unitarias en host + pruebas integrales en QEMU
make test
# O por separado:
make test-unit
make test-qemu
```

## Comandos de la Shell (21 comandos)

| Comando | Sintaxis | Descripción | Ejemplo |
| :--- | :--- | :--- | :--- |
| `help` | `help` | Lista todos los comandos agrupados por módulo | `help` |
| `clear` | `clear` | Limpia la pantalla VGA | `clear` |
| `about` | `about` | Muestra información general de miniOS | `about` |
| `ps` | `ps` | Lista procesos activos en columnas alineadas | `ps` |
| `run` | `run <nombre> [arrival] [burst]` | Crea un proceso y registra su ráfaga (defecto `0`, `4`) | `run P1 0 5` |
| `kill` | `kill <pid>` | Termina el proceso indicado por PID | `kill 2` |
| `sched` | `sched <fcfs\|rr> [quantum]` | Ejecuta FCFS o RR (defecto `q=2`) y muestra promedios `WAIT`/`TAT` | `sched rr 2` |
| `threads` | `threads` | Compara contador compartido sin protección vs con `KernelMutex` | `threads` |
| `sync` | `sync` | Valida `KernelMutex`, `KernelSemaphore` y contador protegido | `sync` |
| `deadlock` | `deadlock` | Muestra escenario seguro, matrices/ciclo circular y recuperación | `deadlock` |
| `mem` | `mem` | Muestra estadísticas de paginación y tabla de los 4 marcos físicos | `mem` |
| `paging` | `paging` | Lista tabla de páginas asignadas y su marco asignado | `paging` |
| `alloc` | `alloc <n>` | Reserva `n` páginas contiguas y las accede (muestra hit/fault/FIFO) | `alloc 5` |
| `access` | `access <pagina>` | Accede a una página individual para observar hit, fallo o desalojo FIFO | `access 0` |
| `free` | `free <inicio> <n>` | Libera `n` páginas contiguas desde `inicio` | `free 0 5` |
| `io` | `io <texto>` | Envía, lee y recupera texto mediante los búferes circulares de E/S | `io hola miniOS` |
| `ls` | `ls` | Lista archivos en RAM y su tamaño en bytes | `ls` |
| `touch` | `touch <nombre>` | Crea un archivo vacío en el FS virtual | `touch notas.txt` |
| `write` | `write <nombre> <contenido>` | Sobrescribe el contenido de un archivo existente | `write notas.txt hola` |
| `cat` | `cat <nombre>` | Muestra el contenido de un archivo | `cat notas.txt` |
| `rm` | `rm <nombre>` | Elimina un archivo del FS virtual | `rm notas.txt` |

## Documentación y Entregables

- [docs/INFORME_TECNICO.md](docs/INFORME_TECNICO.md) — Informe técnico completo del proyecto (16 capítulos).
- [docs/MANUAL_USUARIO.md](docs/MANUAL_USUARIO.md) — Manual de instalación, compilación y uso.
- [docs/INFORME_PRUEBAS.md](docs/INFORME_PRUEBAS.md) — Matriz de pruebas reproducibles y experimentos cuantitativos.
- [docs/GUIA_DEMO.md](docs/GUIA_DEMO.md) — Guion paso a paso para la demostración en QEMU.

## Equipo y División de Módulos

- **Renato:** `boot/`, `kernel/`, `shell/`, `Makefile`, `linker.ld` — arranque, VGA/COM1, teclado LatAm, Shell e integración.
- **Christopher:** `process/` — tabla PCB, estados, asignación de PID y planificadores FCFS / Round Robin.
- **Santiago:** `threads/`, `deadlock/` — hilos cooperativos, mutex, semáforos y algoritmo de detección de deadlocks.
- **Jose:** `memory/`, `io/`, `filesystem/` — paginación FIFO simulada, búferes circulares de E/S y sistema de archivos en RAM.

## Limitaciones Conocidas

- No existe asignador dinámico (`malloc`/`free`), interrupciones de hardware (IDT/PIC/PIT) ni cambio de contexto a nivel de CPU.
- La paginación no configura tablas de páginas reales en hardware ni habilita la MMU x86 (`CR3`/`CR0.PG`).
- El sistema de archivos y los búferes de E/S residen únicamente en RAM y son volátiles al reiniciar QEMU.
