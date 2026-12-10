# Subsistema de Entrada/Salida (E/S) — miniOS

## 1. Objetivo

Proveer búferes circulares lógicos (*ring buffers*) de entrada y salida en RAM con control estricto de capacidad, rechazo atómico ante desbordamiento y terminación nula (`'\0'`), desacoplados del hardware físico.

## 2. Capacidad y Estructuras ([io.h](io.h), [io.c](io.c))

- `IO_BUFFER_SIZE`: `128` bytes por anillo (`IO_MAX_DATA_LEN = 127` bytes útiles para garantizar espacio de `'\0'` en lecturas de `IO_BUFFER_SIZE`).
- `RingBuffer` (para entrada y salida):
  - `data[128]`: almacenamiento circular.
  - `head`: índice de escritura circular.
  - `tail`: índice de lectura circular.
  - `count`: bytes actualmente en cola.
  - `total_written`: contador acumulado de bytes ingresados.
- `IoStats`: `input_used`, `output_used`, `total_in_bytes`, `total_out_bytes`.

## 3. API Pública

- `void io_init(void)`: reinicia punteros, contadores y limpia ambos anillos.
- `int io_feed_input(const char *data)`: verifica que la cadena completa quepa en `IO_MAX_DATA_LEN - count` antes de escribir; si excede la capacidad o `data == 0`, devuelve `-1` sin mutar el anillo.
- `int io_read(char *buffer, unsigned int capacity)`: extrae hasta `capacity - 1` bytes del anillo de entrada, añade `'\0'` y devuelve los bytes leídos (`-1` si parámetros inválidos).
- `int io_write(const char *data)`: inserta de forma atómica en el anillo de salida (`0` o `-1`).
- `int io_get_output(char *buffer, unsigned int capacity)`: verifica `capacity > output_ring.count`, extrae y consume los datos del anillo de salida añadiendo `'\0'`, y devuelve los bytes extraídos.
- `void io_get_stats(IoStats *stats)`: consulta ocupación actual y bytes totales procesados.

## 4. Alcance

- **Simulación por software:** los anillos de `io/` operan en RAM; la E/S real con dispositivos emulados ocurre mediante VGA (`0xB8000`), puerto serie `COM1` (`0x3F8`) y teclado PS/2 (`0x60`/`0x64`) en `kernel/` y `shell/`.
