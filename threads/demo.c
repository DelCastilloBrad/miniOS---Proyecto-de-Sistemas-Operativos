#include "demo.h"

#include "threads.h"
#include "sync.h"
#include "../deadlock/deadlock.h"

/* Shared counter task with split read -> yield -> write phases. */
typedef struct
{
    KernelMutex *mutex;
    KernelSemaphore *semaphore;
    unsigned int *counter;
    unsigned int *contentions;
    unsigned int cached_value;
    int holding_lock;
    int phase;
    unsigned int completed_steps;
    unsigned int total_steps;
} CounterTask;

static int acquire_sync(CounterTask *task, int tid)
{
    if (task->mutex != 0)
    {
        return mutex_lock(task->mutex, tid);
    }

    if (task->semaphore != 0)
    {
        return semaphore_wait(task->semaphore);
    }

    return 0;
}

static void release_sync(CounterTask *task, int tid)
{
    if (task->mutex != 0)
    {
        mutex_unlock(task->mutex, tid);
    }
    else if (task->semaphore != 0)
    {
        semaphore_signal(task->semaphore);
    }
}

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

    if (task->phase == 0)
    {
        if (acquire_sync(task, tid) != 0)
        {
            if (task->contentions != 0)
            {
                (*task->contentions)++;
            }
            return 0;
        }

        task->holding_lock = 1;
        /* Read shared counter and yield before writing to expose race conditions. */
        task->cached_value = *task->counter;
        task->phase = 1;
        return 0;
    }

    *task->counter = task->cached_value + 1u;
    task->completed_steps++;
    task->phase = 0;

    if (task->holding_lock)
    {
        task->holding_lock = 0;
        release_sync(task, tid);
    }

    return (task->completed_steps >= task->total_steps) ? 1 : 0;
}

static int run_counter_experiment(
    KernelMutex *mutex,
    KernelSemaphore *semaphore,
    unsigned int steps_per_thread,
    unsigned int *out_counter,
    unsigned int *out_contentions)
{
    CounterTask task_a;
    CounterTask task_b;
    unsigned int shared_counter = 0u;
    unsigned int contentions = 0u;
    int tid_a;
    int tid_b;

    threads_init();

    task_a.mutex = mutex;
    task_a.semaphore = semaphore;
    task_a.counter = &shared_counter;
    task_a.contentions = &contentions;
    task_a.cached_value = 0u;
    task_a.holding_lock = 0;
    task_a.phase = 0;
    task_a.completed_steps = 0u;
    task_a.total_steps = steps_per_thread;

    task_b = task_a;

    tid_a = thread_create("worker_A", counter_step, &task_a);
    tid_b = thread_create("worker_B", counter_step, &task_b);

    if (tid_a < 0 || tid_b < 0)
    {
        return -1;
    }

    if (threads_run(steps_per_thread * 6u) != 0)
    {
        return -1;
    }

    if (out_counter != 0)
    {
        *out_counter = shared_counter;
    }
    if (out_contentions != 0)
    {
        *out_contentions = contentions;
    }

    return 0;
}

int threads_demo_run(ThreadsDemoReport *report)
{
    KernelMutex mutex;
    const unsigned int per_thread = 5u;
    const unsigned int expected = per_thread * 2u;
    unsigned int unprotected_actual = 0u;
    unsigned int protected_actual = 0u;
    unsigned int contentions = 0u;

    if (run_counter_experiment(
            0, 0, per_thread, &unprotected_actual, 0) != 0)
    {
        return -1;
    }

    mutex_init(&mutex);
    if (run_counter_experiment(
            &mutex, 0, per_thread, &protected_actual, &contentions) != 0)
    {
        return -1;
    }

    if (report != 0)
    {
        report->increments_per_thread = per_thread;
        report->expected_count = expected;
        report->unprotected_actual = unprotected_actual;
        report->unprotected_lost = expected - unprotected_actual;
        report->protected_actual = protected_actual;
        report->protected_lost = expected - protected_actual;
        report->mutex_contentions = contentions;
    }

    if (unprotected_actual >= expected || protected_actual != expected)
    {
        return -1;
    }

    return 0;
}

int threads_demo(void)
{
    return threads_demo_run(0);
}

int synchronization_demo_run(SyncDemoReport *report)
{
    KernelMutex mutex;
    KernelSemaphore semaphore;
    KernelSemaphore binary_sem;
    SyncDemoReport local;
    unsigned int sem_counter = 0u;
    unsigned int sem_contentions = 0u;

    mutex_init(&mutex);

    local.mutex_t1_lock = mutex_lock(&mutex, 1);
    local.mutex_owner_during_lock = mutex.owner_tid;
    local.mutex_t2_blocked = mutex_lock(&mutex, 2);
    local.mutex_t2_unlock_rejected = mutex_unlock(&mutex, 2);
    local.mutex_t1_unlock = mutex_unlock(&mutex, 1);
    local.mutex_owner_after_unlock = mutex.owner_tid;

    if (local.mutex_t1_lock != 0 ||
        local.mutex_t2_blocked != 1 ||
        local.mutex_owner_during_lock != 1 ||
        local.mutex_t2_unlock_rejected != -1 ||
        local.mutex_t1_unlock != 0 ||
        local.mutex_owner_after_unlock != -1)
    {
        return -1;
    }

    local.sem_init_val = 1u;
    local.sem_max_val = 2u;
    if (semaphore_init(&semaphore, local.sem_init_val, local.sem_max_val) != 0)
    {
        return -1;
    }

    local.sem_wait1_ok = semaphore_wait(&semaphore);
    local.sem_val_after_wait1 = semaphore.value;
    local.sem_wait2_rejected = semaphore_wait(&semaphore);
    local.sem_sig1_ok = semaphore_signal(&semaphore);
    local.sem_sig2_ok = semaphore_signal(&semaphore);
    local.sem_val_at_max = semaphore.value;
    local.sem_sig3_rejected = semaphore_signal(&semaphore);

    if (local.sem_wait1_ok != 0 ||
        local.sem_wait2_rejected != 1 ||
        local.sem_sig1_ok != 0 ||
        local.sem_sig2_ok != 0 ||
        local.sem_sig3_rejected != -1)
    {
        return -1;
    }

    if (semaphore_init(&binary_sem, 1u, 1u) != 0)
    {
        return -1;
    }

    local.sem_counter_expected = 10u;
    if (run_counter_experiment(
            0, &binary_sem, 5u, &sem_counter, &sem_contentions) != 0)
    {
        return -1;
    }
    local.sem_counter_actual = sem_counter;
    local.sem_contentions = sem_contentions;

    if (report != 0)
    {
        *report = local;
    }

    return (sem_counter == local.sem_counter_expected) ? 0 : -1;
}

int synchronization_demo(void)
{
    return synchronization_demo_run(0);
}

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

int deadlock_demo_run(DeadlockDemoReport *report)
{
    DeadlockDemoReport local;
    unsigned int i;

    for (i = 0u; i < DEADLOCK_MAX_PROCESSES; i++)
    {
        local.safe_deadlocked[i] = 0u;
        local.cycle_deadlocked[i] = 0u;
        local.recovered_deadlocked[i] = 0u;
    }

    /* Safe scenario: P0 holds R0 and finishes, letting P1 acquire R0. */
    reset_deadlock_system(&local.safe_sys);
    local.safe_sys.process_count = 2u;
    local.safe_sys.resource_count = 1u;
    local.safe_sys.allocation[0][0] = 1u;
    local.safe_sys.request[1][0] = 1u;

    local.safe_count = deadlock_detect(
        &local.safe_sys, local.safe_deadlocked, DEADLOCK_MAX_PROCESSES);
    if (local.safe_count != 0)
    {
        return -1;
    }

    /* Deadlock scenario: P0 holds R0 & requests R1; P1 holds R1 & requests R0. */
    reset_deadlock_system(&local.cycle_sys);
    local.cycle_sys.process_count = 3u;
    local.cycle_sys.resource_count = 2u;
    local.cycle_sys.allocation[0][0] = 1u;
    local.cycle_sys.request[0][1] = 1u;
    local.cycle_sys.allocation[1][1] = 1u;
    local.cycle_sys.request[1][0] = 1u;

    local.cycle_count = deadlock_detect(
        &local.cycle_sys, local.cycle_deadlocked, DEADLOCK_MAX_PROCESSES);
    if (local.cycle_count != 2 ||
        local.cycle_deadlocked[0] != 0u ||
        local.cycle_deadlocked[1] != 1u)
    {
        return -1;
    }

    /* Recovery scenario: preempt/terminate victim P0 and release its R0. */
    local.recovered_sys = local.cycle_sys;
    local.recovered_sys.available[0] += local.recovered_sys.allocation[0][0];
    local.recovered_sys.allocation[0][0] = 0u;
    local.recovered_sys.request[0][1] = 0u;

    local.recovered_count = deadlock_detect(
        &local.recovered_sys, local.recovered_deadlocked, DEADLOCK_MAX_PROCESSES);
    if (local.recovered_count != 0)
    {
        return -1;
    }

    if (report != 0)
    {
        *report = local;
    }

    return 0;
}

int deadlock_demo(void)
{
    return deadlock_demo_run(0);
}
