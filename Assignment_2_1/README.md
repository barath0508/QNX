# Assignment 2.1 — Multi-Process Creation (`fork()` and `wait()`)

## Concept
Demonstrates POSIX multi-process creation and parent-child synchronization on QNX Neutrino RTOS. Calling `fork()` duplicates the calling process; each child receives its own address space and Process ID (`PID`), while `wait()` lets the parent reap terminated child processes and prevent zombie processes.

## Program
- **Source:** [`src/Assignment_2_1.c`](src/Assignment_2_1.c)
- **Makefile Artifact:** `Assignment_2_1` (`build/x86_64-debug/Assignment_2_1`)
- **Key APIs:** `fork()`, `getpid()`, `getppid()`, `sleep()`, `wait()`
- **How it works:**
  - Loops 3 times calling `fork()`.
  - Each child (`pid == 0`) prints its own `getpid()` and parent `getppid()`, then immediately returns `0` so children do not fork recursively.
  - The parent prints its `PID`, sleeps for 5 seconds (`sleep(5)`), waits until all children finish via `while (wait(NULL) > 0);`, and prints `"Parent terminated"`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_2_1
make all
```

### Run on QNX VMware Target
```sh
./build/x86_64-debug/Assignment_2_1
```

### Expected Output Pattern
```text
Parent PID: <parent_pid>
Child PID: <child1_pid>
Parent PID: <parent_pid>
Child PID: <child2_pid>
Parent PID: <parent_pid>
Child PID: <child3_pid>
Parent PID: <parent_pid>
Parent terminated
```
*(Child output ordering may interleave depending on kernel scheduling.)*
