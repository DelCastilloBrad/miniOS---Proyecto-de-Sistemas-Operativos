# Guía de Demostración — miniOS

Guion paso a paso para demostrar en QEMU los 9 requisitos del sistema operativo educativo mediante la Shell interactiva.

## 0. Preparación, Pruebas y Arranque

```bash
make clean && make
make test
make run
```

Al iniciar en QEMU, la pantalla VGA (y el puerto serie `COM1` si se redirige) muestra los mensajes `[OK]` de inicialización y el prompt:

```text
miniOS>
```

---

## 1. Comandos Base

```text
help
about
```

- **Resultado esperado:** `help` lista los 21 comandos agrupados por módulo; `about` muestra la arquitectura `x86 32-bit (GRUB Multiboot 1)`, lenguaje `C GNU99 freestanding and NASM` y versión `1.0.0`.

---

## 2. Procesos y Planificación (FCFS y Round Robin)

Registrar los 3 procesos de referencia (`P1(0,5)`, `P2(1,3)`, `P3(2,2)`):

```text
run P1 0 5
run P2 1 3
run P3 2 2
ps
```

- **Salida esperada (`ps`):** 3 procesos activos (`PID 1`, `2`, `3`) en estado `READY` en columnas alineadas con sus valores `ARR` y `BURST`.

### 2.1 Planificación FCFS

```text
sched fcfs
```

- **Salida esperada:**
  - `Execution slices: P1:0-5, P2:5-8, P3:8-10`
  - Métricas:
    - `P1`: `WAIT=0`, `TAT=5`
    - `P2`: `WAIT=4`, `TAT=7`
    - `P3`: `WAIT=6`, `TAT=8`
  - `Averages (FCFS): processes=3 avg_wait=3.33 avg_tat=6.67`

### 2.2 Planificación Round Robin (`quantum = 2`)

```text
sched rr 2
```

- **Salida esperada:**
  - `Execution slices: P1:0-2, P2:2-4, P3:4-6, P1:6-8, P2:8-9, P1:9-10`
  - Métricas:
    - `P1`: `WAIT=5`, `TAT=10`
    - `P2`: `WAIT=5`, `TAT=8`
    - `P3`: `WAIT=2`, `TAT=4`
  - `Averages (RR q=2): processes=3 avg_wait=4.00 avg_tat=7.33`

### 2.3 Terminación de procesos

```text
kill 2
ps
```

- **Salida esperada:** `Terminated PID 2` y `ps` muestra únicamente `PID 1` y `PID 3`.

---

## 3. Hilos Cooperativos, Sincronización y Deadlocks

```text
threads
sync
deadlock
```

- **Salidas esperadas:**
  - `threads`: compara 2 hilos × 5 incrementos (`expected=10`):
    - `[Unprotected] actual=5 lost=5 (race condition)`
    - `[KernelMutex] actual=10 lost=0 contentions=9`
    - `[OK] Threads demo passed (protected counter=10).`
  - `sync`: muestra propiedad de `KernelMutex`, límites de `KernelSemaphore(init=1,max=2)` y contador protegido por semáforo binario (`actual=10 contentions=9`).
  - `deadlock`: muestra escenario seguro (`deadlocked=0 -> SAFE`), matrices `Avail`, `Alloc` y `Req` del caso circular (`Detected (2): P0 P1 (P0->R1->P1->R0->P0)`) y recuperación liberando `P0` (`deadlocked=0 -> SAFE`).

---

## 4. Memoria Virtual, Tabla de Marcos y Reemplazo FIFO

```text
mem
alloc 5
access 0
access 2
paging
free 0 5
mem
```

- **Salidas esperadas:**
  - `mem` inicial: `allocated=0/16 resident=0 free_frames=4 faults=0 replacements=0` y `Frames: [F0:FREE] [F1:FREE] [F2:FREE] [F3:FREE]`.
  - `alloc 5`: carga páginas `0..3` en marcos `0..3` (`[FAULT, loaded]`) y al acceder a `page 4` produce reemplazo FIFO sobre `page 0`:
    - `access page 4 -> frame 0 [FAULT, FIFO evict page 0]`
    - `Frames: [F0:P4 t=5] [F1:P1 t=2] [F2:P2 t=3] [F3:P3 t=4]`
  - `access 0`: desaloja `page 1` (`[FAULT, FIFO evict page 1]`), `faults=6 replacements=2`.
  - `access 2`: acierto en memoria (`[HIT]`), `faults` se mantiene en `6`.
  - `paging`: muestra `Page 0` (`present=1 frame=1`), `Page 1` (`present=0 frame=-1`), `Page 2..4` residentes.
  - `free 0 5` y `mem`: libera las 5 páginas y restaura `allocated=0/16 resident=0 free_frames=4` y todos los marcos en `FREE`.

---

## 5. Entrada/Salida Circular y Sistema de Archivos en RAM

```text
io hola miniOS desde QEMU
io segunda prueba circular
touch notas.txt
write notas.txt prueba de sistema
ls
cat notas.txt
rm notas.txt
ls
```

- **Salidas esperadas:**
  - Primer `io`: `IO output (20 bytes): hola miniOS desde QEMU` y `IO ring: in=0/127 out=0/127 total_in=20 total_out=20`.
  - Segundo `io`: consume y envuelve el búfer circular sin errores (`total_in=42 total_out=42`).
  - `touch notas.txt`: `Created file 'notas.txt'.`
  - `write notas.txt prueba de sistema`: `Updated file 'notas.txt'.`
  - `ls`: `notas.txt (17 bytes)`
  - `cat notas.txt`: `prueba de sistema`
  - `rm notas.txt`: `Deleted file 'notas.txt'.`
  - `ls`: `Filesystem is empty.`

```text
clear
```
