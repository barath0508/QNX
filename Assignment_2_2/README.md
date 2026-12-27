# Assignment 2.2 — Multi-Threaded Array Summation (`pthread_create` & `pthread_join`)

## Concept
Demonstrates POSIX multithreading (`pthread`) on QNX Neutrino RTOS by partitioning an array across two concurrent worker threads and synchronizing completion with `pthread_join()`. Unlike `fork()`, threads share the same process address space and global data (`a[10]`).

## Program
- **Source:** [`src/Assignment_2_2.c`](src/Assignment_2_2.c)
- **Makefile Artifact:** `Assignment_2_2` (`build/x86_64-debug/Assignment_2_2`)
- **Key APIs:** `pthread_create()`, `pthread_join()`
- **How it works:**
  - Defines global array `int a[10] = {1,2,3,4,5,6,7,8,9,10}`.
  - Creates 2 threads (`t[0]`, `t[1]`) passing partition index `0` or `1`.
  - Thread 1 sums `a[0..4]` (`15`) and Thread 2 sums `a[5..9]` (`40`).
  - `main()` waits for both threads via `pthread_join()` before printing `"All threads completed"`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_2_2
make all
```

### Run on QNX VMware Target
```sh
./build/x86_64-debug/Assignment_2_2
```

### Expected Output Pattern
```text
Thread 1 Sum = 15
Thread 2 Sum = 40
All threads completed
```
*(Thread 1 and Thread 2 lines may appear in either order.)*
