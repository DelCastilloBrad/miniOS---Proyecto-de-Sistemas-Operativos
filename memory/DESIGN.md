# Gestor de Memoria y Paginación FIFO — miniOS

## 1. Objetivo

Simular un subsistema de memoria virtual paginada con reemplazo de páginas **FIFO** (*First-In, First-Out*) en entorno *freestanding* sin asignador dinámico.

## 2. Parámetros y Estructuras ([memory.h](memory.h))

- `MEMORY_PAGE_SIZE`: `256` bytes por página (metadatos simbólicos).
- `MEMORY_MAX_PAGES`: `16` páginas virtuales (`0..15`).
- `MEMORY_FRAME_COUNT`: `4` marcos físicos simulados (`0..3`).

Estructuras públicas:
- `PageEntry`: `allocated`, `present`, `frame_index` (`-1` si no está residente).
- `FrameEntry`: `occupied`, `page_index`, `loaded_at` (reloj lógico monotónico `allocation_clock`).
- `MemoryStats`: `allocated_pages`, `resident_pages`, `page_faults`, `replacements`, `free_frames`.

## 3. API Pública

- `void memory_init(void)`: reinicia tablas de páginas/marcos y contadores.
- `int memory_alloc_pages(unsigned int count, unsigned int *first_page)`: reserva `count` páginas contiguas (*first-fit*); devuelve `0` o `-1`.
- `int memory_free_pages(unsigned int first_page, unsigned int count)`: valida que todo el rango esté asignado, libera marcos ocupados y páginas; devuelve `0` o `-1`.
- `int memory_access(unsigned int page_index)`: si la página está presente, devuelve su `frame_index`; si produce fallo de página, incrementa `page_faults`, busca un marco libre o desaloja el marco con menor `loaded_at` (FIFO, incrementando `replacements`).
- `int memory_is_allocated(unsigned int page_index)` y `int memory_is_resident(unsigned int page_index)`: devuelven `1` o `0` (con validación de rango).
- `void memory_get_stats(MemoryStats *stats)`, `int memory_get_page_info(...)`, `int memory_get_frame_info(...)`: consultas de estado.

## 4. Manejo de Errores y Alcance

- Todas las funciones rechazan punteros nulos, `count == 0` y rangos fuera de `0..15` o `0..3` devolviendo `-1` (o `0` en predicados booleanos).
- En la Shell, `mem` muestra estadísticas y la tabla de marcos (`F0..F3`), mientras `alloc <n>` y `access <p>` muestran cada acierto (`[HIT]`), fallo (`[FAULT, loaded]`) o desalojo (`[FAULT, FIFO evict page X]`).
- **Simulación por software:** no configura la MMU x86, el registro `CR3` ni almacena contenido real en bloques de 256 bytes.
