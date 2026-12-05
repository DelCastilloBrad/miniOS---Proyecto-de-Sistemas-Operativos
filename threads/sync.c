
#include "sync.h"

/* Initialize a mutex. */
void mutex_init(KernelMutex *mutex)
{
    if (mutex == 0)
    {
        return;
    }

    mutex->locked = 0;
    mutex->owner_tid = -1;
}

/* Acquire a mutex if it is available. */
int mutex_lock(KernelMutex *mutex, int tid)
{
    if (mutex == 0 || tid <= 0)
    {
        return -1;
    }

    if (mutex->locked)
    {
        return 1;
    }

    mutex->locked = 1;
    mutex->owner_tid = tid;

    return 0;
}

/* Release a mutex only if the caller owns it. */
int mutex_unlock(KernelMutex *mutex, int tid)
{
    if (mutex == 0 || tid <= 0)
    {
        return -1;
    }

    if (!mutex->locked || mutex->owner_tid != tid)
    {
        return -1;
    }

    mutex->locked = 0;
    mutex->owner_tid = -1;

    return 0;
}

/* Initialize a counting semaphore. */
int semaphore_init(
    KernelSemaphore *semaphore,
    unsigned int initial_value,
    unsigned int max_value)
{
    if (semaphore == 0 ||
        max_value == 0u ||
        initial_value > max_value)
    {
        return -1;
    }

    semaphore->value = initial_value;
    semaphore->max_value = max_value;

    return 0;
}

/* Decrease the semaphore if a resource is available. */
int semaphore_wait(KernelSemaphore *semaphore)
{
    if (semaphore == 0)
    {
        return -1;
    }

    if (semaphore->value == 0u)
    {
        return 1;
    }

    semaphore->value--;

    return 0;
}

/* Increase the semaphore without exceeding its maximum. */
int semaphore_signal(KernelSemaphore *semaphore)
{
    if (semaphore == 0)
    {
        return -1;
    }

    if (semaphore->value >= semaphore->max_value)
    {
        return -1;
    }

    semaphore->value++;

    return 0;
}

/* Validate mutex and semaphore operations. */
int synchronization_demo(void)
{
    KernelMutex mutex;
    KernelSemaphore semaphore;

    mutex_init(&mutex);

    if (mutex_lock(&mutex, 1) != 0)
    {
        return -1;
    }

    /* Another thread cannot acquire the occupied mutex. */
    if (mutex_lock(&mutex, 2) != 1)
    {
        return -1;
    }

    /* Only the owner can release the mutex. */
    if (mutex_unlock(&mutex, 2) != -1)
    {
        return -1;
    }

    if (mutex_unlock(&mutex, 1) != 0)
    {
        return -1;
    }

    if (semaphore_init(&semaphore, 2u, 2u) != 0)
    {
        return -1;
    }

    if (semaphore_wait(&semaphore) != 0)
    {
        return -1;
    }

    if (semaphore_wait(&semaphore) != 0)
    {
        return -1;
    }

    /* No resources are available. */
    if (semaphore_wait(&semaphore) != 1)
    {
        return -1;
    }

    if (semaphore_signal(&semaphore) != 0)
    {
        return -1;
    }

    if (semaphore.value != 1u)
    {
        return -1;
    }

    return 0;
}
