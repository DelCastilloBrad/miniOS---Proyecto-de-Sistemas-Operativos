# Guía de Demostración — miniOS

Guion paso a paso para demostrar en QEMU los 9 requisitos del sistema operativo educativo mediante la Shell interactiva.

## 0. Preparación y Arranque

```bash
make clean && make
grub-file --is-x86-multiboot build/kernel.elf
make run
```

Al iniciar en QEMU, la pantalla VGA muestra los mensajes `[OK]` de inicialización (Kernel, VGA, Process, Threads, Memory/IO/Filesystem, Keyboard, Shell) y el prompt:

```text
miniOS>
```

---

## 1. Comandos Base

```text
help
about
```

- **Resultado esperado:** `help` lista los 20 comandos agrupados por módulo; `about` muestra la arquitectura `x86 32-bit (GRUB Multiboot 1)`, lenguaje `C GNU99 freestanding and NASM` y versión `1.0.0`.

---

## 2. Procesos y Planificación (FCFS y Round Robin)

Registrar los 3 procesos de referencia (`P1(0,5)`, `P2(1,3)`, `P3(2,2)`):

```text
run P1 0 5
run P2 1 3
run P3 2 2
ps
```

- **Salida esperada (`ps`):** 3 procesos activos (`PID 1`, `2`, `3`) en estado `READY` con sus valores `ARR` y `BURST`.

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
  - `threads`: `[OK] Threads demo passed (counter=10).`
  - `sync`: `[OK] Synchronization demo passed.`
  - `deadlock`: `[OK] Deadlock detection demo passed (safe + circular).`

---

## 4. Memoria Virtual y Reemplazo FIFO (5 páginas en 4 marcos)

```text
mem
alloc 5
paging
free 0 5
mem
```

- **Salidas esperadas:**
  - `mem` inicial: `allocated=0/16 resident=0 free_frames=4 faults=0 replacements=0`
  - `alloc 5`: reserva páginas `0..4` y las accede secuencialmente:
    - `page 0 -> frame 0`, `page 1 -> frame 1`, `page 2 -> frame 2`, `page 3 -> frame 3`
    - Al acceder a `page 4`, ocurre reemplazo FIFO sobre `page 0`: `page 4 -> frame 0`
    - Estadísticas finales: `allocated=5/16 resident=4 free_frames=0 faults=5 replacements=1`
  - `paging`: muestra `Page 0: present=0 frame=-1` y `Page 1..4` con `present=1` en marcos `1, 2, 3, 0`.
  - `free 0 5` y `mem`: libera las 5 páginas y restaura `allocated=0/16 resident=0 free_frames=4`.

---

## 5. Entrada/Salida y Sistema de Archivos en RAM

```text
io hola miniOS desde QEMU
touch notas.txt
write notas.txt prueba de sistema
ls
cat notas.txt
rm notas.txt
ls
```

- **Salidas esperadas:**
  - `io ...`: `IO output (20 bytes): hola miniOS desde QEMU`
  - `touch notas.txt`: `Created file 'notas.txt'.`
  - `write notas.txt prueba de sistema`: `Updated file 'notas.txt'.`
  - `ls`: `notas.txt (17 bytes)`
  - `cat notas.txt`: `prueba de sistema`
  - `rm notas.txt`: `Deleted file 'notas.txt'.`
  - `ls`: `Filesystem is empty.`

```text
clear
```
