#include "demo.h"

#include "threads.h"
#include "sync.h"
#include "../deadlock/deadlock.h"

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

/*
 * Deadlock demonstration.
 *
 * Builds a 3-process, 2-resource system where P0 and P1 hold
 * resources needed by each other (circular wait), while P2 can
 * finish cleanly.
 *
 * Returns 0 if deadlock_detect accurately identifies P0 and P1,
 * or -1 otherwise.
 */
int deadlock_demo(void)
{
    DeadlockSystem system;
    unsigned int deadlocked[DEADLOCK_MAX_PROCESSES];
    int count;

    system.process_count = 3u;
    system.resource_count = 2u;

    /* Available resources: R0 = 0, R1 = 0 */
    system.available[0] = 0u;
    system.available[1] = 0u;

    /* P0 holds R0 and requests R1 */
    system.allocation[0][0] = 1u;
    system.allocation[0][1] = 0u;
    system.request[0][0] = 0u;
    system.request[0][1] = 1u;

    /* P1 holds R1 and requests R0 */
    system.allocation[1][0] = 0u;
    system.allocation[1][1] = 1u;
    system.request[1][0] = 1u;
    system.request[1][1] = 0u;

    /* P2 holds nothing and requests nothing (can finish) */
    system.allocation[2][0] = 0u;
    system.allocation[2][1] = 0u;
    system.request[2][0] = 0u;
    system.request[2][1] = 0u;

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