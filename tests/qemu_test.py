#!/usr/bin/env python3
"""Automated end-to-end QEMU smoke & functional test suite for miniOS."""

import subprocess
import sys
import time


PROMPT = b"miniOS> "


def read_until_prompt(proc, timeout=6.0):
    buf = bytearray()
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        ch = proc.stdout.read(1)
        if not ch:
            break
        buf.extend(ch)
        if buf.endswith(PROMPT):
            return buf.decode("latin1", errors="replace")
    raise RuntimeError(
        "Timeout waiting for miniOS prompt. Captured so far:\n"
        + buf.decode("latin1", errors="replace")
    )


def run_command(proc, cmd, expected_substrings):
    proc.stdin.write((cmd + "\n").encode("ascii"))
    proc.stdin.flush()
    out = read_until_prompt(proc)
    for substr in expected_substrings:
        if substr not in out:
            raise AssertionError(
                f"Command '{cmd}' missing '{substr}'. Output:\n{out}"
            )
    return out


def main():
    iso_path = sys.argv[1] if len(sys.argv) > 1 else "build/minios.iso"
    proc = subprocess.Popen(
        [
            "qemu-system-i386",
            "-cdrom",
            iso_path,
            "-m",
            "128M",
            "-no-reboot",
            "-no-shutdown",
            "-display",
            "none",
            "-serial",
            "stdio",
        ],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )

    try:
        boot_out = read_until_prompt(proc, timeout=8.0)
        for marker in [
            "[OK] Kernel initialized.",
            "[OK] VGA terminal initialized.",
            "[OK] Process manager initialized.",
            "[OK] Threads manager initialized.",
            "[OK] Memory, IO & Filesystem initialized.",
            "[OK] Keyboard driver initialized.",
            "[OK] Shell initialized.",
        ]:
            assert marker in boot_out, f"Missing boot marker: {marker}"
        print("[PASS] 1. Boot & Kernel initialization")

        run_command(proc, "help", ["[Base]", "[Process]", "[Sync]", "[Memory]", "access <p>"])
        run_command(proc, "about", ["x86 32-bit (GRUB Multiboot 1)", "C GNU99 freestanding"])
        print("[PASS] 2. Shell base commands (help, about)")

        run_command(proc, "run P1 0 5", ["Process created: PID=1 arrival=0 burst=5"])
        run_command(proc, "run P2 1 3", ["Process created: PID=2 arrival=1 burst=3"])
        run_command(proc, "run P3 2 2", ["Process created: PID=3 arrival=2 burst=2"])
        run_command(
            proc,
            "sched fcfs",
            [
                "Execution slices: P1:0-5, P2:5-8, P3:8-10",
                "Averages (FCFS): processes=3 avg_wait=3.33 avg_tat=6.67",
            ],
        )
        run_command(
            proc,
            "sched rr 2",
            [
                "Execution slices: P1:0-2, P2:2-4, P3:4-6, P1:6-8, P2:8-9, P1:9-10",
                "Averages (RR q=2): processes=3 avg_wait=4.00 avg_tat=7.33",
            ],
        )
        run_command(proc, "kill 2", ["Terminated PID 2"])
        ps_out = run_command(proc, "ps", ["P1", "P3"])
        assert "P2" not in ps_out, "Terminated P2 still visible in ps"
        print("[PASS] 3-4. Process PCB, FCFS, Round Robin & kill")

        run_command(
            proc,
            "threads",
            [
                "[Unprotected] actual=5 lost=5",
                "[KernelMutex] actual=10 lost=0",
                "[OK] Threads demo passed",
            ],
        )
        run_command(
            proc,
            "sync",
            [
                "Mutex: T1 lock=OK(owner=1) T2 lock=BUSY(1)",
                "Binary semaphore counter: expected=10 actual=10",
                "[OK] Synchronization demo passed.",
            ],
        )
        print("[PASS] 5. Cooperative threads & synchronization")

        run_command(
            proc,
            "mem",
            ["allocated=0/16 resident=0 free_frames=4 faults=0 replacements=0"],
        )
        run_command(
            proc,
            "alloc 5",
            [
                "access page 4 -> frame 0 [FAULT, FIFO evict page 0]",
                "allocated=5/16 resident=4 free_frames=0 faults=5 replacements=1",
            ],
        )
        run_command(
            proc,
            "access 0",
            [
                "access page 0 -> frame 1 [FAULT, FIFO evict page 1]",
                "faults=6 replacements=2",
            ],
        )
        run_command(proc, "access 2", ["access page 2 -> frame 2 [HIT]", "faults=6"])
        run_command(proc, "paging", ["Page 0: present=1 frame=1", "Page 1: present=0 frame=-1"])
        run_command(proc, "free 0 5", ["Freed 5 page(s) starting at 0"])
        run_command(proc, "mem", ["allocated=0/16 resident=0 free_frames=4"])
        print("[PASS] 6. Virtual memory, frame table & FIFO replacement")

        run_command(proc, "io hola miniOS", ["IO output (11 bytes): hola miniOS", "total_in=11 total_out=11"])
        run_command(proc, "io segunda prueba", ["IO output (14 bytes): segunda prueba", "total_in=25 total_out=25"])
        print("[PASS] 7. Circular I/O buffers")

        run_command(proc, "touch notas.txt", ["Created file 'notas.txt'."])
        run_command(proc, "write notas.txt prueba integral", ["Updated file 'notas.txt'."])
        run_command(proc, "ls", ["notas.txt (15 bytes)"])
        run_command(proc, "cat notas.txt", ["prueba integral"])
        run_command(proc, "cat missing.txt", ["Error: file not found."])
        run_command(proc, "rm notas.txt", ["Deleted file 'notas.txt'."])
        run_command(proc, "ls", ["Filesystem is empty."])
        print("[PASS] 8. Virtual RAM filesystem CRUD & error handling")

        run_command(
            proc,
            "deadlock",
            [
                "[1] Safe (2P, 1R): deadlocked=0 -> SAFE",
                "Detected (2): P0 P1 (P0->R1->P1->R0->P0)",
                "[3] Recovery (preempt P0): Avail=[1 0] deadlocked=0 -> SAFE",
                "[OK] Deadlock detection demo passed",
            ],
        )
        print("[PASS] 9. Deadlock detection & recovery")
        print("\nALL QEMU INTEGRATION TESTS PASSED (9/9 REQUIREMENTS).")
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=3)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()


if __name__ == "__main__":
    main()
