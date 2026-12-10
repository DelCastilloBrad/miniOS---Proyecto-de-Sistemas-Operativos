#include "../threads/threads.h"
#include "../threads/sync.h"
#include "../threads/demo.h"
#include "../deadlock/deadlock.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct
{
    unsigned int steps_remaining;
    int *trace;
    unsigned int *trace_len;
    unsigned int trace_cap;
    int tag;
} RoundRobinTask;

static int round_robin_step(int tid, void *context)
{
    RoundRobinTask *task = (RoundRobinTask *)context;

    (void)tid;

    if (task == NULL)
    {
        return -1;
    }

    if (*task->trace_len < task->trace_cap)
    {
        task->trace[*task->trace_len] = task->tag;
        (*task->trace_len)++;
    }

    if (task->steps_remaining > 0u)
    {
        task->steps_remaining--;
    }

    return (task->steps_remaining == 0u) ? 1 : 0;
}

static int failing_step(int tid, void *context)
{
    (void)tid;
    (void)context;
    return -1;
}

static void zero_deadlock_system(DeadlockSystem *system)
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

static void test_threads(void)
{
    int trace[8];
    unsigned int trace_len = 0u;
    RoundRobinTask tasks[THREAD_MAX_COUNT];
    ThreadInfo info;
    int tid1;
    int tid2;
    int last_tid;
    unsigned int i;

    threads_init();
    assert(threads_get_count() == 0u);

    /* Reject invalid inputs. */
    assert(thread_create(NULL, round_robin_step, &tasks[0]) < 0);
    assert(thread_create("", round_robin_step, &tasks[0]) < 0);
    assert(thread_create("01234567890123456789012345678901",
                         round_robin_step, &tasks[0]) < 0);
    assert(thread_create("no_step", NULL, NULL) < 0);
    assert(thread_get_info(0u, NULL) == -1);
    assert(thread_get_info(0u, &info) == -1);

    /* Cooperative Round Robin execution and unique TIDs. */
    tasks[0].steps_remaining = 2u;
    tasks[0].trace = trace;
    tasks[0].trace_len = &trace_len;
    tasks[0].trace_cap = 8u;
    tasks[0].tag = 1;

    tasks[1].steps_remaining = 2u;
    tasks[1].trace = trace;
    tasks[1].trace_len = &trace_len;
    tasks[1].trace_cap = 8u;
    tasks[1].tag = 2;

    tid1 = thread_create("worker_1", round_robin_step, &tasks[0]);
    tid2 = thread_create("worker_2", round_robin_step, &tasks[1]);
    assert(tid1 > 0 && tid2 > tid1);
    assert(threads_get_count() == 2u);

    assert(thread_get_info(0u, &info) == 0);
    assert(info.tid == tid1 && strcmp(info.name, "worker_1") == 0);
    assert(info.state == THREAD_READY);

    assert(thread_get_info(1u, &info) == 0);
    assert(info.tid == tid2 && strcmp(info.name, "worker_2") == 0);
    assert(thread_get_info(2u, &info) == -1);

    /* After 1 round, both executed once and are still READY. */
    assert(threads_run(1u) == -1);
    assert(threads_get_count() == 2u);
    assert(trace_len == 2u && trace[0] == 1 && trace[1] == 2);

    /* Second round completes both threads. */
    assert(threads_run(2u) == 0);
    assert(threads_get_count() == 0u);
    assert(trace_len == 4u && trace[2] == 1 && trace[3] == 2);

    /* Capacity limit (THREAD_MAX_COUNT = 8) and slot reuse. */
    last_tid = tid2;
    for (i = 0u; i < THREAD_MAX_COUNT; i++)
    {
        char name[16];
        int tid;

        name[0] = 't';
        name[1] = (char)('0' + i);
        name[2] = '\0';

        tasks[i].steps_remaining = 1u;
        tasks[i].trace = trace;
        tasks[i].trace_len = &trace_len;
        tasks[i].trace_cap = 0u;
        tasks[i].tag = (int)i;

        tid = thread_create(name, round_robin_step, &tasks[i]);
        assert(tid > last_tid);
        last_tid = tid;
    }

    assert(threads_get_count() == THREAD_MAX_COUNT);
    assert(thread_create("overflow", round_robin_step, &tasks[0]) ==
           THREAD_ERROR_FULL);

    assert(threads_run(1u) == 0);
    assert(threads_get_count() == 0u);

    /* Failing step callback terminates the thread and returns error. */
    tid1 = thread_create("failing", failing_step, NULL);
    assert(tid1 > last_tid);
    assert(threads_get_count() == 1u);
    assert(threads_run(1u) == THREAD_ERROR_INVALID_STEP);
    assert(threads_get_count() == 0u);

    printf("[OK] Thread creation, Round Robin, bounds, and error handling\n");
}

static void test_synchronization(void)
{
    KernelMutex mutex;
    KernelSemaphore semaphore;

    mutex_init(NULL);
    mutex_init(&mutex);

    assert(mutex_lock(NULL, 1) == -1);
    assert(mutex_lock(&mutex, 0) == -1);
    assert(mutex_unlock(NULL, 1) == -1);
    assert(mutex_unlock(&mutex, 1) == -1);

    assert(mutex_lock(&mutex, 1) == 0);
    assert(mutex_lock(&mutex, 2) == 1);
    assert(mutex_unlock(&mutex, 2) == -1);
    assert(mutex_unlock(&mutex, 0) == -1);
    assert(mutex_unlock(&mutex, 1) == 0);

    assert(semaphore_init(NULL, 0u, 1u) == -1);
    assert(semaphore_init(&semaphore, 0u, 0u) == -1);
    assert(semaphore_init(&semaphore, 3u, 2u) == -1);
    assert(semaphore_wait(NULL) == -1);
    assert(semaphore_signal(NULL) == -1);

    assert(semaphore_init(&semaphore, 2u, 2u) == 0);
    assert(semaphore_wait(&semaphore) == 0);
    assert(semaphore_wait(&semaphore) == 0);
    assert(semaphore_wait(&semaphore) == 1);

    assert(semaphore_signal(&semaphore) == 0);
    assert(semaphore.value == 1u);
    assert(semaphore_signal(&semaphore) == 0);
    assert(semaphore.value == 2u);
    assert(semaphore_signal(&semaphore) == -1);

    printf("[OK] Mutex ownership and bounded counting semaphore\n");
}

static void test_deadlock(void)
{
    DeadlockSystem system;
    unsigned int deadlocked[DEADLOCK_MAX_PROCESSES];

    zero_deadlock_system(&system);

    /* Reject invalid inputs. */
    assert(deadlock_detect(NULL, deadlocked, DEADLOCK_MAX_PROCESSES) == -1);
    system.process_count = 0u;
    system.resource_count = 1u;
    assert(deadlock_detect(&system, deadlocked, DEADLOCK_MAX_PROCESSES) == -1);

    system.process_count = DEADLOCK_MAX_PROCESSES + 1u;
    assert(deadlock_detect(&system, deadlocked, DEADLOCK_MAX_PROCESSES) == -1);

    system.process_count = 2u;
    system.resource_count = 0u;
    assert(deadlock_detect(&system, deadlocked, DEADLOCK_MAX_PROCESSES) == -1);

    system.resource_count = DEADLOCK_MAX_RESOURCES + 1u;
    assert(deadlock_detect(&system, deadlocked, DEADLOCK_MAX_PROCESSES) == -1);

    system.resource_count = 1u;
    assert(deadlock_detect(&system, NULL, DEADLOCK_MAX_PROCESSES) == -1);
    assert(deadlock_detect(&system, deadlocked, 1u) == -1);

    /* Safe 2-process scenario. */
    zero_deadlock_system(&system);
    system.process_count = 2u;
    system.resource_count = 1u;
    system.allocation[0][0] = 1u;
    system.request[1][0] = 1u;
    assert(deadlock_detect(&system, deadlocked, DEADLOCK_MAX_PROCESSES) == 0);

    /* 4-process, 3-resource scenario: P0 and P1 deadlocked, P2/P3 finish. */
    zero_deadlock_system(&system);
    system.process_count = 4u;
    system.resource_count = 3u;
    system.available[2] = 1u;

    system.allocation[0][0] = 1u;
    system.request[0][1] = 1u;

    system.allocation[1][1] = 1u;
    system.request[1][0] = 1u;

    system.allocation[2][2] = 1u;
    system.request[3][2] = 1u;

    assert(deadlock_detect(&system, deadlocked, DEADLOCK_MAX_PROCESSES) == 2);
    assert(deadlocked[0] == 0u && deadlocked[1] == 1u);

    printf("[OK] Deadlock detection validation, safe, and circular-wait scenarios\n");
}

static void test_demo_reports(void)
{
    ThreadsDemoReport t_rep;
    SyncDemoReport s_rep;
    DeadlockDemoReport d_rep;

    assert(threads_demo_run(&t_rep) == 0);
    assert(t_rep.expected_count == 10u);
    assert(t_rep.unprotected_actual == 5u);
    assert(t_rep.unprotected_lost == 5u);
    assert(t_rep.protected_actual == 10u);
    assert(t_rep.protected_lost == 0u);
    assert(t_rep.mutex_contentions > 0u);

    assert(synchronization_demo_run(&s_rep) == 0);
    assert(s_rep.mutex_t1_lock == 0);
    assert(s_rep.mutex_t2_blocked == 1);
    assert(s_rep.mutex_t2_unlock_rejected == -1);
    assert(s_rep.sem_counter_actual == 10u);

    assert(deadlock_demo_run(&d_rep) == 0);
    assert(d_rep.safe_count == 0);
    assert(d_rep.cycle_count == 2);
    assert(d_rep.cycle_deadlocked[0] == 0u && d_rep.cycle_deadlocked[1] == 1u);
    assert(d_rep.recovered_count == 0);

    printf("[OK] Detailed demo reports (race condition, sync, deadlock recovery)\n");
}

int main(void)
{
    printf("=== SANTIAGO MODULE TESTS ===\n\n");

    test_threads();
    test_synchronization();
    test_deadlock();
    test_demo_reports();

    assert(threads_demo() == 0);
    assert(threads_get_count() == 0u);
    printf("[OK] threads_demo passed\n");

    assert(synchronization_demo() == 0);
    printf("[OK] synchronization_demo passed\n");

    assert(deadlock_demo() == 0);
    printf("[OK] deadlock_demo passed\n");

    printf("\nAll Santiago module tests passed.\n");
    return 0;
}
