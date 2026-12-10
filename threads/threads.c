
#include "threads.h"

#include "../include/common.h"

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
                if (thread_table[i].state != THREAD_TERMINATED)
                {
                    thread_table[i].state = THREAD_TERMINATED;
                    active_count--;
                }
            }
            else if (result == 0)
            {
                if (thread_table[i].state == THREAD_RUNNING)
                {
                    thread_table[i].state = THREAD_READY;
                }
            }
            else
            {
                if (thread_table[i].state != THREAD_TERMINATED)
                {
                    thread_table[i].state = THREAD_TERMINATED;
                    active_count--;
                }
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

/* Update the state of an active thread. */
int thread_set_state(int tid, ThreadState new_state)
{
    unsigned int i;

    if (tid <= 0 ||
        new_state < THREAD_READY ||
        new_state > THREAD_TERMINATED)
    {
        return -1;
    }

    for (i = 0u; i < THREAD_MAX_COUNT; i++)
    {
        if (thread_table[i].occupied &&
            thread_table[i].state != THREAD_TERMINATED &&
            thread_table[i].tid == tid)
        {
            if (new_state == THREAD_TERMINATED)
            {
                thread_table[i].state = THREAD_TERMINATED;
                active_count--;
            }
            else
            {
                thread_table[i].state = new_state;
            }
            return 0;
        }
    }

    return -1;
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