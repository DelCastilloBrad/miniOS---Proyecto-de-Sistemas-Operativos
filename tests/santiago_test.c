
#include "../threads/threads.h"
#include "../threads/sync.h"
#include "../deadlock/deadlock.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    KernelMutex mutex;
    KernelSemaphore semaphore;

    printf("=== SANTIAGO MODULE TESTS ===\n\n");

    /* Test 1: Thread management. */
    threads_init();

    assert(threads_get_count() == 0u);
    assert(threads_demo() == 0);
    assert(threads_get_count() == 0u);

    printf("[OK] Cooperative thread execution\n");
    printf("[OK] Shared counter result: 10\n");

    /* Test 2: Mutex. */
    mutex_init(&mutex);

    assert(mutex_lock(&mutex, 1) == 0);
    assert(mutex_lock(&mutex, 2) == 1);
    assert(mutex_unlock(&mutex, 2) == -1);
    assert(mutex_unlock(&mutex, 1) == 0);

    printf("[OK] Mutex ownership and exclusion\n");

    /* Test 3: Semaphore. */
    assert(semaphore_init(&semaphore, 2u, 2u) == 0);

    assert(semaphore_wait(&semaphore) == 0);
    assert(semaphore_wait(&semaphore) == 0);
    assert(semaphore_wait(&semaphore) == 1);

    assert(semaphore_signal(&semaphore) == 0);
    assert(semaphore.value == 1u);

    assert(semaphore_signal(&semaphore) == 0);
    assert(semaphore.value == 2u);

    assert(semaphore_signal(&semaphore) == -1);

    printf("[OK] Counting semaphore operations\n");

    /* Test 4: Deadlock detection. */
    assert(deadlock_demo() == 0);

    printf("[OK] Safe resource allocation scenario\n");
    printf("[OK] Deadlock detection scenario\n");

    printf("\nAll Santiago module tests passed.\n");

    return 0;
}
