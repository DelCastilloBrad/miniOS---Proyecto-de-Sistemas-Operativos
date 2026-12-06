#include "demo.h"

#include "threads.h"
#include "sync.h"
#include "../deadlock/deadlock.h"

/*
 * Cooperative thread demonstration.
 *
 * A thread performs one step per scheduler round.
 * Returning 1 marks the thread as completed.
 */
typedef struct
{
    const char *name;
    int remaining_steps;
    int completed;
} DemoTask;

static int demo_task_step(int tid, void *context)
{
    DemoTask *task = (DemoTask *)context;

    if (task == 0)
        return -1;

    if (task->remaining_steps <= 0)
    {
        task->completed = 1;
        return 1;
    }

    task->remaining_steps--;

    (void)tid;

    if (task->remaining_steps == 0)
    {
        task->completed = 1;
        return 1;
    }

    return 0;
}

void threads_demo(void)
{
    static DemoTask task_a;
    static DemoTask task_b;

    task_a.name = "Task A";
    task_a.remaining_steps = 3;
    task_a.completed = 0;

    task_b.name = "Task B";
    task_b.remaining_steps = 3;
    task_b.completed = 0;

    threads_init();

    thread_create(task_a.name, demo_task_step, &task_a);
    thread_create(task_b.name, demo_task_step, &task_b);

    threads_run(3u);
}

/*
 * Synchronization demonstration.
 *
 * The actual mutex and semaphore operations remain
 * implemented by sync.c.
 *
 * This entry point is intentionally kept separate so
 * it can be connected to the shell without modifying
 * the kernel.
 */
void synchronization_demo(void)
{
    /*
     * The detailed mutex/semaphore test is performed
     * by tests/santiago_day2_test.c.
     *
     * Keep this function as the integration point for
     * the future shell command.
     */
}

/*
 * Deadlock demonstration.
 *
 * The complete resource matrices are tested by
 * tests/santiago_day2_test.c.
 */
void deadlock_demo(void)
{
    /*
     * Keep this function as the integration point for
     * the future shell command.
     */
}