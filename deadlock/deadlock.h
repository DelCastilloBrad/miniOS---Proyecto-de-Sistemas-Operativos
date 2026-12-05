
#ifndef DEADLOCK_H
#define DEADLOCK_H

#define DEADLOCK_MAX_PROCESSES 4u
#define DEADLOCK_MAX_RESOURCES 4u

typedef struct
{
    unsigned int process_count;
    unsigned int resource_count;

    /* Resources currently allocated to each process. */
    unsigned int allocation[DEADLOCK_MAX_PROCESSES][DEADLOCK_MAX_RESOURCES];

    /* Additional resources requested by each process. */
    unsigned int request[DEADLOCK_MAX_PROCESSES][DEADLOCK_MAX_RESOURCES];

    /* Currently available resources. */
    unsigned int available[DEADLOCK_MAX_RESOURCES];

} DeadlockSystem;

/*
 * Detect deadlocked processes.
 *
 * Returns:
 * >= 0 -> Number of deadlocked processes.
 * -1   -> Invalid input.
 *
 * deadlocked receives the indexes of the affected processes.
 */
int deadlock_detect(
    const DeadlockSystem *system,
    unsigned int *deadlocked,
    unsigned int capacity);

/* Execute predefined deadlock demonstrations. */
int deadlock_demo(void);

#endif
