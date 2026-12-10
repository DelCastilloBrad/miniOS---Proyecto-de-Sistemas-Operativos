# Process Manager & CPU Scheduler — miniOS

## 1. Objetivo

Implementar un gestor lógico de procesos para miniOS que permita crear, identificar, consultar, cambiar el estado, finalizar procesos y planificar su ejecución mediante los algoritmos **FCFS** y **Round Robin**.

## 2. Process Control Block (PCB)

Cada proceso se representa mediante la estructura `ProcessInfo` ([process.h](process.h)):

| Campo | Descripción |
| :--- | :--- |
| `pid` | Identificador único monotónico |
| `name` | Nombre del proceso (hasta 31 caracteres) |
| `state` | Estado actual (`NEW`, `READY`, `RUNNING`, `BLOCKED`, `TERMINATED`) |
| `arrival_time` | Tiempo de llegada |
| `burst_time` | Ráfaga de CPU estimada |
| `remaining_time` | Tiempo restante de ejecución |
| `start_time` | Instante de primer inicio en CPU |
| `completion_time` | Instante de finalización |
| `waiting_time` | Tiempo de espera acumulado |
| `turnaround_time` | Tiempo de retorno (`completion_time - arrival_time`) |

## 3. Estados

- `NEW`: proceso recién creado, previo a preparación.
- `READY`: proceso preparado para ejecutarse.
- `RUNNING`: proceso seleccionado para ejecución.
- `BLOCKED`: proceso que espera un evento o recurso.
- `TERMINATED`: proceso finalizado.

`process_create()` inicializa el proceso directamente en estado `READY` y `process_set_state()` valida las transiciones permitidas.

## 4. Operaciones públicas

- `process_init()`: inicializa la tabla de PCBs.
- `process_create(name)`: registra un proceso y devuelve su PID o código de error negativo.
- `process_terminate(pid)`: finaliza un proceso y libera su ranura en tabla.
- `process_set_state(pid, new_state)`: cambia el estado si la transición es válida.
- `process_set_burst(pid, arrival_time, burst_time)`: registra llegada y ráfaga, reiniciando métricas.
- `process_advance_pid(next_value)`: avanza el generador monotónico de PIDs sin retroceso.
- `process_schedule_fcfs(slices, cap, out_count)`: ejecuta simulación FCFS y calcula métricas por proceso.
- `process_schedule_rr(quantum, slices, cap, out_count)`: ejecuta simulación Round Robin y calcula métricas por proceso.
- `process_get_count()`, `process_get_info(index, out)`, `process_get_by_pid(pid, out)`, `process_state_name(state)`: consultas de estado.

## 5. Estructura interna y métricas en Shell

La tabla soporta hasta `PROCESS_MAX_COUNT = 16` procesos activos. Las ranuras de procesos terminados se reutilizan sin reutilizar PIDs. En [shell.c](../shell/shell.c), el comando `sched <fcfs|rr> [quantum]` imprime las rodajas de ejecución, la tabla alineada de `ps` y los promedios `avg_wait` y `avg_tat`.

## 6. Alcance y limitaciones

El gestor administra metadatos y simulaciones deterministas de planificación. No crea espacios de memoria independientes, no realiza cambio de contexto de CPU por hardware ni usa interrupciones de reloj.

## 7. Pruebas

Verificadas en [process_test.c](../tests/process_test.c) (53 comprobaciones) y en QEMU ([qemu_test.py](../tests/qemu_test.py)):
- Unicidad y agotamiento de PIDs, capacidad máxima (16) y reutilización de ranuras.
- Transiciones válidas e inválidas de estado.
- Registro de ráfagas, desempates por PID, huecos inactivos de CPU, FCFS y Round Robin (`q=1`, `q=2`, `q > max_burst`).
