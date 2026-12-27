# Assignment 2.5 — Multithreaded State Machine (Mutex & Condition Variables)

## Concept
Demonstrates thread signaling and event-driven waiting without busy-polling using POSIX **condition variables (`pthread_cond_t`)** paired with a **mutex (`pthread_mutex_t`)**.

## Program
- **Source:** [`src/Assignment_2_5.c`](src/Assignment_2_5.c)
- **Makefile Artifact:** `Assignment_2_5` (`build/x86_64-debug/Assignment_2_5`)
- **Key APIs:** `pthread_cond_init()`, `pthread_cond_wait()`, `pthread_cond_signal()`, `pthread_cond_destroy()`, `pthread_mutex_*()`
- **How it works:**
  - Coordinates shared `state` (`0` = `IDLE`, `1` = `RUNNING`, `2` = `COMPLETED`).
  - `main()` prints `"State: IDLE"`, spawns worker thread `t`, sets `state = 1`, prints `"State: RUNNING"`, signals `cond`, and waits in `while (state != 2) pthread_cond_wait(&cond, &lock);`.
  - The worker waits while `state == 0`, prints `"Worker: Running"`, updates `state = 2`, and signals `cond` back to `main()`.
  - `main()` prints `"State: COMPLETED"`, joins `t`, and destroys `lock` and `cond`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_2_5
make all
```

### Run on QNX VMware Target
```sh
./build/x86_64-debug/Assignment_2_5
```

### Expected Output
```text
State: IDLE
State: RUNNING
Worker: Running
State: COMPLETED
```
