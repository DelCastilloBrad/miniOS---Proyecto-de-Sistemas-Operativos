
# Deadlock Detection — Design

## 1. Objective

Represent resource allocation and requests and detect
processes involved in deadlocks.

## 2. Data Structures

DeadlockSystem contains:

- process_count
- resource_count
- allocation matrix
- request matrix
- available vector

The initial implementation supports up to four processes
and four resource types.

## 3. Detection Algorithm

The algorithm uses:

- Work: temporary copy of available resources.
- Finish: indicates whether a process can finish.

It repeatedly searches for processes whose resource
requests can be satisfied.

When a process can finish, its allocated resources are
returned to Work.

Processes that remain unfinished are reported as
deadlocked.

## 4. Demonstration Scenarios

### Safe scenario

A process finishes and releases its resources.
Another process can then obtain the resources it needs.

Expected result: no deadlocked processes.

### Deadlock scenario

- P0 owns R0 and requests R1.
- P1 owns R1 and requests R0.

Neither process can continue.

Expected result: P0 and P1 are detected.

## 5. Limitations

- Static maximum of four processes and four resource types.
- Resource quantities are represented as unsigned integers.
- Detection is performed on a supplied resource snapshot.
- In `threads/demo.c` (`deadlock_demo_run`), the Shell `deadlock` command displays the matrices (`Avail`, `Alloc`, `Req`), the circular wait (`P0`, `P1`), and a bounded recovery step preempting `P0` to restore a safe state.
