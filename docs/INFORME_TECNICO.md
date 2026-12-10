# Informe Técnico — miniOS

**Proyecto Final — Sistemas Operativos**  
**Arquitectura:** x86 32 bits (`i386`) · **Lenguajes:** C (`gnu99` *freestanding*) y NASM Assembly · **Entorno:** QEMU + GRUB Multiboot 1  
**Equipo:** Renato, Christopher (RupaRupa), Santiago y Jose (Winki)

---

## 1. Introducción y Objetivos

El presente informe describe el diseño, implementación y validación de **miniOS**, un mini sistema operativo educativo de 32 bits ejecutable en QEMU mediante una imagen ISO arrancable por GRUB.

El objetivo principal no es construir un sistema operativo comercial, sino **demostrar mediante componentes funcionales y verificables** los nueve requisitos fundamentales del curso de Sistemas Operativos:
1. Kernel y proceso de arranque (Boot).
2. Shell con comandos propios.
3. Gestión de procesos y PCB.
4. Planificación de CPU.
5. Threads y sincronización.
6. Gestión de memoria y paginación.
7. Manejo de entrada/salida (E/S).
8. Sistema de archivos virtual.
9. Detección y gestión de deadlocks.

Todo componente documenta explícitamente su alcance real frente a hardware emulado y simulaciones por software dentro del kernel.

---

## 2. Marco Teórico

- **Arranque Multiboot y modo protegido:** GRUB carga el binario ELF del kernel en la dirección física `0x100000` (1 MiB) con el procesador ya en modo protegido de 32 bits y valida la cabecera Multiboot 1 (`0x1BADB002`).
- **Proceso y PCB (Process Control Block):** Estructura que almacena identidad (`pid`), estado del ciclo de vida (`NEW`, `READY`, `RUNNING`, `BLOCKED`, `TERMINATED`) y métricas temporales (`arrival_time`, `burst_time`, `remaining_time`, `waiting_time`, `turnaround_time`).
- **Planificación de CPU:**
  - **FCFS (First-Come, First-Served):** ordena por tiempo de llegada (desempate por menor PID) sin expulsión.
  - **Round Robin (RR):** asigna rodajas de tiempo (`quantum`) en cola circular, garantizando alternancia justa entre procesos listos.
- **Hilos y sincronización:** Múltiples flujos lógicos que comparten memoria. Sin exclusión mutua, las operaciones no atómicas de lectura-modificación-escritura producen condiciones de carrera (*race conditions*). `Mutex` (propiedad estricta) y `Semáforo contador` acotan el acceso a la sección crítica.
- **Memoria virtual y reemplazo FIFO:** División en páginas virtuales y marcos físicos; ante fallo de página sin marcos libres, FIFO desaloja la página cargada hace más tiempo (`loaded_at` mínimo).
- **Búferes circulares de E/S y sistema de archivos en RAM:** Anillos con índices `head`/`tail` para desacoplar productores/consumidores sin fragmentación lineal, y tabla de archivos en memoria para operaciones CRUD.
- **Interbloqueos (Deadlocks):** Condición en la que un conjunto de procesos queda bloqueado mutuamente esperando recursos retenidos por otros del mismo conjunto. Se detecta buscando procesos incapaces de completar sus solicitudes (`Request <= Work`) y se resuelve mediante expropiación/liberación de víctima.

---

## 3. Arquitectura del miniOS

miniOS sigue una **arquitectura monolítica modular *freestanding*** en la que cada subsistema expone su interfaz pública mediante archivos `.h` y la Shell actúa como consumidor único para despachar órdenes al usuario:

```text
+-------------------------------------------------------------------+
|                         Shell (21 comandos)                       |
|                shell/shell.c  |  shell/keyboard.c                 |
+-------------------------------------------------------------------+
|  process/   |   threads/   |  deadlock/  |  memory/  | io/ | fs/  |
| PCB,FCFS,RR | TCB,Mutex,Sem| Work/Finish | Pag,FIFO  | Ring| RAMFS|
+-------------------------------------------------------------------+
|          Kernel y Drivers: kernel/kernel.c, kernel/terminal.c     |
|        VGA 0xB8000 (80x25) + cursor HW + Puerto Serie COM1 0x3F8  |
+-------------------------------------------------------------------+
|          Arranque: boot/boot.asm (Multiboot 1) + linker.ld        |
+-------------------------------------------------------------------+
|                 Emulación: QEMU (qemu-system-i386) + GRUB         |
+-------------------------------------------------------------------+
```

Regla arquitectónica clave: los módulos lógicos (`process/`, `threads/`, `deadlock/`, `memory/`, `io/`, `filesystem/`) **no dependen de VGA ni de `terminal.h`**, devolviendo códigos o estructuras de reporte. Esto permite compilarlos y probarlos tanto dentro del kernel de 32 bits como en pruebas unitarias de anfitrión.

---

## 4. Herramientas y Tecnologías

| Herramienta / Tecnología | Uso en miniOS |
| :--- | :--- |
| **C (`-m32 -std=gnu99 -ffreestanding -Werror`)** | Implementación de todos los subsistemas del kernel sin biblioteca estándar (`libc`). |
| **NASM (`-f elf32`)** | Punto de entrada de arranque Multiboot 1 e inicialización de pila (`boot/boot.asm`). |
| **GNU LD (`-m elf_i386`)** | Enlazado del binario `build/kernel.elf` en `0x100000` mediante `linker.ld`. |
| **GRUB (`grub-file`, `grub-mkrescue`) + `xorriso`** | Validación Multiboot 1 y empaquetado de `build/minios.iso`. |
| **QEMU (`qemu-system-i386`)** | Emulación x86 de 32 bits (128 MiB RAM) para ejecución interactiva y automática. |
| **GNU Make y Python 3** | Automatización de compilación, pruebas unitarias y pruebas integrales (`make test`). |
| **Git** | Control de versiones con ramas por módulo e integración en `feature/integracion-final`. |

Definiciones independientes de plataforma (`INT_MAX`, `UINT_MAX`, `u8`, `u16`, `u32`, `s32`) se centralizan en [include/common.h](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/include/common.h) para evitar dependencias con cabeceras de glibc del anfitrión al compilar con `-m32 -ffreestanding`.

---

## 5. Implementación del Kernel y Boot

- **Arranque ([boot/boot.asm](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/boot/boot.asm)):**
  - Define sección `.multiboot` alineada a 4 bytes con `MB_MAGIC = 0x1BADB002`, `MB_FLAGS = 0x00000003` y checksum complementario.
  - Reserva una pila de 16 KiB (`16384` bytes) alineada a 16 bytes en `.bss`.
  - `_start` deshabilita interrupciones (`cli`), posiciona `esp` en `stack_top` alineado a 16 bytes, limpia `ebp` y llama a `kernel_main()`.
- **Enlazado ([linker.ld](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/linker.ld)):**
  - Ubica `.multiboot` al inicio a partir de `1M` (`0x100000`), seguido de `.text`, `.rodata`, `.data` y `.bss` alineados a 4 KiB.
- **Inicialización ([kernel/kernel.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/kernel/kernel.c)):**
  - `kernel_main()` inicializa en orden: `terminal_initialize()`, `process_init()`, `threads_init()`, `memory_init()`, `io_init()`, `filesystem_init()` y `shell_initialize()`; imprime el estado `[OK]` de cada subsistema y transfiere el control a `shell_run()`.
- **Controlador de pantalla y puerto serie ([kernel/terminal.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/kernel/terminal.c)):**
  - Escribe caracteres y atributo `0x07` directamente en `0xB8000` (80×25).
  - Soporta salto de línea (`\n`), desplazamiento vertical (*scroll*) al llenar las 25 filas y retroceso multilínea (`\b`) retrocediendo a `(row - 1, 79)` cuando `column == 0`.
  - Actualiza el cursor hardware VGA vía puertos `0x3D4`/`0x3D5` y espeja la salida por el puerto serie `COM1` (`0x3F8`) tras comprobar presencia UART mediante prueba de *loopback*.

---

## 6. Implementación de la Shell

- **Controlador de teclado ([shell/keyboard.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/shell/keyboard.c)):**
  - Lectura directa por *polling* de puertos PS/2 (`0x64` estado, `0x60` código de rastreo).
  - Mapa español Latinoamérica en codificación **CP437**: soporte de Shift, Caps Lock (solo sobre letras), `AltGr + Q = @` (`0xE0 0x38`), tecla muerta `´`/`¨` para vocales acentuadas y `ü`/`Ü`, `Backspace (0x0E)` y descarte seguro de secuencias extendidas `0xE0`/`0xE1`.
  - Lectura complementaria opcional desde `COM1` (`0x3F8` cuando LSR bit 0 está activo) para automatización de pruebas en QEMU sin afectar el teclado PS/2.
- **Intérprete de comandos ([shell/shell.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/shell/shell.c)):**
  - Búfer de línea `SHELL_INPUT_SIZE = 128`, tokenizador `tokenize_line()` que preserva espacios en el argumento final de `io` y `write`, y despacho de **21 comandos** agrupados en Base, Process, Sync, Memory, I/O y FS.
  - Conversión de enteros con detección de desbordamiento (`parse_uint`) y formato en columnas alineadas (`cmd_ps`).

---

## 7. Gestión de Procesos y Planificación de CPU

Implementado en [process/process.h](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/process/process.h) y [process/process.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/process/process.c).

- **PCB (`ProcessInfo`):** hasta `PROCESS_MAX_COUNT = 16` ranuras estáticas reutilizables, nombres de hasta 31 caracteres, PIDs monotónicos crecientes desde `1` (`INT_MAX` protegido).
- **Máquina de estados:** `NEW`, `READY`, `RUNNING`, `BLOCKED`, `TERMINATED`, validada por `valid_transition()`.
- **Planificadores deterministas:**
  - `process_schedule_fcfs()`: ordena procesos activos (`READY`/`RUNNING`, `burst_time > 0`) por `(arrival_time, pid)`, avanza reloj en huecos inactivos de CPU y calcula `start_time`, `completion_time`, `waiting_time` y `turnaround_time`.
  - `process_schedule_rr(quantum)`: cola circular con llegada ordenada antes de reencolar el proceso que agota su quantum.
- **Salida en Shell (`sched`):** hasta 128 rodajas (`Execution slices`), tabla `ps` actualizada y promedios en punto fijo (`avg_wait`, `avg_tat`).

*Alcance:* simulación lógica determinista de PCB y planificación sobre métricas registradas; no realiza cambio de contexto de registros CPU ni expulsión por interrupción del temporizador PIT.

---

## 8. Threads y Sincronización

Implementado en [threads/threads.h](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/threads/threads.h), [threads/threads.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/threads/threads.c), [threads/sync.h](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/threads/sync.h), [threads/sync.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/threads/sync.c) y [threads/demo.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/threads/demo.c).

- **Hilos cooperativos:** hasta `THREAD_MAX_COUNT = 8` TCBs con `tid`, `state` (`THREAD_READY`, `THREAD_RUNNING`, `THREAD_BLOCKED`, `THREAD_TERMINATED`), *callback* `ThreadStep` y `context`. `threads_run(max_rounds)` ejecuta un paso por ronda y respeta `THREAD_BLOCKED` mediante `thread_set_state()`.
- **Sincronización:**
  - `KernelMutex`: `locked` y `owner_tid`; únicamente el hilo propietario puede liberar el recurso (`mutex_unlock`).
  - `KernelSemaphore`: semáforo contador acotado por `max_value` (`semaphore_wait`, `semaphore_signal`).
- **Demostración observable (`threads` y `sync`):**
  - Dos hilos cooperativos realizan 5 incrementos cada uno divididos en fase de lectura (`cached = *counter`) con cesión de turno y fase de escritura (`*counter = cached + 1`).
  - **Sin protección:** ambos leen el mismo valor antes de escribir, perdiendo 5 de 10 incrementos (`actual=5`, `lost=5`).
  - **Con `KernelMutex` o semáforo binario:** el segundo hilo detecta el recurso ocupado y cede turno sin entrar a la sección crítica (`actual=10`, `lost=0`, `contentions=9`).

*Alcance:* concurrencia cooperativa intercalada por pasos; no existe paralelismo hardware multinúcleo ni primitivas atómicas sobre interrupciones.

---

## 9. Gestión de Memoria y Paginación

Implementado en [memory/memory.h](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/memory/memory.h) y [memory/memory.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/memory/memory.c).

- **Parámetros:** `MEMORY_MAX_PAGES = 16` páginas virtuales (`0..15`), `MEMORY_FRAME_COUNT = 4` marcos físicos (`0..3`), `MEMORY_PAGE_SIZE = 256` bytes simbólicos.
- **Estructuras:** `PageEntry` (`allocated`, `present`, `frame_index`) y `FrameEntry` (`occupied`, `page_index`, `loaded_at`).
- **Operaciones:** asignación contigua *first-fit* (`memory_alloc_pages`), liberación validada (`memory_free_pages`) y traducción/acceso (`memory_access`) con reemplazo **FIFO** seleccionando el marco ocupado con menor `loaded_at`.
- **Visibilidad en Shell:** `mem` muestra contadores (`allocated`, `resident`, `free_frames`, `faults`, `replacements`) y el estado de los 4 marcos (`[F0:P4 t=5] ...`); `alloc <n>` y `access <p>` muestran si cada acceso fue `[HIT]`, `[FAULT, loaded]` o `[FAULT, FIFO evict page X]`.

*Alcance:* simulación en tablas de software; no habilita paginación hardware x86 (`CR3`, `CR0.PG`) ni manejador `#PF`.

---

## 10. Manejo de E/S

- **E/S hardware en QEMU:** salida por memoria VGA (`0xB8000`), puerto serie `COM1` (`0x3F8`) y entrada por controlador PS/2 (`0x60`/`0x64`).
- **Subsistema lógico ([io/io.h](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/io/io.h), [io/io.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/io/io.c)):**
  - Dos búferes circulares (*ring buffers*) independientes de `128` bytes (`127` bytes útiles) para entrada y salida.
  - Rechazo atómico: antes de escribir, verifica `len <= IO_MAX_DATA_LEN - count`, evitando mutaciones parciales ante desbordamiento.
  - `io_get_output` consume los bytes del anillo de salida, permitiendo tráfico continuo ilimitado sin reiniciar el subsistema.

---

## 11. Sistema de Archivos Virtual

Implementado en [filesystem/filesystem.h](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/filesystem/filesystem.h) y [filesystem/filesystem.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/filesystem/filesystem.c).

- **Capacidad:** hasta `FS_MAX_FILES = 8` archivos en `file_table`, nombre de hasta `23` caracteres (`FS_NAME_SIZE = 24`) y contenido textual de hasta `127` bytes (`FS_FILE_SIZE = 128`).
- **Operaciones CRUD:** `filesystem_create` (`touch`), `filesystem_write` (`write`), `filesystem_read` (`cat`), `filesystem_delete` (`rm`), `filesystem_list` (`ls`) y `filesystem_exists`.
- **Integridad y errores:** rechaza nombres nulos/vacíos/duplicados, exceso de capacidad de tabla o tamaño de archivo, y lecturas/escrituras sobre archivos inexistentes.

*Alcance:* almacenamiento volátil plano en RAM estática; los datos no persisten tras reiniciar QEMU.

---

## 12. Detección y Gestión de Deadlocks

Implementado en [deadlock/deadlock.h](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/deadlock/deadlock.h), [deadlock/deadlock.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/deadlock/deadlock.c) y [threads/demo.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/threads/demo.c).

- **Modelo (`DeadlockSystem`):** matrices `allocation[4][4]`, `request[4][4]` y vector `available[4]` para hasta `DEADLOCK_MAX_PROCESSES = 4` procesos y `DEADLOCK_MAX_RESOURCES = 4` tipos de recurso.
- **Algoritmo (`deadlock_detect`):**
  1. Inicializa `Work = Available` y `Finish[i] = true` para procesos sin recursos retenidos (`Allocation[i] == 0`).
  2. Busca iterativamente un proceso con `!Finish[i]` y `Request[i] <= Work`; si existe, suma `Allocation[i]` a `Work` y marca `Finish[i] = true`.
  3. Los procesos con `!Finish[i]` al converger se devuelven como interbloqueados.
- **Demostración (`deadlock`):** muestra el caso seguro (`deadlocked=0`), el bloqueo circular entre `P0` y `P1` con sus matrices (`P0->R1->P1->R0->P0`, `P2` libre) y la **recuperación** expropiando los recursos de `P0` para liberar `R0` y volver a estado seguro (`deadlocked=0`).

---

## 13. Pruebas y Experimentos

El sistema cuenta con dos niveles de validación automatizada mediante `make test`:
1. **Pruebas unitarias en anfitrión (`make test-unit`):** `process_test.c` (53 comprobaciones), `santiago_test.c`, `jose_dia2_test.c` (54 comprobaciones) y `jose_test.c`.
2. **Pruebas integrales en QEMU (`make test-qemu`):** `tests/qemu_test.py` arranca `build/minios.iso` en `qemu-system-i386` por puerto serie y verifica automáticamente los 9 requisitos.

El detalle completo de fichas, trazas y experimentos cuantitativos se encuentra en [docs/INFORME_PRUEBAS.md](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/docs/INFORME_PRUEBAS.md).

---

## 14. Resultados y Discusión

- **Compilación estricta:** los 12 archivos fuente del kernel compilan con `-m32 -ffreestanding -Wall -Wextra -Werror` y enlace limpio en `1M`.
- **Comparativa FCFS vs Round Robin (`P1(0,5)`, `P2(1,3)`, `P3(2,2)`):** FCFS obtiene menor tiempo promedio de espera (`3.33` vs `4.00`) y retorno (`6.67` vs `7.33`), mientras que Round Robin (`q=2`) reduce el tiempo de retorno del proceso corto `P3` de `8` a `4`.
- **Concurrencia:** la intercalación sin exclusión mutua pierde el 50% de las actualizaciones (`5/10`), mientras que `KernelMutex` y `KernelSemaphore` preservan el `10/10` con `9` contenciones registradas.
- **Paginación FIFO:** al asignar 5 páginas en 4 marcos y acceder secuencialmente más `access 0` y `access 2`, se observan `6` fallos de página, `2` reemplazos FIFO (`page 0` y luego `page 1`) y `1` acierto (`page 2`).

---

## 15. Conclusiones

1. miniOS cumple funcionalmente con los **9 requisitos obligatorios** de la consigna, ejecutándose de forma estable sobre QEMU desde una imagen ISO Multiboot 1.
2. El desacople de los módulos lógicos respecto al controlador VGA permitió validar la lógica tanto en pruebas unitarias de anfitrión como en ejecución real dentro de QEMU.
3. Hacer observables las matrices de deadlock, las tablas de marcos FIFO, los promedios de planificación y la pérdida real de actualizaciones en condiciones de carrera transforma las demostraciones de la Shell en evidencia directa de los conceptos teóricos del curso.
4. La documentación refleja con exactitud qué partes corresponden a hardware emulado (arranque Multiboot, VGA, PS/2, COM1) y qué partes constituyen simulaciones educativas en RAM.

---

## 16. Referencias Bibliográficas

1. Silberschatz, A., Galvin, P. B., & Gagne, G. *Operating System Concepts* (10th ed.). Wiley.
2. Tanenbaum, A. S., & Bos, H. *Modern Operating Systems* (4th ed.). Pearson.
3. OSDev Wiki — *Bare Bones*, *Multiboot 1 Specification*, *PS/2 Keyboard*, *VGA Text Mode*, *Serial Ports*.
4. GNU GRUB Manual — *Multiboot Specification version 0.6.96*.
