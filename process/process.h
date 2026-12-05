
#ifndef PROCESS_H
#define PROCESS_H

#define PROCESS_MAX_COUNT 16u
#define PROCESS_NAME_MAX 31u

#define PROCESS_INVALID_PID (-1)
#define PROCESS_ERROR_INVALID_NAME (-1)
#define PROCESS_ERROR_FULL (-2)
#define PROCESS_ERROR_PID_EXHAUSTED (-3)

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
    char name[PROCESS_NAME_MAX + 1u];
    ProcessState state;
} ProcessInfo;

/* Initialize the process manager. */
void process_init(void);

/* Create a process and return its PID or a negative error code. */
int process_create(const char *name);

/* Terminate a process using its PID. Returns 0 on success. */
int process_terminate(int pid);

/* Return the number of active processes. */
unsigned int process_get_count(void);

/* Get an active process by its index. Returns 0 on success. */
int process_get_info(unsigned int index, ProcessInfo *out);

#endif
