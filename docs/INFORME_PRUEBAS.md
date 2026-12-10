# Informe de Pruebas y Experimentos — miniOS

Registro reproducible de pruebas unitarias, validación integral en QEMU y experimentos cuantitativos correspondientes a la rama `feature/integracion-final`.

---

## 1. Configuración Reproducible

- **Entorno de pruebas:** Ubuntu x86-64, GCC 13.3.0 (`-m32 -std=gnu99 -ffreestanding -Wall -Wextra -Werror`), NASM, GNU LD (`elf_i386`), GRUB (`grub-file`, `grub-mkrescue`), `xorriso`, QEMU `qemu-system-i386` (128 MiB RAM).
- **Comandos de ejecución:**
  ```bash
  make clean && make test
  ```
  Ejecuta:
  1. `make test-unit`: 4 binarios de pruebas unitarias en anfitrión (`process_test`, `santiago_test`, `jose_dia2_test`, `jose_test`).
  2. `make iso`: compilación completa de `build/kernel.elf`, validación `grub-file --is-x86-multiboot` y empaquetado de `build/minios.iso`.
  3. `make test-qemu`: ejecución automatizada de [tests/qemu_test.py](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/tests/qemu_test.py) sobre `qemu-system-i386` vía puerto serie `COM1` verificando los 9 requisitos.

---

## 2. Resumen de Resultados

| Suite / Verificación | Casos / Comprobaciones | Estado |
| :--- | :---: | :--- |
| [tests/process_test.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/tests/process_test.c) | 53 comprobaciones (`[OK]`) | **APROBADO (53/53)** |
| [tests/santiago_test.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/tests/santiago_test.c) | Threads, Sync, Deadlock + Reportes + 3 demos | **APROBADO (100%)** |
| [tests/jose_dia2_test.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/tests/jose_dia2_test.c) | 54 comprobaciones (`[OK]`, incl. anillo circular) | **APROBADO (54/54)** |
| [tests/jose_test.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/tests/jose_test.c) | Memoria, E/S y FS básicos | **APROBADO (100%)** |
| Compilación kernel `-m32 -Werror` + `grub-file` | 12 fuentes C + `boot.asm` + `kernel.elf` Multiboot 1 | **APROBADO** |
| [tests/qemu_test.py](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/tests/qemu_test.py) en QEMU | 9 bloques de requisitos (27 comandos reales) | **APROBADO (9/9)** |
| Verificación PS/2 `sendkey` + `\b` multilínea en VGA | Lectura directa de `0xB8000` vía QEMU `pmemsave` | **APROBADO** |

---

## 3. Matriz de Pruebas Reproducibles (10 Escenarios del Plan)

### P01 — Arranque y Kernel
- **Objetivo:** Verificar carga Multiboot 1, inicialización de subsistemas y disponibilidad de la Shell.
- **Procedimiento:** `make run` o `python3 tests/qemu_test.py`.
- **Resultado esperado y obtenido:** Imprime los 7 mensajes `[OK]` (`Kernel`, `VGA terminal`, `Process manager`, `Threads manager`, `Memory, IO & Filesystem`, `Keyboard driver`, `Shell`) y muestra el prompt `miniOS> `.

### P02 — Shell y Teclado PS/2 (incl. retroceso multilínea)
- **Objetivo:** Verificar despacho de comandos y edición correcta con `\b` al cruzar el límite de 80 columnas.
- **Procedimiento:** Ejecutar `help`, `about` y escribir en QEMU vía `sendkey` una línea >80 caracteres, retroceder con `Backspace` y confirmar con `Enter`.
- **Resultado obtenido:** `help` lista los 21 comandos; la prueba PS/2 confirmó retroceso de fila 13 a fila 12 en `0xB8000` y ejecución correcta (`IO output (68 bytes)`).

### P03 — Procesos, PCB y Estados
- **Objetivo:** Validar unicidad de PID, capacidad (16), transiciones válidas/inválidas y `kill`.
- **Procedimiento:** `process_test` + en Shell: `run P1 0 5`, `run P2 1 3`, `run P3 2 2`, `kill 2`, `ps`.
- **Resultado obtenido:** `PID=1, 2, 3` únicos; `kill 2` imprime `Terminated PID 2` y `ps` lista únicamente `P1` y `P3` en columnas alineadas.

### P04 — Planificación FCFS y Round Robin
- **Objetivo:** Validar orden FCFS, alternancia por quantum en RR y promedios de espera/retorno.
- **Procedimiento:** Con `P1(0,5)`, `P2(1,3)`, `P3(2,2)` ejecutar `sched fcfs` y `sched rr 2`.
- **Resultado obtenido:** Coincidencia exacta con cálculo teórico (ver Experimento 4.1).

### P05 — Threads y Condición de Carrera
- **Objetivo:** Evidenciar pérdida de actualizaciones sin exclusión mutua y corrección con `KernelMutex`.
- **Procedimiento:** Ejecutar `threads` en Shell.
- **Resultado obtenido:** `[Unprotected] actual=5 lost=5` vs `[KernelMutex] actual=10 lost=0 contentions=9`.

### P06 — Sincronización (Mutex y Semáforo)
- **Objetivo:** Validar propiedad estricta de `KernelMutex` y límites de `KernelSemaphore`.
- **Procedimiento:** Ejecutar `sync` en Shell.
- **Resultado obtenido:** Rechaza bloqueo concurrente de `T2` (`BUSY(1)`), rechaza desbloqueo ajeno (`DENIED(-1)`), valida límites `0..2` del semáforo y protege contador binario (`10/10`, `contentions=9`).

### P07 — Memoria Virtual y Reemplazo FIFO
- **Objetivo:** Observar fallos de página, tabla de marcos y desalojo FIFO al exceder 4 marcos físicos.
- **Procedimiento:** Ejecutar `mem`, `alloc 5`, `access 0`, `access 2`, `paging`, `free 0 5`, `mem`.
- **Resultado obtenido:** `alloc 5` desaloja `page 0`; `access 0` desaloja `page 1`; `access 2` produce `[HIT]`; `free 0 5` restaura `free_frames=4`.

### P08 — Entrada/Salida Circular
- **Objetivo:** Verificar flujo entrada -> lectura -> salida -> recuperación y envoltura circular sin saturación.
- **Procedimiento:** Ejecutar `io hola miniOS` seguido de `io segunda cadena` (y `jose_dia2_test` con bloques de 80 bytes).
- **Resultado obtenido:** Ambas órdenes devuelven exactamente la cadena ingresada (`total_in=25 total_out=25`) y las pruebas unitarias confirman rechazo atómico ante exceso (>127 bytes).

### P09 — Sistema de Archivos Virtual en RAM (CRUD)
- **Objetivo:** Comprobar ciclo completo crear/escribir/listar/leer/eliminar y manejo de errores.
- **Procedimiento:** `touch notas.txt`, `write notas.txt prueba de sistema`, `ls`, `cat notas.txt`, `cat missing.txt`, `rm notas.txt`, `ls`.
- **Resultado obtenido:** Integridad de los 17 bytes escritos vs leídos; `cat missing.txt` devuelve `Error: file not found.`; tras `rm`, `ls` muestra `Filesystem is empty.`.

### P10 — Detección y Recuperación de Deadlocks
- **Objetivo:** Distinguir escenario seguro de bloqueo circular, identificar procesos/recursos y validar recuperación.
- **Procedimiento:** Ejecutar `deadlock` en Shell.
- **Resultado obtenido:** `[1] Safe -> deadlocked=0`, `[2] Circular Wait -> Detected (2): P0 P1 (P0->R1->P1->R0->P0)` y `[3] Recovery (preempt P0) -> deadlocked=0`.

---

## 4. Experimentos Cuantitativos (Salidas Reales en QEMU)

### 4.1 Comparativa FCFS vs Round Robin (`q = 2`)
Carga de prueba: `P1 (arrival=0, burst=5)`, `P2 (arrival=1, burst=3)`, `P3 (arrival=2, burst=2)`.

| Algoritmo | Secuencia de Ejecución | `P1` (W / TAT) | `P2` (W / TAT) | `P3` (W / TAT) | Prom. Espera (`avg_wait`) | Prom. Retorno (`avg_tat`) |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| **FCFS** | `P1:0-5, P2:5-8, P3:8-10` | `0 / 5` | `4 / 7` | `6 / 8` | **3.33** | **6.67** |
| **RR (`q=2`)** | `P1:0-2, P2:2-4, P3:4-6, P1:6-8, P2:8-9, P1:9-10` | `5 / 10` | `5 / 8` | `2 / 4` | **4.00** | **7.33** |

**Conclusión:** FCFS minimiza la espera y retorno promedio en esta carga, pero castiga al proceso corto `P3` (`TAT=8`). Round Robin (`q=2`) reduce el retorno de `P3` a la mitad (`TAT=4`) a cambio de un ligero incremento en los promedios globales por alternancia.

### 4.2 Reemplazo FIFO (5 páginas virtuales en 4 marcos físicos)
Secuencia observada en QEMU con `alloc 5`, `access 0` y `access 2`:

| Paso | Operación | Resultado | Marcos `[F0, F1, F2, F3]` | Fallos acum. | Reemplazos |
| :---: | :--- | :--- | :--- | :---: | :---: |
| 1–4 | `alloc 5` (pág. `0..3`) | 4 `[FAULT, loaded]` | `P0, P1, P2, P3` | 4 | 0 |
| 5 | `alloc 5` (pág. `4`) | `[FAULT, FIFO evict page 0]` | `P4, P1, P2, P3` | 5 | 1 |
| 6 | `access 0` | `[FAULT, FIFO evict page 1]` | `P4, P0, P2, P3` | 6 | 2 |
| 7 | `access 2` | `[HIT]` en marco `2` | `P4, P0, P2, P3` | 6 | 2 |

### 4.3 Contador Compartido: Sin Protección vs `KernelMutex` vs Semáforo Binario
Carga: 2 hilos cooperativos × 5 incrementos (lectura -> cesión -> escritura), esperado = `10`.

| Escenario | Valor Esperado | Valor Obtenido | Actualizaciones Perdidas | Contenciones |
| :--- | :---: | :---: | :---: | :---: |
| **Sin protección** (`threads`) | `10` | `5` | `5` (50%) | `0` |
| **Con `KernelMutex`** (`threads`) | `10` | `10` | `0` (0%) | `9` |
| **Con Semáforo binario** (`sync`) | `10` | `10` | `0` (0%) | `9` |

### 4.4 Detección y Recuperación de Deadlock
Salida capturada en QEMU para `deadlock`:
```text
=== Deadlock Detection & Recovery ===
[1] Safe (2P, 1R): deadlocked=0 -> SAFE
[2] Circular Wait (3P, 2R):
  Avail=[0 0]
  P0: Alloc=[1 0] Req=[0 1]
  P1: Alloc=[0 1] Req=[1 0]
  P2: Alloc=[0 0] Req=[0 0]
  Detected (2): P0 P1 (P0->R1->P1->R0->P0)
[3] Recovery (preempt P0): Avail=[1 0] deadlocked=0 -> SAFE
[OK] Deadlock detection demo passed (safe + circular).
```

### 4.5 Integridad del Sistema de Archivos Virtual en RAM
- **Capacidad máxima:** 8 archivos (`f0..f7`), el 9.º archivo se rechaza con `-1`.
- **Reutilización de ranura:** tras eliminar `f0`, se permite crear `replacement`.
- **Integridad de datos:** escritura de `"prueba de sistema"` (17 bytes) y lectura exacta mediante `cat notas.txt`.
