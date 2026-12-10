# Manual de Instalación y Uso — miniOS

Guía práctica para compilar, probar y operar **miniOS** en QEMU sobre Linux (Ubuntu o WSL 2).

---

## 1. Requisitos del Sistema

### Hardware y sistema anfitrión
- Equipo x86-64 con Linux (Ubuntu 22.04/24.04 o superior) o Windows con Ubuntu en WSL 2 (con WSLg si deseas ventana gráfica VGA).
- Máquina virtual QEMU configurada para invitado `i386` con 128 MiB de RAM.

### Herramientas necesarias
- `gcc` (con soporte de compilación de 32 bits `-m32`)
- `nasm` (ensamblador x86)
- `binutils` (`ld` con soporte `elf_i386`)
- `grub-pc-bin` y `grub-common` (`grub-file`, `grub-mkrescue`)
- `xorriso` (generación de imagen ISO)
- `qemu-system-x86` (`qemu-system-i386`)
- `make` y `python3` (opcional para ejecutar `make test`)

---

## 2. Instalación de Dependencias (Ubuntu / Debian)

```bash
sudo apt update
sudo apt install -y build-essential nasm grub-pc-bin grub-common xorriso qemu-system-x86 make python3
```

*(Si tu sistema no permite compilar con `-m32` para pruebas de 32 bits en host, el kernel de miniOS evita cabeceras de glibc del host gracias a `include/common.h`, por lo que `gcc -m32 -ffreestanding` compilará directamente).*

---

## 3. Compilación y Verificación

Desde la raíz del repositorio:

```bash
# 1. Compilar kernel freestanding, verificar Multiboot 1 y generar build/minios.iso
make clean && make

# 2. (Opcional) Verificar manualmente la cabecera Multiboot 1
grub-file --is-x86-multiboot build/kernel.elf

# 3. Ejecutar pruebas automatizadas (unitarias + arranque/comandos en QEMU)
make test
```

Si `make test` finaliza correctamente, verás el resumen `ALL QEMU INTEGRATION TESTS PASSED (9/9 REQUIREMENTS).`

---

## 4. Ejecución de miniOS en QEMU

### Modo interactivo (ventana VGA)
```bash
make run
```
Equivalente directo:
```bash
qemu-system-i386 -cdrom build/minios.iso -m 128M -no-reboot -no-shutdown
```

### Modo consola serie (sin interfaz gráfica)
Útil para entornos sin servidor gráfico (SSH / terminal pura):
```bash
qemu-system-i386 -cdrom build/minios.iso -m 128M -no-reboot -no-shutdown -display none -serial stdio
```

Al iniciar correctamente aparece el encabezado `[OK]` de cada módulo y el prompt:
```text
miniOS>
```

---

## 5. Uso del Teclado (Distribución Español Latinoamérica)

El controlador PS/2 ([shell/keyboard.c](file:///home/ftgy/miniOS---Proyecto-de-Sistemas-Operativos/shell/keyboard.c)) mapea teclado **Español Latinoamérica** en codificación **CP437**:
- Letras, números y signos básicos (`+`, `-`, `.`, `,`, `'`, `?`, `ñ`/`Ñ`, `°`).
- **Mayúsculas:** `Shift` izquierdo/derecho y `Caps Lock` (aplica únicamente a letras).
- **`@`:** `AltGr + Q`.
- **Acentos y diéresis:** tecla muerta `´` / `¨` seguida de vocal (`á`, `é`, `í`, `ó`, `ú`, `ü`).
- **Borrado:** `Backspace` (`Retroceso`), incluso al volver desde una línea envuelta (>80 columnas).
- **Límite de orden:** hasta `127` caracteres por comando.

---

## 6. Referencia de Comandos de la Shell (21 Comandos)

### 6.1 Comandos Base
- `help` — Lista los 21 comandos disponibles agrupados por subsistema.
- `clear` — Limpia la pantalla VGA y posiciona el cursor en `(0, 0)`.
- `about` — Muestra versión, arquitectura (`x86 32-bit GRUB Multiboot 1`) y compilación.

### 6.2 Procesos y Planificación de CPU
- `run <nombre> [arrival] [burst]` — Crea un proceso con llegada `arrival` (defecto `0`) y ráfaga `burst` (defecto `4`).
  - Ejemplo: `run P1 0 5`
- `ps` — Lista los procesos activos con su PID, nombre, estado, tiempos y métricas en columnas alineadas.
- `kill <pid>` — Termina el proceso indicado por su `pid`.
  - Ejemplo: `kill 2`
- `sched <fcfs|rr> [quantum]` — Ejecuta simulación **FCFS** o **Round Robin** (quantum por defecto `2`), muestra la secuencia de ejecución (`Execution slices`), la tabla `ps` y los promedios `avg_wait` y `avg_tat`.
  - Ejemplos: `sched fcfs` · `sched rr 2`

### 6.3 Hilos, Sincronización y Deadlocks
- `threads` — Ejecuta la comparación de 2 hilos cooperativos actualizando un contador compartido (`2 × 5 = 10` incrementos): primero sin protección (evidenciando pérdida por condición de carrera) y luego con `KernelMutex` (0 pérdidas).
- `sync` — Ejecuta validación de propiedad de `KernelMutex`, límites de `KernelSemaphore` (`init=1, max=2`) y contador protegido por semáforo binario.
- `deadlock` — Ejecuta la detección `Work`/`Finish` mostrando: (1) escenario seguro, (2) matrices `Avail`/`Alloc`/`Req` del escenario circular (`P0` y `P1`) y (3) recuperación expropiando `P0`.

### 6.4 Gestión de Memoria y Paginación FIFO
- `mem` — Muestra resumen de páginas asignadas/residentes, fallos, reemplazos y el estado de los **4 marcos físicos** (`F0..F3`).
- `alloc <n>` — Reserva `n` páginas virtuales contiguas (`0..15`) y accede secuencialmente a cada una mostrando `[HIT]`, `[FAULT, loaded]` o `[FAULT, FIFO evict page X]`.
  - Ejemplo: `alloc 5`
- `access <pagina>` — Accede a una página ya asignada para observar paso a paso si produce acierto (`[HIT]`) o fallo/reemplazo FIFO.
  - Ejemplo: `access 0`
- `paging` — Lista todas las páginas asignadas indicando `present` (`0`/`1`) y su `frame`.
- `free <inicio> <n>` — Libera `n` páginas contiguas a partir de `<inicio>` y desocupa sus marcos.
  - Ejemplo: `free 0 5`

### 6.5 Entrada/Salida (Búferes Circulares)
- `io <texto>` — Introduce `<texto>` (hasta 127 bytes) en el búfer circular de entrada, lo lee, lo escribe en el búfer circular de salida y lo recupera mostrando el estado del anillo.
  - Ejemplo: `io hola miniOS`

### 6.6 Sistema de Archivos Virtual en RAM
- `ls` — Lista los archivos almacenados en RAM y su tamaño en bytes.
- `touch <nombre>` — Crea un archivo vacío (máx. 8 archivos simultáneos, nombre de hasta 23 caracteres).
- `write <nombre> <contenido>` — Sobrescribe el contenido de un archivo existente (máx. 127 bytes).
- `cat <nombre>` — Muestra el contenido de un archivo.
- `rm <nombre>` — Elimina un archivo y libera su espacio.

---

## 7. Solución de Problemas Frecuentes

| Problema | Causa probable | Solución |
| :--- | :--- | :--- |
| `nasm: command not found` o fallo en `grub-mkrescue` | Falta instalar herramientas de compilación/ISO | Ejecuta `sudo apt install -y nasm grub-pc-bin grub-common xorriso` |
| No abre la ventana de QEMU | Sin entorno gráfico X11/Wayland/WSLg | Usa ejecución por puerto serie: `-display none -serial stdio` |
| `Error: insufficient contiguous virtual pages.` | Se agotaron las 16 páginas virtuales | Usa `paging` para ver páginas asignadas y libera con `free <inicio> <n>` |
| `Error: cannot create file.` | Límite de 8 archivos alcanzado o nombre duplicado/largo | Usa `ls` y borra alguno con `rm <nombre>` |
| Los archivos desaparecen al cerrar QEMU | El sistema de archivos reside únicamente en RAM | Comportamiento esperado por diseño (FS volátil en memoria) |
