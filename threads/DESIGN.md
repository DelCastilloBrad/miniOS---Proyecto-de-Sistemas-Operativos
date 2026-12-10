# Hilos y sincronización — miniOS

## 1. Hilos cooperativos ([threads.h](threads.h), [threads.c](threads.c))

El gestor de hilos admite un máximo de `THREAD_MAX_COUNT = 8` hilos concurrentes cooperativos. Cada TCB interno contiene:
- `tid`: identificador único monotónico.
- `name`: nombre (hasta 31 caracteres).
- `state`: `THREAD_READY`, `THREAD_RUNNING`, `THREAD_BLOCKED`, `THREAD_TERMINATED`.
- `step`: función de *callback* (`ThreadStep`).
- `context`: puntero de contexto del hilo.

El planificador `threads_run(max_rounds)` ejecuta de forma cooperativa los hilos en estado `THREAD_READY` una vez por ronda. El *callback* devuelve `0` (continuar), `1` (finalizado) o `-1` (error). `thread_set_state()` permite transiciones explícitas a `THREAD_BLOCKED` o `THREAD_READY`.

## 2. Sincronización ([sync.h](sync.h), [sync.c](sync.c))

- `KernelMutex`: exclusión mutua con propiedad estricta (`owner_tid`); solo el hilo propietario puede liberar el mutex (`mutex_unlock`).
- `KernelSemaphore`: semáforo contador acotado (`initial_value <= max_value`), con validación en `semaphore_wait` y `semaphore_signal`.

Esta implementación modela la sincronización de forma lógica cooperativa sobre un único flujo de ejecución (sin instrucciones atómicas ni deshabilitación de interrupciones).

## 3. Demostraciones reportables ([demo.h](demo.h), [demo.c](demo.c))

- `threads_demo_run(ThreadsDemoReport *)`: ejecuta dos hilos cooperativos con lectura, cesión de turno y escritura sobre un contador compartido (`2 × 5 = 10` incrementos), midiendo y contrastando el caso **sin protección** (condición de carrera con pérdida de actualizaciones) frente al caso **con `KernelMutex`** (exclusión mutua sin pérdidas y conteo de contenciones).
- `synchronization_demo_run(SyncDemoReport *)`: valida reglas de propiedad de `KernelMutex`, límites de `KernelSemaphore` y protección del contador mediante semáforo binario.
- `deadlock_demo_run(DeadlockDemoReport *)`: evalúa escenario seguro, espera circular (`P0` y `P1`) y recuperación mediante liberación/expropiación de recursos de `P0`.

## 4. Integración y pruebas

Las interfaces públicas devuelven estructuras de reporte independientes de VGA/terminal, permitiendo compilar y validar la lógica tanto en pruebas unitarias de anfitrión ([santiago_test.c](../tests/santiago_test.c)) como en la Shell de miniOS (`threads`, `sync`, `deadlock`) en QEMU ([qemu_test.py](../tests/qemu_test.py)).
