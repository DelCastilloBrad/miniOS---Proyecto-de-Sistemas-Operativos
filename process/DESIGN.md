
# Process Manager — miniOS

## 1. Objetivo

Implementar un gestor lógico de procesos para miniOS que permita
crear, identificar, consultar, cambiar el estado y finalizar procesos.

## 2. Process Control Block (PCB)

Cada proceso se representa mediante una estructura ProcessInfo.

| Campo | Descripción |
|---|---|
| pid | Identificador único |
| name | Nombre del proceso |
| state | Estado actual |
| arrival_time | Tiempo de llegada |
| burst_time | Ráfaga estimada |
| remaining_time | Tiempo restante |
| waiting_time | Tiempo de espera |
| turnaround_time | Tiempo de retorno |

Los campos de planificación se inicializan en cero y se utilizarán
en la siguiente etapa del proyecto.

## 3. Estados

- NEW: proceso creado, aún no preparado.
- READY: proceso preparado para ejecutarse.
- RUNNING: proceso seleccionado para ejecución.
- BLOCKED: proceso que espera un evento o recurso.
- TERMINATED: proceso finalizado.

En esta versión, process_create() asigna directamente READY.

## 4. Operaciones públicas

- process_init(): inicializa la tabla.
- process_create(name): registra un proceso y devuelve su PID.
- process_terminate(pid): finaliza un proceso.
- process_set_state(pid, state): cambia el estado si la transición es válida.
- process_get_count(): devuelve la cantidad de procesos activos.
- process_get_info(index, out): consulta un proceso activo por posición.
- process_state_name(state): devuelve el nombre textual de un estado.

## 5. Estructura interna

La tabla tiene una capacidad máxima de 16 procesos.
Los espacios de procesos terminados pueden reutilizarse.
Los PID no se reutilizan durante la ejecución normal del gestor.

## 6. Alcance y limitaciones

El gestor administra metadatos y estados de procesos.
No crea tareas ejecutables, no cambia el contexto de CPU y no
implementa multitarea real.

FCFS y Round Robin se implementarán en la siguiente etapa.

## 7. Pruebas

Se verifican:
- Inicialización.
- Creación y asignación de PID.
- Consulta del PCB.
- Transiciones válidas e inválidas.
- Finalización.
- Capacidad máxima.
- Reutilización de espacios.
- Unicidad de PID.
