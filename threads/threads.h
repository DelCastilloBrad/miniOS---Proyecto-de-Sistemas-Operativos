
#ifndef THREADS_H
#define THREADS_H

#define THREAD_MAX_COUNT 8u
#define THREAD_NAME_MAX 31u

#define THREAD_ERROR_INVALID_NAME (-1)
#define THREAD_ERROR_FULL (-2)
#define THREAD_ERROR_INVALID_STEP (-3)

/* Thread execution states. */
typedef enum
{
    THREAD_READY = 0,
    THREAD_RUNNING,
    THREAD_BLOCKED,
    THREAD_TERMINATED
} ThreadState;

/*
 * A thread executes one step each time the cooperative
 * scheduler selects it.
 *
 * Return:
 * 0  -> Continue execution.
 * 1  -> Thread has finished.
 * -1 -> Execution error.
 */
typedef int (*ThreadStep)(int tid, void *context);

typedef struct
{
    int tid;
    char name[THREAD_NAME_MAX + 1u];
    ThreadState state;
} ThreadInfo;

/* Initialize the thread manager. */
void threads_init(void);

/* Create a cooperative thread. */
int thread_create(
    const char *name,
    ThreadStep step,
    void *context);

/* Execute cooperative scheduling rounds. */
int threads_run(unsigned int max_rounds);

/* Return the number of active threads. */
unsigned int threads_get_count(void);

/* Obtain information about an active thread. */
int thread_get_info(unsigned int index, ThreadInfo *out);

/* Update the state of an active thread (e.g. THREAD_BLOCKED / THREAD_READY). */
int thread_set_state(int tid, ThreadState new_state);

/* Run the thread demonstration. */
int threads_demo(void);

#endif
