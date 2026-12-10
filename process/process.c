#include "process.h"
#include "../include/common.h"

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

/* Reset scheduling output metrics while keeping arrival_time and burst_time. */
static void reset_schedule_metrics(ProcessInfo *process)
{
    process->remaining_time = process->burst_time;
    process->start_time = 0u;
    process->completion_time = 0u;
    process->waiting_time = 0u;
    process->turnaround_time = 0u;
}

/* Collect active schedulable processes and sort by (arrival_time, pid). */
static unsigned int collect_sorted_processes(unsigned int *order)
{
    unsigned int count = 0u;
    unsigned int i;

    for (i = 0u; i < PROCESS_MAX; i++)
    {
        if (process_used[i] &&
            (process_table[i].state == PROCESS_READY ||
             process_table[i].state == PROCESS_RUNNING) &&
            process_table[i].burst_time > 0u)
        {
            order[count++] = i;
        }
    }

    for (i = 1u; i < count; i++)
    {
        unsigned int key = order[i];
        unsigned int j = i;

        while (j > 0u)
        {
            const ProcessInfo *prev = &process_table[order[j - 1u]];
            const ProcessInfo *curr = &process_table[key];

            if (prev->arrival_time < curr->arrival_time ||
                (prev->arrival_time == curr->arrival_time &&
                 prev->pid <= curr->pid))
            {
                break;
            }

            order[j] = order[j - 1u];
            j--;
        }

        order[j] = key;
    }

    return count;
}

static void record_slice(
    SchedulerSlice *slices,
    unsigned int slice_capacity,
    unsigned int *slice_count,
    int pid,
    unsigned int start_time,
    unsigned int end_time)
{
    if (slices != 0 && *slice_count < slice_capacity)
    {
        slices[*slice_count].pid = pid;
        slices[*slice_count].start_time = start_time;
        slices[*slice_count].end_time = end_time;
    }

    (*slice_count)++;
}

static void write_slice_count(
    SchedulerSlice *slices,
    unsigned int slice_capacity,
    unsigned int *out_slice_count,
    unsigned int total_slices)
{
    if (out_slice_count == 0)
    {
        return;
    }

    if (slices != 0 && total_slices > slice_capacity)
    {
        *out_slice_count = slice_capacity;
    }
    else
    {
        *out_slice_count = total_slices;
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
        reset_schedule_metrics(&process_table[i]);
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
        return PROCESS_ERROR_INVALID_NAME;
    }

    if (next_pid > (unsigned int)INT_MAX)
    {
        return PROCESS_ERROR_PID_EXHAUSTED;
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
            reset_schedule_metrics(process);

            process_used[i] = 1;

            return process->pid;
        }
    }

    return PROCESS_ERROR_FULL;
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

int process_set_burst(
    int pid,
    unsigned int arrival_time,
    unsigned int burst_time)
{
    int index = find_process(pid);
    ProcessInfo *process;

    if (index < 0)
    {
        return PROCESS_INVALID_PID;
    }

    if (burst_time == 0u || arrival_time > UINT_MAX - burst_time)
    {
        return PROCESS_ERROR_INVALID_ARG;
    }

    process = &process_table[index];
    process->arrival_time = arrival_time;
    process->burst_time = burst_time;
    reset_schedule_metrics(process);

    return 0;
}

int process_advance_pid(unsigned int next_value)
{
    if (next_value < next_pid || next_value > (unsigned int)INT_MAX + 1u)
    {
        return PROCESS_ERROR_INVALID_ARG;
    }

    next_pid = next_value;
    return 0;
}

static void enqueue_arrived_processes(
    const unsigned int *order,
    unsigned int count,
    unsigned int current_time,
    unsigned int *next_arrival,
    unsigned int *queue,
    unsigned int *tail,
    unsigned int *queued)
{
    while (*next_arrival < count &&
           process_table[order[*next_arrival]].arrival_time <= current_time)
    {
        queue[*tail] = *next_arrival;
        *tail = (*tail + 1u) % PROCESS_MAX;
        (*queued)++;
        (*next_arrival)++;
    }
}

static int validate_schedule_timeline(
    const unsigned int *order,
    unsigned int count)
{
    unsigned int sim_time = 0u;
    unsigned int i;

    for (i = 0u; i < count; i++)
    {
        const ProcessInfo *process = &process_table[order[i]];
        unsigned int start = (sim_time > process->arrival_time)
                                 ? sim_time
                                 : process->arrival_time;

        if (start > UINT_MAX - process->burst_time)
        {
            return PROCESS_ERROR_INVALID_ARG;
        }

        sim_time = start + process->burst_time;
    }

    return 0;
}

int process_schedule_fcfs(
    SchedulerSlice *slices,
    unsigned int slice_capacity,
    unsigned int *out_slice_count)
{
    unsigned int order[PROCESS_MAX];
    unsigned int count;
    unsigned int current_time = 0u;
    unsigned int slice_count = 0u;
    unsigned int i;

    if (slices == 0 && slice_capacity > 0u)
    {
        return PROCESS_ERROR_INVALID_ARG;
    }

    count = collect_sorted_processes(order);

    if (count == 0u)
    {
        write_slice_count(slices, slice_capacity, out_slice_count, 0u);
        return PROCESS_ERROR_NO_PROCESSES;
    }

    if (validate_schedule_timeline(order, count) != 0)
    {
        return PROCESS_ERROR_INVALID_ARG;
    }

    for (i = 0u; i < count; i++)
    {
        ProcessInfo *process = &process_table[order[i]];
        unsigned int start = (current_time > process->arrival_time)
                                 ? current_time
                                 : process->arrival_time;
        unsigned int end = start + process->burst_time;

        process->start_time = start;
        process->completion_time = end;
        process->waiting_time = start - process->arrival_time;
        process->turnaround_time = end - process->arrival_time;
        process->remaining_time = 0u;
        process->state = PROCESS_READY;

        record_slice(
            slices, slice_capacity, &slice_count, process->pid, start, end);
        current_time = end;
    }

    write_slice_count(slices, slice_capacity, out_slice_count, slice_count);
    return (int)count;
}

int process_schedule_rr(
    unsigned int quantum,
    SchedulerSlice *slices,
    unsigned int slice_capacity,
    unsigned int *out_slice_count)
{
    unsigned int order[PROCESS_MAX];
    unsigned int remaining[PROCESS_MAX];
    unsigned int first_start[PROCESS_MAX];
    int started[PROCESS_MAX];
    unsigned int queue[PROCESS_MAX];
    unsigned int head = 0u;
    unsigned int tail = 0u;
    unsigned int queued = 0u;
    unsigned int next_arrival = 0u;
    unsigned int completed = 0u;
    unsigned int current_time = 0u;
    unsigned int slice_count = 0u;
    unsigned int count;
    unsigned int i;

    if (quantum == 0u || (slices == 0 && slice_capacity > 0u))
    {
        return PROCESS_ERROR_INVALID_ARG;
    }

    count = collect_sorted_processes(order);

    if (count == 0u)
    {
        write_slice_count(slices, slice_capacity, out_slice_count, 0u);
        return PROCESS_ERROR_NO_PROCESSES;
    }

    if (validate_schedule_timeline(order, count) != 0)
    {
        return PROCESS_ERROR_INVALID_ARG;
    }

    for (i = 0u; i < count; i++)
    {
        ProcessInfo *process = &process_table[order[i]];

        reset_schedule_metrics(process);
        remaining[i] = process->burst_time;
        first_start[i] = 0u;
        started[i] = 0;
    }

    while (completed < count)
    {
        unsigned int cur;
        ProcessInfo *process;
        unsigned int exec;
        unsigned int end;

        if (queued == 0u)
        {
            unsigned int arrival = process_table[order[next_arrival]].arrival_time;

            if (current_time < arrival)
            {
                current_time = arrival;
            }

            enqueue_arrived_processes(
                order, count, current_time,
                &next_arrival, queue, &tail, &queued);
        }

        cur = queue[head];
        head = (head + 1u) % PROCESS_MAX;
        queued--;

        process = &process_table[order[cur]];

        if (!started[cur])
        {
            started[cur] = 1;
            first_start[cur] = current_time;
        }

        exec = (remaining[cur] < quantum) ? remaining[cur] : quantum;
        end = current_time + exec;

        record_slice(
            slices, slice_capacity, &slice_count, process->pid, current_time, end);

        current_time = end;
        remaining[cur] -= exec;

        /* Enqueue new arrivals up to current_time before re-queuing cur. */
        enqueue_arrived_processes(
            order, count, current_time,
            &next_arrival, queue, &tail, &queued);

        if (remaining[cur] > 0u)
        {
            queue[tail] = cur;
            tail = (tail + 1u) % PROCESS_MAX;
            queued++;
        }
        else
        {
            process->start_time = first_start[cur];
            process->completion_time = current_time;
            process->turnaround_time = current_time - process->arrival_time;
            process->waiting_time =
                process->turnaround_time - process->burst_time;
            process->remaining_time = 0u;
            process->state = PROCESS_READY;
            completed++;
        }
    }

    write_slice_count(slices, slice_capacity, out_slice_count, slice_count);
    return (int)count;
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

int process_get_by_pid(int pid, ProcessInfo *out)
{
    int index;

    if (out == 0)
    {
        return -1;
    }

    index = find_process(pid);
    if (index < 0)
    {
        return -1;
    }

    *out = process_table[index];
    return 0;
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
