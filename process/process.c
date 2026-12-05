
#include "process.h"
#include <limits.h>

/*
 * Internal representation of a Process Control Block (PCB).
 * This structure is private to the process manager.
 */
typedef struct
{
    int pid;
    char name[PROCESS_NAME_MAX + 1u];
    ProcessState state;
    int occupied;
} ProcessControlBlock;

/* Static process table managed by the kernel. */
static ProcessControlBlock process_table[PROCESS_MAX_COUNT];

static unsigned int next_pid = 1u;
static unsigned int active_count = 0u;

/*
 * Copy a process name safely.
 * Returns 0 on success and -1 if the name is invalid.
 */
static int process_copy_name(
    char *destination,
    const char *source)
{
    unsigned int i;

    if (destination == 0 || source == 0)
    {
        return -1;
    }

    for (i = 0u; i <= PROCESS_NAME_MAX; i++)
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

        if (i == PROCESS_NAME_MAX)
        {
            return -1;
        }

        destination[i] = source[i];
    }

    return -1;
}

/* Initialize the process manager. */
void process_init(void)
{
    unsigned int i;

    for (i = 0u; i < PROCESS_MAX_COUNT; i++)
    {
        process_table[i].pid = PROCESS_INVALID_PID;
        process_table[i].name[0] = '\0';
        process_table[i].state = PROCESS_TERMINATED;
        process_table[i].occupied = 0;
    }

    next_pid = 1u;
    active_count = 0u;
}

/* Create a new process. */
int process_create(const char *name)
{
    unsigned int i;
    int pid;

    char process_name[PROCESS_NAME_MAX + 1u];

    if (process_copy_name(process_name, name) != 0)
    {
        return PROCESS_ERROR_INVALID_NAME;
    }

    if (next_pid > (unsigned int)INT_MAX)
    {
        return PROCESS_ERROR_PID_EXHAUSTED;
    }

    /* Find an available PCB slot. */
    for (i = 0u; i < PROCESS_MAX_COUNT; i++)
    {
        if (!process_table[i].occupied ||
            process_table[i].state == PROCESS_TERMINATED)
        {
            break;
        }
    }

    if (i == PROCESS_MAX_COUNT)
    {
        return PROCESS_ERROR_FULL;
    }

    pid = (int)next_pid;
    next_pid++;

    process_table[i].pid = pid;

    for (unsigned int j = 0u; j <= PROCESS_NAME_MAX; j++)
    {
        process_table[i].name[j] = process_name[j];

        if (process_name[j] == '\0')
        {
            break;
        }
    }

    process_table[i].state = PROCESS_READY;
    process_table[i].occupied = 1;

    active_count++;

    return pid;
}

/* Terminate an active process. */
int process_terminate(int pid)
{
    unsigned int i;

    if (pid <= 0)
    {
        return -1;
    }

    for (i = 0u; i < PROCESS_MAX_COUNT; i++)
    {
        if (process_table[i].occupied &&
            process_table[i].pid == pid &&
            process_table[i].state != PROCESS_TERMINATED)
        {

            process_table[i].state = PROCESS_TERMINATED;
            active_count--;

            return 0;
        }
    }

    return -1;
}

/* Return the number of active processes. */
unsigned int process_get_count(void)
{
    return active_count;
}

/* Retrieve an active process by its index. */
int process_get_info(unsigned int index, ProcessInfo *out)
{
    unsigned int i;
    unsigned int current_index = 0u;

    if (out == 0)
    {
        return -1;
    }

    for (i = 0u; i < PROCESS_MAX_COUNT; i++)
    {
        if (process_table[i].occupied &&
            process_table[i].state != PROCESS_TERMINATED)
        {

            if (current_index == index)
            {
                out->pid = process_table[i].pid;
                out->state = process_table[i].state;

                for (unsigned int j = 0u;
                     j <= PROCESS_NAME_MAX;
                     j++)
                {

                    out->name[j] = process_table[i].name[j];

                    if (process_table[i].name[j] == '\0')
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
