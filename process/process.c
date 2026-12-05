#include "process.h"
#include <limits.h>

static ProcessInfo process_table[PROCESS_MAX];
static int process_used[PROCESS_MAX];
static unsigned int next_pid = 1u;

static int process_copy_name(char *destination, const char *source)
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

static int find_process(int pid)
{
    unsigned int i;

    if (pid <= 0)
    {
        return -1;
    }

    for (i = 0u; i < PROCESS_MAX; i++)
    {
        if (process_used[i] &&
            process_table[i].state != PROCESS_TERMINATED &&
            process_table[i].pid == pid)
        {
            return (int)i;
        }
    }

    return -1;
}

static int valid_transition(ProcessState current, ProcessState next)
{
    if (current == next)
    {
        return 1;
    }

    switch (current)
    {
    case PROCESS_NEW:
        return next == PROCESS_READY || next == PROCESS_TERMINATED;

    case PROCESS_READY:
        return next == PROCESS_RUNNING ||
               next == PROCESS_BLOCKED ||
               next == PROCESS_TERMINATED;

    case PROCESS_RUNNING:
        return next == PROCESS_READY ||
               next == PROCESS_BLOCKED ||
               next == PROCESS_TERMINATED;

    case PROCESS_BLOCKED:
        return next == PROCESS_READY || next == PROCESS_TERMINATED;

    case PROCESS_TERMINATED:
    default:
        return 0;
    }
}

void process_init(void)
{
    unsigned int i;

    for (i = 0u; i < PROCESS_MAX; i++)
    {
        process_table[i].pid = -1;
        process_table[i].name[0] = '\0';
        process_table[i].state = PROCESS_TERMINATED;
        process_table[i].arrival_time = 0u;
        process_table[i].burst_time = 0u;
        process_table[i].remaining_time = 0u;
        process_table[i].waiting_time = 0u;
        process_table[i].turnaround_time = 0u;
        process_used[i] = 0;
    }

    next_pid = 1u;
}

int process_create(const char *name)
{
    unsigned int i;
    char validated_name[PROCESS_NAME_MAX + 1];

    if (process_copy_name(validated_name, name) != 0)
    {
        return -1;
    }

    if (next_pid > (unsigned int)INT_MAX)
    {
        return -1;
    }

    for (i = 0u; i < PROCESS_MAX; i++)
    {
        if (!process_used[i] || process_table[i].state == PROCESS_TERMINATED)
        {
            ProcessInfo *process = &process_table[i];

            process->pid = (int)next_pid++;
            process_copy_name(process->name, validated_name);
            process->state = PROCESS_READY;

            process->arrival_time = 0u;
            process->burst_time = 0u;
            process->remaining_time = 0u;
            process->waiting_time = 0u;
            process->turnaround_time = 0u;

            process_used[i] = 1;

            return process->pid;
        }
    }

    return -1;
}

int process_terminate(int pid)
{
    int index = find_process(pid);

    if (index < 0)
    {
        return -1;
    }

    process_table[index].state = PROCESS_TERMINATED;
    process_used[index] = 0;

    return 0;
}

int process_set_state(int pid, ProcessState new_state)
{
    int index = find_process(pid);

    if (index < 0)
    {
        return -1;
    }

    if (new_state < PROCESS_NEW || new_state > PROCESS_TERMINATED)
    {
        return -1;
    }

    if (!valid_transition(process_table[index].state, new_state))
    {
        return -1;
    }

    process_table[index].state = new_state;
    if (new_state == PROCESS_TERMINATED)
    {
        process_used[index] = 0;
    }

    return 0;
}

unsigned int process_get_count(void)
{
    unsigned int i;
    unsigned int count = 0u;

    for (i = 0u; i < PROCESS_MAX; i++)
    {
        if (process_used[i] &&
            process_table[i].state != PROCESS_TERMINATED)
        {
            count++;
        }
    }

    return count;
}

int process_get_info(unsigned int index, ProcessInfo *out)
{
    unsigned int i;
    unsigned int current = 0u;

    if (out == 0)
    {
        return -1;
    }

    for (i = 0u; i < PROCESS_MAX; i++)
    {
        if (process_used[i] &&
            process_table[i].state != PROCESS_TERMINATED)
        {

            if (current == index)
            {
                *out = process_table[i];
                return 0;
            }

            current++;
        }
    }

    return -1;
}

const char *process_state_name(ProcessState state)
{
    switch (state)
    {
    case PROCESS_NEW:
        return "NEW";
    case PROCESS_READY:
        return "READY";
    case PROCESS_RUNNING:
        return "RUNNING";
    case PROCESS_BLOCKED:
        return "BLOCKED";
    case PROCESS_TERMINATED:
        return "TERMINATED";
    default:
        return "UNKNOWN";
    }
}