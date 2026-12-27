# Assignment 2.3 — Thread Synchronization using Mutex Lock

## Concept
Demonstrates mutual exclusion in concurrent POSIX threads using `pthread_mutex_t`. When multiple threads perform read-modify-write updates (`count++`) on a shared global variable, a mutex guarantees atomic critical-section execution and prevents race conditions.

## Program
- **Source:** [`src/Assignment_2_3.c`](src/Assignment_2_3.c)
- **Makefile Artifact:** `Assignment_2_3` (`build/x86_64-debug/Assignment_2_3`)
- **Key APIs:** `pthread_mutex_init()`, `pthread_mutex_lock()`, `pthread_mutex_unlock()`, `pthread_mutex_destroy()`, `pthread_create()`, `pthread_join()`
- **How it works:**
  - Initializes `count = 0` and `pthread_mutex_t lock`.
  - Spawns 2 threads (`t1`, `t2`), each performing `1000` increments protected by `pthread_mutex_lock(&lock)` / `pthread_mutex_unlock(&lock)`.
  - Joins both threads, prints `"Final Count = 2000"`, and destroys the mutex.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_2_3
make all
```

### Run on QNX VMware Target
```sh
./build/x86_64-debug/Assignment_2_3
```

### Expected Output
```text
Final Count = 2000
```
