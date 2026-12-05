
#include <stdio.h>
#include <string.h>
#include "process.h"

static int tests_passed = 0;
static int tests_failed = 0;

static void check(int condition, const char *description)
{
    if (condition)
    {
        printf("[OK] %s\n", description);
        tests_passed++;
    }
    else
    {
        printf("[FAIL] %s\n", description);
        tests_failed++;
    }
}

int main(void)
{
    int pid1;
    int pid2;
    int pid3;
    int pid4;
    unsigned int i;
    ProcessInfo info;

    printf("=== PROCESS MANAGER DAY 2 TESTS ===\n\n");

    process_init();

    check(process_get_count() == 0,
          "Process manager initialization");

    pid1 = process_create("shell");
    pid2 = process_create("worker");

    check(pid1 > 0 && pid2 > pid1,
          "Unique PID assignment");

    check(process_get_count() == 2,
          "Process creation and active count");

    check(process_get_info(0, &info) == 0 &&
              info.pid == pid1 &&
              strcmp(info.name, "shell") == 0 &&
              info.state == PROCESS_READY,
          "PCB information query");

    check(process_set_state(pid1, PROCESS_RUNNING) == 0,
          "READY to RUNNING transition");

    check(process_set_state(pid1, PROCESS_BLOCKED) == 0,
          "RUNNING to BLOCKED transition");

    check(process_set_state(pid1, PROCESS_READY) == 0,
          "BLOCKED to READY transition");

    check(process_set_state(pid1, PROCESS_RUNNING) == 0,
          "READY to RUNNING transition again");

    check(process_set_state(pid1, PROCESS_NEW) == -1,
          "Invalid state transition rejected");

    check(process_terminate(pid1) == 0,
          "Process termination");

    check(process_terminate(pid1) == -1,
          "Repeated termination rejected");

    check(process_get_count() == 1,
          "Terminated process excluded from active count");

    check(process_get_info(0, &info) == 0 &&
              info.pid == pid2,
          "Active process enumeration");

    check(process_get_info(1, &info) == -1,
          "Invalid process index rejected");

    check(process_get_info(0, NULL) == -1,
          "Null output pointer rejected");

    check(process_create("") == -1 &&
              process_create(NULL) == -1,
          "Invalid process names rejected");

    /*
     * Fill all available slots.
     * One previous slot is reusable because pid1 terminated.
     */
    for (i = 0; i < PROCESS_MAX - 1; i++)
    {
        char name[PROCESS_NAME_MAX + 1];
        unsigned int j;

        const char prefix[] = "task";

        for (j = 0; j < sizeof(prefix); j++)
            name[j] = prefix[j];

        name[sizeof(prefix) - 1] = '\0';

        name[4] = (char)('0' + (i % 10));
        name[5] = '\0';

        if (process_create(name) < 0)
            break;
    }

    check(process_get_count() == PROCESS_MAX,
          "Process table capacity");

    check(process_create("overflow") == -1,
          "Process table overflow rejected");

    check(process_terminate(pid2) == 0,
          "Free process table slot");

    pid3 = process_create("replacement");

    check(pid3 > pid2,
          "Slot reuse with a new unique PID");

    check(process_get_info(0, &info) == 0,
          "Process information remains accessible");

    pid4 = process_create("last");

    check(pid4 == -1,
          "Capacity remains enforced after slot reuse");

    printf("\nTests passed: %d\n", tests_passed);
    printf("Tests failed: %d\n", tests_failed);

    if (tests_failed == 0)
    {
        printf("\nAll process manager Day 2 tests passed.\n");
        return 0;
    }

    printf("\nSome process manager tests failed.\n");
    return 1;
}
