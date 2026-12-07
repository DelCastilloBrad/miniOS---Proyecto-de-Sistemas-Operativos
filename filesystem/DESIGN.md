# Sistema de Archivos Virtual en RAM — miniOS

## 1. Objetivo

Implementar un sistema de archivos volátil en memoria RAM con operaciones CRUD básicas y validación estricta de nombres, capacidad e integridad de cadenas.

## 2. Límites y Estructuras ([filesystem.h](filesystem.h))

- `FS_MAX_FILES`: `8` archivos simultáneos en `file_table`.
- `FS_NAME_SIZE`: `24` bytes (longitud máxima de nombre: **23 caracteres** + `'\0'`).
- `FS_FILE_SIZE`: `128` bytes (longitud máxima de contenido: **127 bytes** de texto + `'\0'`).

Estructuras públicas:
- `VirtualFile`: `used`, `name[24]`, `data[128]`, `size`.
- `FileInfo`: `name[24]`, `size` (usada al listar archivos activos).

## 3. API Pública

- `void filesystem_init(void)`: limpia toda la tabla de archivos (`used = 0`, `size = 0`, buffers en `'\0'`).
- `int filesystem_create(const char *name)`: crea un archivo vacío reutilizando el primer slot libre; rechaza nombres nulos, vacíos (`""`), `>= 24` chars, duplicados o tabla llena (`-1`).
- `int filesystem_write(const char *name, const char *data)`: sobrescribe el contenido del archivo existente si `strlen(data) < FS_FILE_SIZE`; devuelve `0` o `-1`.
- `int filesystem_read(const char *name, char *buffer, unsigned int capacity)`: copia el contenido y añade `'\0'` si `capacity > size`; devuelve bytes leídos o `-1`.
- `int filesystem_delete(const char *name)`: marca `used = 0`, limpia `name` y `data` con `'\0'` y libera el slot para reutilización.
- `int filesystem_list(FileInfo *files, unsigned int capacity)`: rellena `files` con los archivos activos y devuelve la cantidad (o `-1` si `capacity` es insuficiente).
- `int filesystem_exists(const char *name)`: devuelve `1` si existe, `0` en caso contrario.

## 4. Manejo de Errores y Alcance

- **Volatilidad:** los archivos residen exclusivamente en RAM estática y se pierden al reiniciar el kernel.
- **Formato de datos:** `filesystem_write` opera sobre cadenas terminadas en `'\0'` (sin modo *append* ni datos binarios con NUL embebidos).
