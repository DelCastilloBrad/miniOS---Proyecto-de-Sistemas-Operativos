
# Process Manager — Design

## 1. Objective

Implement the initial process management subsystem for miniOS.

The module provides process creation, termination, identification,
state management, and process information queries.

## 2. Process Control Block (PCB)

Each process is represented internally by a ProcessControlBlock
structure containing:

- PID: unique process identifier.
- Name: process name.
- State: current process state.
- Occupied: indicates whether the table slot has been used.

## 3. Process States

The following states are defined:

- NEW: process has been created.
- READY: process is waiting for CPU allocation.
- RUNNING: process is executing.
- BLOCKED: process is waiting for an event or resource.
- TERMINATED: process has finished or has been terminated.

Current implementation:

- Creation: READY.
- Termination: TERMINATED.

Other state transitions will be implemented as the scheduler
and execution mechanisms are integrated.

## 4. Process Table

The process manager uses a static table with a capacity
of 16 processes.

Dynamic memory allocation is not required.

Terminated PCB slots can be reused, but PIDs remain unique
during the current manager lifetime.

## 5. Public Interface

- process_init()
- process_create()
- process_terminate()
- process_get_count()
- process_get_info()

## 6. Limitations

- No CPU scheduling is implemented yet.
- FCFS and Round Robin are pending.
- No real context switching is implemented.
- Process isolation is not implemented.
- Process states are currently managed as educational
  kernel data structures.

## 7. Integration

The Shell will eventually use this module to implement:

- run
- ps
- kill
- sched

The scheduler will use the process table in a later stage.
