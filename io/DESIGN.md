# Subsistema de Entrada/Salida (E/S) — miniOS

## 1. Objetivo

Proveer búferes lógicos de entrada y salida en RAM con control estricto de capacidad y terminación nula (`'\0'`) para desacoplar la simulación de E/S del hardware físico.

## 2. Capacidad y Estructuras ([io.h](io.h), [io.c](io.c))

- `IO_BUFFER_SIZE`: `128` bytes para `input_buffer` y `output_buffer`.
- Índices internos lineales:
  - `input_length`: total de bytes cargados en `input_buffer`.
  - `input_position`: cursor de lectura consumida en `input_buffer`.
  - `output_length`: total de bytes escritos en `output_buffer`.

## 3. API Pública

- `void io_init(void)`: reinicia contadores y limpia ambos búferes con `'\0'`.
- `int io_feed_input(const char *data)`: añade caracteres a `input_buffer`; devuelve `0` o `-1` si `data == 0` o si excede `IO_BUFFER_SIZE`.
- `int io_read(char *buffer, unsigned int capacity)`: lee hasta `capacity - 1` bytes desde `input_position`, agrega `'\0'` y devuelve la cantidad de bytes leídos (o `-1` si `buffer == 0` o `capacity == 0`).
- `int io_write(const char *data)`: añade caracteres a `output_buffer`; devuelve `0` o `-1` si `data == 0` o si excede `IO_BUFFER_SIZE`.
- `int io_get_output(char *buffer, unsigned int capacity)`: copia `output_buffer` con `'\0'` final si `capacity > output_length` y devuelve `output_length` (o `-1` si el búfer es nulo o insuficiente).

## 4. Manejo de Errores y Alcance

- Al utilizar índices lineales no circulares, cuando cualquiera de los búferes alcanza `IO_BUFFER_SIZE` (`128`), la Shell invoca `io_init()` para reiniciarlos antes de aceptar nuevas cadenas.
- **Simulación por software:** no interactúa directamente con puertos seriales, DMA ni dispositivos de bloques físicos (la entrada/salida real del sistema ocurre por teclado PS/2 y VGA en `shell/` y `kernel/`).
