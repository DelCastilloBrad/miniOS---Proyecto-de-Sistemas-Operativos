
#include "../process/process.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    ProcessInfo info;

    int pid1;
    int pid2;
    int last_pid;
    int replacement_pid;

    unsigned int i;

    process_init();

    assert(process_get_count() == 0u);
    printf("[OK] Process manager initialization\n");

    /* Validate invalid names. */
    assert(process_create(0) == PROCESS_ERROR_INVALID_NAME);
    assert(process_create("") == PROCESS_ERROR_INVALID_NAME);

    /* Create two processes. */
    pid1 = process_create("shell");
    pid2 = process_create("terminal");

    assert(pid1 == 1);
    assert(pid2 == 2);
    assert(process_get_count() == 2u);

    printf("[OK] Process creation and PID assignment\n");

    /* Validate process information. */
    assert(process_get_info(0u, &info) == 0);
    assert(info.pid == pid1);
    assert(info.state == PROCESS_READY);
    assert(info.name[0] == 's');

    assert(process_get_info(1u, &info) == 0);
    assert(info.pid == pid2);

    assert(process_get_info(2u, &info) == -1);

    printf("[OK] PCB information query\n");

    /* Terminate the first process. */
    assert(process_terminate(pid1) == 0);
    assert(process_get_count() == 1u);

    /* A terminated process cannot be terminated again. */
    assert(process_terminate(pid1) == -1);

    /* The remaining active process should be terminal. */
    assert(process_get_info(0u, &info) == 0);
    assert(info.pid == pid2);

    printf("[OK] Process termination\n");

    /* Fill all remaining available slots. */
    last_pid = pid2;

    for (i = 0u; i < PROCESS_MAX_COUNT - 1u; i++)
    {
        last_pid = process_create("worker");
        assert(last_pid > 0);
    }

    assert(process_get_count() == PROCESS_MAX_COUNT);

    /* Creating another process must fail. */
    assert(process_create("overflow") == PROCESS_ERROR_FULL);

    printf("[OK] Process table capacity limit\n");

    /* Reuse the terminated process slot. */
    assert(process_terminate(pid2) == 0);

    replacement_pid = process_create("replacement");

    assert(replacement_pid > last_pid);
    assert(process_get_count() == PROCESS_MAX_COUNT);

    printf("[OK] PCB slot reuse and unique PID\n");

    /* Validate invalid queries. */
    assert(process_get_info(0u, 0) == -1);

    printf("\nAll process manager tests passed.\n");

    return 0;
}
