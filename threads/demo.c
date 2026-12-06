#include "demo.h"

#include "threads.h"
#include "sync.h"
#include "../deadlock/deadlock.h"

/* Shared counter demonstration context. */
typedef struct
{
    KernelMutex *mutex;
    unsigned int *counter;
    unsigned int completed_steps;
    unsigned int total_steps;
} CounterTask;

static int counter_step(int tid, void *context)
{
    CounterTask *task = (CounterTask *)context;

    if (task == 0)
    {
        return -1;
    }

    if (task->completed_steps >= task->total_steps)
    {
        return 1;
    }

    if (mutex_lock(task->mutex, tid) != 0)
    {
        return 0;
    }

    (*task->counter)++;
    task->completed_steps++;

    mutex_unlock(task->mutex, tid);

    if (task->completed_steps >= task->total_steps)
    {
        return 1;
    }

    return 0;
}

/*
 * Cooperative threads demonstration.
 *
 * Runs two cooperative threads sharing a mutex-protected counter.
 *
 * Returns 0 on success, -1 on failure.
 */
int threads_demo(void)
{
    static KernelMutex mutex;
    static unsigned int shared_counter;

    static CounterTask task_a;
    static CounterTask task_b;

    int tid_a;
    int tid_b;

    threads_init();
    mutex_init(&mutex);

    shared_counter = 0u;

    task_a.mutex = &mutex;
    task_a.counter = &shared_counter;
    task_a.completed_steps = 0u;
    task_a.total_steps = 5u;

    task_b.mutex = &mutex;
    task_b.counter = &shared_counter;
    task_b.completed_steps = 0u;
    task_b.total_steps = 5u;

    tid_a = thread_create("counter_A", counter_step, &task_a);
    tid_b = thread_create("counter_B", counter_step, &task_b);

    if (tid_a < 0 || tid_b < 0)
    {
        return -1;
    }

    if (threads_run(10u) != 0)
    {
        return -1;
    }

    return (shared_counter == 10u) ? 0 : -1;
}

/*
 * Synchronization demonstration.
 *
 * Exercises KernelMutex ownership rules and KernelSemaphore
 * counting bounds defined in sync.h.
 *
 * Returns 0 on success, -1 on failure.
 */
int synchronization_demo(void)
{
    KernelMutex mutex;
    KernelSemaphore semaphore;

    mutex_init(&mutex);

    /* Thread 1 acquires the mutex; Thread 2 must be rejected. */
    if (mutex_lock(&mutex, 1) != 0)
    {
        return -1;
    }

    if (mutex_lock(&mutex, 2) == 0)
    {
        return -1;
    }

    /* Only owner (TID 1) can unlock the mutex. */
    if (mutex_unlock(&mutex, 2) == 0)
    {
        return -1;
    }

    if (mutex_unlock(&mutex, 1) != 0)
    {
        return -1;
    }

    /* Counting semaphore initialized to 1 with max capacity 2. */
    if (semaphore_init(&semaphore, 1u, 2u) != 0)
    {
        return -1;
    }

    if (semaphore_wait(&semaphore) != 0)
    {
        return -1;
    }

    /* Value is now 0; an additional wait must fail without blocking. */
    if (semaphore_wait(&semaphore) == 0)
    {
        return -1;
    }

    if (semaphore_signal(&semaphore) != 0 ||
        semaphore_signal(&semaphore) != 0)
    {
        return -1;
    }

    /* Value reached max_value (2); an extra signal must fail. */
    if (semaphore_signal(&semaphore) == 0)
    {
        return -1;
    }

    return 0;
}

/* Clear all allocation, request, and available entries in a DeadlockSystem. */
static void reset_deadlock_system(DeadlockSystem *system)
{
    unsigned int i;
    unsigned int j;

    for (i = 0u; i < DEADLOCK_MAX_PROCESSES; i++)
    {
        for (j = 0u; j < DEADLOCK_MAX_RESOURCES; j++)
        {
            system->allocation[i][j] = 0u;
            system->request[i][j] = 0u;
        }
    }

    for (j = 0u; j < DEADLOCK_MAX_RESOURCES; j++)
    {
        system->available[j] = 0u;
    }
}

/*
 * Deadlock demonstration.
 *
 * Validates one safe resource allocation scenario (no deadlock) and one
 * 3-process, 2-resource scenario where P0 and P1 hold resources needed by
 * each other (circular wait), while P2 can finish cleanly.
 *
 * Returns 0 if both scenarios behave as expected, or -1 otherwise.
 */
int deadlock_demo(void)
{
    DeadlockSystem system;
    unsigned int deadlocked[DEADLOCK_MAX_PROCESSES];
    int count;

    reset_deadlock_system(&system);

    /* Safe scenario: P0 holds R0 and finishes, letting P1 acquire R0. */
    system.process_count = 2u;
    system.resource_count = 1u;
    system.allocation[0][0] = 1u;
    system.request[1][0] = 1u;

    count = deadlock_detect(&system, deadlocked, DEADLOCK_MAX_PROCESSES);

    if (count != 0)
    {
        return -1;
    }

    reset_deadlock_system(&system);

    system.process_count = 3u;
    system.resource_count = 2u;

    /* P0 holds R0 and requests R1. */
    system.allocation[0][0] = 1u;
    system.request[0][1] = 1u;

    /* P1 holds R1 and requests R0. */
    system.allocation[1][1] = 1u;
    system.request[1][0] = 1u;

    /* P2 holds nothing and requests nothing (can finish). */

    count = deadlock_detect(&system, deadlocked, DEADLOCK_MAX_PROCESSES);

    if (count != 2)
    {
        return -1;
    }

    if (deadlocked[0] != 0u || deadlocked[1] != 1u)
    {
        return -1;
    }

    return 0;
}