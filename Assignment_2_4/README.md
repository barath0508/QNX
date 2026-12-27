# Assignment 2.4 — Parallel Array Slice Updates Protected by Mutex

## Concept
Demonstrates partitioning a shared buffer (`char a[1000]`) across 4 POSIX worker threads while serializing access with `pthread_mutex_t`. Each thread updates its assigned 250-byte slice inside a mutex-guarded critical section.

## Program
- **Source:** [`src/Assignment_2_4.c`](src/Assignment_2_4.c)
- **Makefile Artifact:** `Assignment_2_4` (`build/x86_64-debug/Assignment_2_4`)
- **Key APIs:** `pthread_create()`, `pthread_join()`, `pthread_mutex_init()`, `pthread_mutex_lock()`, `pthread_mutex_unlock()`, `pthread_mutex_destroy()`
- **How it works:**
  - Declares shared buffer `char a[1000]` and mutex `lock`.
  - Spawns 4 threads (`t[0..3]`) with slice index `n` (`0..3`).
  - Each thread locks `lock`, fills `a[n*250 .. (n+1)*250 - 1]` with `n + 1`, prints `"Thread <n+1> completed"`, and unlocks `lock`.
  - `main()` joins all 4 threads, prints `"All 4 threads completed"`, and destroys `lock`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_2_4
make all
```

### Run on QNX VMware Target
```sh
./build/x86_64-debug/Assignment_2_4
```

### Expected Output Pattern
```text
Thread 1 completed
Thread 2 completed
Thread 3 completed
Thread 4 completed
All 4 threads completed
```
*(Worker completion lines may appear in any thread scheduling order.)*
