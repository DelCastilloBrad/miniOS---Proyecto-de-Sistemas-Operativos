
# Threads and Synchronization — Design

## 1. Objective

Implement the initial thread management and synchronization
subsystems for miniOS.

## 2. Thread Control Block (TCB)

Each thread contains:

- TID: unique thread identifier.
- Name: thread name.
- State: current execution state.
- Step: function executed during each scheduler round.
- Context: pointer to thread-specific data.
- Occupied: indicates whether the table slot is in use.

## 3. Thread States

- READY: thread is ready to execute.
- RUNNING: thread is executing its current step.
- BLOCKED: thread is waiting for a resource.
- TERMINATED: thread has finished.

## 4. Scheduling Model

The initial implementation uses cooperative step-based scheduling.

Each scheduling round executes one step of every READY thread.

The implementation does not perform CPU context switching,
stack switching, timer interrupts, or preemptive scheduling.

## 5. Synchronization

### Mutex

The mutex stores:

- Locked state.
- Owner TID.

Only the owner can release the mutex.

### Semaphore

The semaphore stores:

- Current resource count.
- Maximum resource count.

The wait operation decreases the count when resources
are available. Signal increases the count without exceeding
the configured maximum.

The current implementation reports unavailable resources
instead of blocking and waking threads.

## 6. Demonstration

Two cooperative threads increment a shared counter.

Each thread performs five increments under mutex protection.

Expected result: 10.

## 7. Limitations

- No real CPU context switching.
- No preemptive execution.
- No timer interrupts.
- No real blocking queues or wake-up mechanism.
- Synchronization primitives are initial cooperative models.

## 8. Integration

The Shell will eventually invoke:

- threads
- sync

The deadlock subsystem is implemented separately.
