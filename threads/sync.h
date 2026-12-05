
#ifndef SYNC_H
#define SYNC_H

/* Mutex representation. */
typedef struct
{
    int locked;
    int owner_tid;
} KernelMutex;

/* Counting semaphore representation. */
typedef struct
{
    unsigned int value;
    unsigned int max_value;
} KernelSemaphore;

/* Mutex operations. */
void mutex_init(KernelMutex *mutex);
int mutex_lock(KernelMutex *mutex, int tid);
int mutex_unlock(KernelMutex *mutex, int tid);

/* Semaphore operations. */
int semaphore_init(
    KernelSemaphore *semaphore,
    unsigned int initial_value,
    unsigned int max_value);

int semaphore_wait(KernelSemaphore *semaphore);
int semaphore_signal(KernelSemaphore *semaphore);

/* Synchronization demonstration. */
int synchronization_demo(void);

#endif
