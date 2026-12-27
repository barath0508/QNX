# Assignment 7.2 — POSIX Timer Using `SIGALRM` Signal Notification

## Concept
Demonstrates **signal-driven POSIX timers** (`SIGEV_SIGNAL`) on QNX Neutrino RTOS. Unlike pulse timers (`Assignment_7_1`), `SIGEV_SIGNAL` asynchronously interrupts the process with `SIGALRM` to run a registered signal handler (`timer_handler`).

## Program
- **Source:** [`src/Assignment_7_2.c`](src/Assignment_7_2.c)
- **Makefile Artifact:** `Assignment_7_2` (`build/x86_64-debug/Assignment_7_2`)
- **Key APIs:** `signal()`, `SIGEV_SIGNAL`, `timer_create()`, `timer_settime()`, `pause()`
- **How it works:**
  - Registers `timer_handler` for `SIGALRM` via `signal()`.
  - Configures `struct sigevent` with `sigev_notify = SIGEV_SIGNAL` and `sigev_signo = SIGALRM`.
  - Starts a 1-second periodic `CLOCK_REALTIME` timer (`it_value = 1s`, `it_interval = 1s`) while `main()` sleeps in `pause()`.
  - Each second, `timer_handler()` increments `count` (`volatile sig_atomic_t`) and exits automatically after 10 seconds.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_7_2
make all
```

### Run on QNX VMware Target
```sh
./build/x86_64-debug/Assignment_7_2
```

### Expected Output
```text
Process Started
Timer: 1 seconds
Timer: 2 seconds
...
Timer: 10 seconds
10 seconds completed. Process terminated.
```
