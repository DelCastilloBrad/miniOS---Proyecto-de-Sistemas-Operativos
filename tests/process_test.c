
#include <limits.h>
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

static void test_day2_core_and_error_codes(void)
{
    int pid1;
    int pid2;
    int pid3;
    int pid4;
    unsigned int i;
    ProcessInfo info;

    printf("=== CORE PCB & LIFECYCLE TESTS ===\n");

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

    check(process_create("") == PROCESS_ERROR_INVALID_NAME &&
              process_create(NULL) == PROCESS_ERROR_INVALID_NAME,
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

    check(process_create("overflow") == PROCESS_ERROR_FULL,
          "Process table overflow returns PROCESS_ERROR_FULL (-2)");

    check(process_terminate(pid2) == 0,
          "Free process table slot");

    pid3 = process_create("replacement");

    check(pid3 > pid2,
          "Slot reuse with a new unique PID");

    check(process_get_info(0, &info) == 0,
          "Process information remains accessible");

    pid4 = process_create("last");

    check(pid4 == PROCESS_ERROR_FULL,
          "Capacity remains enforced with PROCESS_ERROR_FULL after slot reuse");

    check(process_advance_pid(1u) == PROCESS_ERROR_INVALID_ARG,
          "PID regression rejected");

    check(process_terminate(pid3) == 0 &&
              process_advance_pid((unsigned int)INT_MAX + 1u) == 0 &&
              process_create("exhausted") == PROCESS_ERROR_PID_EXHAUSTED,
          "PID exhaustion returns PROCESS_ERROR_PID_EXHAUSTED (-3)");
}

static void test_burst_registration(void)
{
    int p1;
    int p2;
    ProcessInfo info;

    printf("\n=== BURST REGISTRATION TESTS ===\n");

    process_init();
    p1 = process_create("p1");
    p2 = process_create("p2");
    check(process_terminate(p2) == 0, "Terminate p2 for invalid-burst test");

    check(process_set_burst(p1, 2u, 5u) == 0 &&
              process_get_by_pid(p1, &info) == 0 &&
              info.arrival_time == 2u &&
              info.burst_time == 5u &&
              info.remaining_time == 5u &&
              info.waiting_time == 0u &&
              info.turnaround_time == 0u,
          "Valid burst registration initializes remaining_time");

    check(process_schedule_fcfs(NULL, 0u, NULL) == 1 &&
              process_get_by_pid(p1, &info) == 0 &&
              info.start_time == 2u &&
              info.completion_time == 7u &&
              info.waiting_time == 0u &&
              info.turnaround_time == 5u,
          "Single-process FCFS populates metrics");

    /* Invalid registrations must leave p1 intact. */
    check(process_set_burst(999, 0u, 3u) == PROCESS_INVALID_PID,
          "Nonexistent PID rejected on burst registration");
    check(process_set_burst(p2, 0u, 3u) == PROCESS_INVALID_PID,
          "Terminated PID rejected on burst registration");
    check(process_set_burst(p1, 1u, 0u) == PROCESS_ERROR_INVALID_ARG,
          "Zero burst_time rejected");
    check(process_set_burst(p1, UINT_MAX, 1u) == PROCESS_ERROR_INVALID_ARG,
          "Overflow arrival_time + burst_time rejected");

    check(process_get_by_pid(p1, &info) == 0 &&
              info.arrival_time == 2u &&
              info.burst_time == 5u &&
              info.completion_time == 7u,
          "Failed burst registration does not corrupt existing PCB");

    check(process_set_burst(p1, 1u, 4u) == 0 &&
              process_get_by_pid(p1, &info) == 0 &&
              info.arrival_time == 1u &&
              info.burst_time == 4u &&
              info.remaining_time == 4u &&
              info.start_time == 0u &&
              info.completion_time == 0u &&
              info.waiting_time == 0u &&
              info.turnaround_time == 0u,
          "Re-registering burst resets scheduling metrics");
}

static void test_fcfs(void)
{
    int p1;
    int p2;
    int p3;
    SchedulerSlice slices[PROCESS_MAX];
    unsigned int slice_count = 0u;
    ProcessInfo info1;
    ProcessInfo info2;
    ProcessInfo info3;
    unsigned int i;

    printf("\n=== FCFS SCHEDULER TESTS ===\n");

    process_init();
    check(process_schedule_fcfs(slices, PROCESS_MAX, &slice_count) ==
              PROCESS_ERROR_NO_PROCESSES,
          "FCFS rejects empty schedulable set");
    check(process_schedule_fcfs(NULL, 4u, NULL) == PROCESS_ERROR_INVALID_ARG,
          "FCFS rejects NULL slices with nonzero capacity");

    /* Standard reference case: P1(0,5), P2(1,3), P3(2,2). */
    p1 = process_create("P1");
    p2 = process_create("P2");
    p3 = process_create("P3");

    check(process_set_burst(p1, 0u, 5u) == 0 &&
              process_set_burst(p2, 1u, 3u) == 0 &&
              process_set_burst(p3, 2u, 2u) == 0,
          "Register bursts for FCFS reference case");

    check(process_schedule_fcfs(slices, PROCESS_MAX, &slice_count) == 3 &&
              slice_count == 3u,
          "FCFS schedules 3 processes");

    check(slices[0].pid == p1 && slices[0].start_time == 0u &&
              slices[0].end_time == 5u &&
              slices[1].pid == p2 && slices[1].start_time == 5u &&
              slices[1].end_time == 8u &&
              slices[2].pid == p3 && slices[2].start_time == 8u &&
              slices[2].end_time == 10u,
          "FCFS execution slice order and intervals");

    check(process_get_by_pid(p1, &info1) == 0 &&
              info1.start_time == 0u && info1.completion_time == 5u &&
              info1.waiting_time == 0u && info1.turnaround_time == 5u &&
              info1.remaining_time == 0u,
          "FCFS metrics for P1(0,5)");

    check(process_get_by_pid(p2, &info2) == 0 &&
              info2.start_time == 5u && info2.completion_time == 8u &&
              info2.waiting_time == 4u && info2.turnaround_time == 7u &&
              info2.remaining_time == 0u,
          "FCFS metrics for P2(1,3)");

    check(process_get_by_pid(p3, &info3) == 0 &&
              info3.start_time == 8u && info3.completion_time == 10u &&
              info3.waiting_time == 6u && info3.turnaround_time == 8u &&
              info3.remaining_time == 0u,
          "FCFS metrics for P3(2,2)");

    /* Tie-break by lower PID and idle CPU gaps. */
    process_init();
    p1 = process_create("tie_low");
    p2 = process_create("idle_late");
    p3 = process_create("tie_high");

    process_set_burst(p3, 4u, 2u);
    process_set_burst(p1, 4u, 3u);
    process_set_burst(p2, 12u, 4u);

    check(process_schedule_fcfs(slices, PROCESS_MAX, &slice_count) == 3 &&
              slice_count == 3u,
          "FCFS handles tie-breaks and idle CPU gaps");
    check(slices[0].pid == p1 && slices[0].start_time == 4u &&
              slices[0].end_time == 7u &&
              slices[1].pid == p3 && slices[1].start_time == 7u &&
              slices[1].end_time == 9u &&
              slices[2].pid == p2 && slices[2].start_time == 12u &&
              slices[2].end_time == 16u,
          "FCFS breaks arrival ties by lower PID and advances idle clock");

    /* Full capacity (16 processes). */
    process_init();
    for (i = 0u; i < PROCESS_MAX; i++)
    {
        char name[16];
        int pid;

        name[0] = 'F';
        name[1] = (char)('A' + i);
        name[2] = '\0';

        pid = process_create(name);
        if (pid > 0)
        {
            process_set_burst(pid, i, 2u);
        }
    }

    check(process_schedule_fcfs(slices, PROCESS_MAX, &slice_count) ==
              (int)PROCESS_MAX &&
              slice_count == PROCESS_MAX,
          "FCFS schedules full capacity (16 processes)");
}

static void test_round_robin(void)
{
    int p1;
    int p2;
    int p3;
    SchedulerSlice slices[32];
    unsigned int slice_count = 0u;
    ProcessInfo info1;
    ProcessInfo info2;
    ProcessInfo info3;

    printf("\n=== ROUND ROBIN SCHEDULER TESTS ===\n");

    process_init();
    p1 = process_create("P1");
    p2 = process_create("P2");
    p3 = process_create("P3");

    process_set_burst(p1, 0u, 5u);
    process_set_burst(p2, 1u, 3u);
    process_set_burst(p3, 2u, 2u);

    check(process_schedule_rr(0u, slices, 32u, &slice_count) ==
              PROCESS_ERROR_INVALID_ARG,
          "Round Robin rejects quantum == 0");

    /* Standard reference case: quantum = 2. */
    check(process_schedule_rr(2u, slices, 32u, &slice_count) == 3 &&
              slice_count == 6u,
          "Round Robin (q=2) schedules 3 processes in 6 slices");

    check(slices[0].pid == p1 && slices[0].start_time == 0u &&
              slices[0].end_time == 2u &&
              slices[1].pid == p2 && slices[1].start_time == 2u &&
              slices[1].end_time == 4u &&
              slices[2].pid == p3 && slices[2].start_time == 4u &&
              slices[2].end_time == 6u &&
              slices[3].pid == p1 && slices[3].start_time == 6u &&
              slices[3].end_time == 8u &&
              slices[4].pid == p2 && slices[4].start_time == 8u &&
              slices[4].end_time == 9u &&
              slices[5].pid == p1 && slices[5].start_time == 9u &&
              slices[5].end_time == 10u,
          "Round Robin (q=2) exact execution sequence");

    check(process_get_by_pid(p1, &info1) == 0 &&
              info1.completion_time == 10u && info1.waiting_time == 5u &&
              info1.turnaround_time == 10u && info1.remaining_time == 0u,
          "Round Robin (q=2) metrics for P1");

    check(process_get_by_pid(p2, &info2) == 0 &&
              info2.completion_time == 9u && info2.waiting_time == 5u &&
              info2.turnaround_time == 8u && info2.remaining_time == 0u,
          "Round Robin (q=2) metrics for P2");

    check(process_get_by_pid(p3, &info3) == 0 &&
              info3.completion_time == 6u && info3.waiting_time == 2u &&
              info3.turnaround_time == 4u && info3.remaining_time == 0u,
          "Round Robin (q=2) metrics for P3");

    /* Quantum = 1 on the same workload (10 slices total). */
    check(process_schedule_rr(1u, slices, 32u, &slice_count) == 3 &&
              slice_count == 10u,
          "Round Robin (q=1) produces 10 unit slices");

    /* Quantum > max_burst behaves like FCFS (3 slices). */
    check(process_schedule_rr(10u, slices, 32u, &slice_count) == 3 &&
              slice_count == 3u &&
              process_get_by_pid(p1, &info1) == 0 &&
              info1.waiting_time == 0u && info1.turnaround_time == 5u &&
              process_get_by_pid(p2, &info2) == 0 &&
              info2.waiting_time == 4u && info2.turnaround_time == 7u &&
              process_get_by_pid(p3, &info3) == 0 &&
              info3.waiting_time == 6u && info3.turnaround_time == 8u,
          "Round Robin (q > max_burst) matches FCFS metrics");

    /* Staggered arrivals with idle CPU gap. */
    process_init();
    p1 = process_create("S1");
    p2 = process_create("S2");
    process_set_burst(p1, 2u, 3u);
    process_set_burst(p2, 10u, 2u);

    check(process_schedule_rr(2u, slices, 32u, &slice_count) == 2 &&
              slice_count == 3u &&
              slices[0].pid == p1 && slices[0].start_time == 2u &&
              slices[0].end_time == 4u &&
              slices[1].pid == p1 && slices[1].start_time == 4u &&
              slices[1].end_time == 5u &&
              slices[2].pid == p2 && slices[2].start_time == 10u &&
              slices[2].end_time == 12u,
          "Round Robin advances idle clock for staggered arrivals");
}

int main(void)
{
    printf("=== PROCESS MANAGER & SCHEDULER TESTS ===\n\n");

    test_day2_core_and_error_codes();
    test_burst_registration();
    test_fcfs();
    test_round_robin();

    printf("\nTests passed: %d\n", tests_passed);
    printf("Tests failed: %d\n", tests_failed);

    if (tests_failed == 0)
    {
        printf("\nAll process manager & scheduler tests passed.\n");
        return 0;
    }

    printf("\nSome process manager tests failed.\n");
    return 1;
}
