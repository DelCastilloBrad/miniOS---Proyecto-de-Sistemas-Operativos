
#ifndef PROCESS_H
#define PROCESS_H

#define PROCESS_MAX_COUNT 16u
#define PROCESS_NAME_MAX 31u

#define PROCESS_MAX PROCESS_MAX_COUNT

#define PROCESS_INVALID_PID (-1)
#define PROCESS_ERROR_INVALID_NAME (-1)
#define PROCESS_ERROR_FULL (-2)
#define PROCESS_ERROR_PID_EXHAUSTED (-3)
#define PROCESS_ERROR_INVALID_ARG (-4)
#define PROCESS_ERROR_NO_PROCESSES (-5)

typedef enum
{
    PROCESS_NEW = 0,
    PROCESS_READY,
    PROCESS_RUNNING,
    PROCESS_BLOCKED,
    PROCESS_TERMINATED
} ProcessState;

typedef struct
{
    int pid;
    char name[PROCESS_NAME_MAX + 1];
    ProcessState state;

    unsigned int arrival_time;
    unsigned int burst_time;
    unsigned int remaining_time;
    unsigned int start_time;
    unsigned int completion_time;
    unsigned int waiting_time;
    unsigned int turnaround_time;
} ProcessInfo;

typedef struct
{
    int pid;
    unsigned int start_time;
    unsigned int end_time;
} SchedulerSlice;

/* Initialize the process manager. */
void process_init(void);

/* Create a process and return its PID or a negative error code. */
int process_create(const char *name);

/* Terminate a process using its PID. Returns 0 on success. */
int process_terminate(int pid);

int process_set_state(int pid, ProcessState new_state);

/*
 * Register arrival_time and burst_time for an active process.
 * Initializes remaining_time = burst_time and resets scheduling metrics.
 * Returns 0 on success or a negative error code.
 */
int process_set_burst(
    int pid,
    unsigned int arrival_time,
    unsigned int burst_time);

/*
 * Advance next_pid monotonically without allowing PID regression.
 * Returns 0 on success or PROCESS_ERROR_INVALID_ARG if next_value < current.
 */
int process_advance_pid(unsigned int next_value);

/*
 * Run deterministic FCFS simulation over active processes with burst_time > 0.
 * Stores up to slice_capacity execution slices when slices != 0.
 * Returns the number of scheduled processes (> 0) or a negative error code.
 */
int process_schedule_fcfs(
    SchedulerSlice *slices,
    unsigned int slice_capacity,
    unsigned int *out_slice_count);

/*
 * Run deterministic Round Robin simulation (quantum > 0) over active
 * processes with burst_time > 0.
 * Stores up to slice_capacity execution slices when slices != 0.
 * Returns the number of scheduled processes (> 0) or a negative error code.
 */
int process_schedule_rr(
    unsigned int quantum,
    SchedulerSlice *slices,
    unsigned int slice_capacity,
    unsigned int *out_slice_count);

/* Return the number of active processes. */
unsigned int process_get_count(void);

/* Get an active process by its index. Returns 0 on success. */
int process_get_info(unsigned int index, ProcessInfo *out);

/* Get an active process by its PID. Returns 0 on success. */
int process_get_by_pid(int pid, ProcessInfo *out);

const char *process_state_name(ProcessState state);

#endif
