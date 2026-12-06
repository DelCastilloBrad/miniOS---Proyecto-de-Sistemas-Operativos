# Hilos y sincronización — miniOS

## Día 2: Validación e integración

### 1. Hilos cooperativos

El gestor de hilos admite un máximo de 8 hilos.

Cada hilo cuenta con:
- Un identificador de hilo (TID) único.
- Un estado de ejecución.
- Una función de *callback* (retrollamada).
- Un puntero de contexto.

El planificador utiliza una ejecución cooperativa de tipo *round-robin* (turno rotativo).
Cada hilo en estado «listo» (*READY*) ejecuta un paso de su *callback* por cada ronda.

El *callback* devuelve:
- 0: continuar la ejecución.
- 1: hilo completado.
- -1: error de ejecución.

Esta implementación no realiza cambios de contexto a nivel de hardware
ni multitarea apropiativa (*preemptive multitasking*).

### 2. Sincronización

El módulo de sincronización proporciona:

- Gestión de propiedad y exclusión mediante *mutex*.
- Operaciones con semáforos contadores.
- Validación de operaciones no válidas.

La implementación actual modela la sincronización de forma lógica.
No ofrece operaciones atómicas, seguridad frente a interrupciones
ni colas de espera reales.

### 3. Detección de interbloqueos (*deadlocks*)

El detector de interbloqueos utiliza:

- Una matriz de asignación.
- Una matriz de solicitud.
- Un vector de recursos disponibles.
- Un vector de trabajo (*work vector*).
- Un vector de finalización (*finish vector*).

Identifica los procesos que no pueden completarse con los
recursos disponibles en ese momento.

### 4. Validación

El módulo se valida mediante pruebas en el sistema anfitrión (*host*)
y mediante compilación *freestanding* (independiente) de 32 bits.

La cobertura de las pruebas incluye:
- Creación y ejecución de hilos.
- Capacidad de hilos.
- Propiedad de *mutex*.
- Límites de semáforos.
- Asignación segura de recursos.
- Detección de interbloqueos.

### 5. Integración

Las interfaces públicas están diseñadas para ser invocadas por
el núcleo (*kernel*) o el *shell*, sin exponer las tablas internas.

No se realizan modificaciones en el núcleo ni en el *Makefile*
directamente desde la rama de este módulo.