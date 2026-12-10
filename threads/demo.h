#ifndef SANTIAGO_DEMO_H
#define SANTIAGO_DEMO_H

#include "../deadlock/deadlock.h"

typedef struct
{
    unsigned int increments_per_thread;
    unsigned int expected_count;
    unsigned int unprotected_actual;
    unsigned int unprotected_lost;
    unsigned int protected_actual;
    unsigned int protected_lost;
    unsigned int mutex_contentions;
} ThreadsDemoReport;

typedef struct
{
    int mutex_t1_lock;
    int mutex_t2_blocked;
    int mutex_owner_during_lock;
    int mutex_t2_unlock_rejected;
    int mutex_t1_unlock;
    int mutex_owner_after_unlock;
    unsigned int sem_init_val;
    unsigned int sem_max_val;
    int sem_wait1_ok;
    unsigned int sem_val_after_wait1;
    int sem_wait2_rejected;
    int sem_sig1_ok;
    int sem_sig2_ok;
    unsigned int sem_val_at_max;
    int sem_sig3_rejected;
    unsigned int sem_counter_expected;
    unsigned int sem_counter_actual;
    unsigned int sem_contentions;
} SyncDemoReport;

typedef struct
{
    DeadlockSystem safe_sys;
    unsigned int safe_deadlocked[DEADLOCK_MAX_PROCESSES];
    int safe_count;

    DeadlockSystem cycle_sys;
    unsigned int cycle_deadlocked[DEADLOCK_MAX_PROCESSES];
    int cycle_count;

    DeadlockSystem recovered_sys;
    unsigned int recovered_deadlocked[DEADLOCK_MAX_PROCESSES];
    int recovered_count;
} DeadlockDemoReport;

/*
 * Public entry points for the Santiago module.
 * Return 0 on success and -1 on demonstration failure.
 */
int threads_demo_run(ThreadsDemoReport *report);
int synchronization_demo_run(SyncDemoReport *report);
int deadlock_demo_run(DeadlockDemoReport *report);

int threads_demo(void);
int synchronization_demo(void);
int deadlock_demo(void);

#endif
