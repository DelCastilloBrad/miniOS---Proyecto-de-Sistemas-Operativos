# Módulos Jose — miniOS

## Día 2: Validación y robustez

### 1. Gestión de memoria

El módulo de memoria simula memoria virtual con:

- 16 páginas virtuales.
- 4 marcos físicos simulados.
- 256 bytes por página.
- Reemplazo de páginas mediante el algoritmo FIFO.

La validación incluye:
- Asignación consecutiva de páginas.
- Acceso a páginas.
- Orden de reemplazo FIFO.
- Consultas de información sobre páginas.
- Liberación de memoria.
- Validación de estadísticas.

Se trata de una simulación por software. No configura
la MMU x86 ni las tablas de páginas a nivel de hardware.

### 2. Entrada y salida

El módulo de E/S utiliza búferes de memoria lógica.

La validación incluye:
- Envío de datos de entrada.
- Consumo de datos de entrada.
- Escritura de salida.
- Recuperación de salida.
- Rechazo de punteros nulos.
- Validación de capacidad.
- Rechazo de datos que exceden el tamaño permitido.

Este módulo no se comunica con dispositivos físicos.

### 3. Sistema de archivos virtual

El sistema de archivos reside en la memoria RAM y es volátil.

Configuración:
- Máximo de 8 archivos.
- Longitud máxima del nombre de archivo: 23 caracteres.
- Longitud máxima del contenido: 127 bytes.

La validación incluye:
- Creación de archivos.
- Rechazo de archivos duplicados.
- Lectura y escritura.
- Listado de archivos.
- Eliminación de archivos.
- Gestión de archivos inexistentes.
- Límites de capacidad.
- Reutilización de espacios (slots) de archivos eliminados.

Los archivos se pierden al reiniciar el núcleo (kernel).

### 4. Integración

Las API públicas permanecen independientes del núcleo.

Los módulos pueden ser invocados por otros componentes sin
acceder a sus tablas internas.

El Makefile del núcleo y los módulos desarrollados por otros miembros
del equipo no se modifican en esta rama.