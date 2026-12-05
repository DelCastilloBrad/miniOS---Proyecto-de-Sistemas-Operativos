
#include "threads.h"
#include "sync.h"

#include <limits.h>

/* Internal Thread Control Block (TCB). */
typedef struct
{
    int tid;
    char name[THREAD_NAME_MAX + 1u];
    ThreadState state;
    ThreadStep step;
    void *context;
    int occupied;
} ThreadControlBlock;

static ThreadControlBlock thread_table[THREAD_MAX_COUNT];

static unsigned int next_tid = 1u;
static unsigned int active_count = 0u;

/* Copy a thread name safely. */
static int copy_name(char *destination, const char *source)
{
    unsigned int i;

    if (destination == 0 || source == 0)
    {
        return -1;
    }

    for (i = 0u; i <= THREAD_NAME_MAX; i++)
    {
        if (source[i] == '\0')
        {
            if (i == 0u)
            {
                return -1;
            }

            destination[i] = '\0';
            return 0;
        }

        if (i == THREAD_NAME_MAX)
        {
            return -1;
        }

        destination[i] = source[i];
    }

    return -1;
}

/* Initialize the thread manager. */
void threads_init(void)
{
    unsigned int i;

    for (i = 0u; i < THREAD_MAX_COUNT; i++)
    {
        thread_table[i].tid = -1;
        thread_table[i].name[0] = '\0';
        thread_table[i].state = THREAD_TERMINATED;
        thread_table[i].step = 0;
        thread_table[i].context = 0;
        thread_table[i].occupied = 0;
    }

    next_tid = 1u;
    active_count = 0u;
}

/* Create a cooperative thread. */
int thread_create(
    const char *name,
    ThreadStep step,
    void *context)
{
    unsigned int i;
    unsigned int j;
    int tid;
    char thread_name[THREAD_NAME_MAX + 1u];

    if (copy_name(thread_name, name) != 0 || step == 0)
    {
        return THREAD_ERROR_INVALID_NAME;
    }

    if (next_tid > (unsigned int)INT_MAX)
    {
        return THREAD_ERROR_INVALID_STEP;
    }

    for (i = 0u; i < THREAD_MAX_COUNT; i++)
    {
        if (!thread_table[i].occupied ||
            thread_table[i].state == THREAD_TERMINATED)
        {
            break;
        }
    }

    if (i == THREAD_MAX_COUNT)
    {
        return THREAD_ERROR_FULL;
    }

    tid = (int)next_tid++;

    thread_table[i].tid = tid;

    for (j = 0u; j <= THREAD_NAME_MAX; j++)
    {
        thread_table[i].name[j] = thread_name[j];

        if (thread_name[j] == '\0')
        {
            break;
        }
    }

    thread_table[i].state = THREAD_READY;
    thread_table[i].step = step;
    thread_table[i].context = context;
    thread_table[i].occupied = 1;

    active_count++;

    return tid;
}

/*
 * Run each READY thread once per round.
 * This is cooperative scheduling, not CPU context switching.
 */
int threads_run(unsigned int max_rounds)
{
    unsigned int round;
    unsigned int i;

    for (round = 0u; round < max_rounds; round++)
    {
        unsigned int executed = 0u;

        for (i = 0u; i < THREAD_MAX_COUNT; i++)
        {
            int result;

            if (!thread_table[i].occupied ||
                thread_table[i].state != THREAD_READY)
            {
                continue;
            }

            thread_table[i].state = THREAD_RUNNING;

            result = thread_table[i].step(
                thread_table[i].tid,
                thread_table[i].context);

            executed++;

            if (result == 1)
            {
                thread_table[i].state = THREAD_TERMINATED;
                active_count--;
            }
            else if (result == 0)
            {
                thread_table[i].state = THREAD_READY;
            }
            else
            {
                thread_table[i].state = THREAD_TERMINATED;
                active_count--;
                return THREAD_ERROR_INVALID_STEP;
            }
        }

        if (active_count == 0u)
        {
            return 0;
        }

        if (executed == 0u)
        {
            return -1;
        }
    }

    return (active_count == 0u) ? 0 : -1;
}

/* Return the number of active threads. */
unsigned int threads_get_count(void)
{
    return active_count;
}

/* Get information about an active thread. */
int thread_get_info(unsigned int index, ThreadInfo *out)
{
    unsigned int i;
    unsigned int current_index = 0u;

    if (out == 0)
    {
        return -1;
    }

    for (i = 0u; i < THREAD_MAX_COUNT; i++)
    {
        if (thread_table[i].occupied &&
            thread_table[i].state != THREAD_TERMINATED)
        {

            if (current_index == index)
            {
                unsigned int j;

                out->tid = thread_table[i].tid;
                out->state = thread_table[i].state;

                for (j = 0u; j <= THREAD_NAME_MAX; j++)
                {
                    out->name[j] = thread_table[i].name[j];

                    if (out->name[j] == '\0')
                    {
                        break;
                    }
                }

                return 0;
            }

            current_index++;
        }
    }

    return -1;
}

/* Shared counter demonstration. */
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

/* Run two cooperative threads sharing a protected counter. */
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
    