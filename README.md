# QNX

QNX Neutrino RTOS C programming assignments developed in **QNX Momentics IDE (8.0.3)** and executed on a **QNX x86_64 VMware virtual machine**.

## Repository Structure

```text
.
├── Assignment_1/      # Week 1: Hello World on Momentics IDE & QNX VM
├── Assignment_2_1/    # Week 2.1: Multi-process creation using fork() and wait()
├── Assignment_2_2/    # Week 2.2: Multi-threaded array summation with POSIX threads
├── Assignment_2_3/    # Week 2.3: Thread synchronization using a mutex lock
├── Assignment_2_4/    # Week 2.4: Parallel array slice updates protected by a mutex
├── Assignment_2_5/    # Week 2.5: Multithreaded state machine with mutex & condition variable
└── Docs/              # Assignment lab record documents (Assignment_1.docx, Assignment_2.docx)
```

---

## Programs Overview

### 1. `Assignment_1` — Hello World
- **Source:** [`Assignment_1/src/Assignment_1.c`](Assignment_1/src/Assignment_1.c)
- **Objective:** Verify the QNX cross-compilation toolchain and target deployment workflow on both Momentics IDE and the VMware QNX virtual machine.
- **How it works:**
  - Prints `"Hello World!!"` to standard output using `printf()` and exits with `0`.
- **Key Concepts:** QNX Momentics C project setup, `qcc` compilation for `x86_64`, target execution.

---

### 2. `Assignment_2_1` — Multi-Process Creation (`fork()` & `wait()`)
- **Source:** [`Assignment_2_1/src/Assignment_2_1.c`](Assignment_2_1/src/Assignment_2_1.c)
- **Objective:** Create multiple child processes using `fork()`, print process IDs in parent and child processes, delay the parent for 5 seconds, and ensure clean child termination.
- **How it works:**
  - Runs a loop 3 times calling `fork()`.
  - Each child process (`pid == 0`) prints its own PID via `getpid()` and its parent's PID via `getppid()`, then immediately returns `0` so child processes do not spawn further children.
  - The parent process prints its PID, sleeps for 5 seconds (`sleep(5)`), reaps all child processes using `while (wait(NULL) > 0);`, and prints `"Parent terminated"`.
- **Key APIs:** `fork()`, `getpid()`, `getppid()`, `sleep()`, `wait()`.

---

### 3. `Assignment_2_2` — Multi-Threaded Array Summation (`pthread_create` & `pthread_join`)
- **Source:** [`Assignment_2_2/src/Assignment_2_2.c`](Assignment_2_2/src/Assignment_2_2.c)
- **Objective:** Split array processing across multiple POSIX threads and wait for all threads to finish in the main thread.
- **How it works:**
  - Defines a 10-element integer array `a[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}`.
  - Spawns 2 threads (`t[0]`, `t[1]`), passing each thread its partition index (`0` or `1`).
  - Thread 1 sums indices `0..4` (`15`), and Thread 2 sums indices `5..9` (`40`), printing each partial sum.
  - The main thread waits for both threads using `pthread_join()` before printing `"All threads completed"`.
- **Key APIs:** `pthread_create()`, `pthread_join()`.

---

### 4. `Assignment_2_3` — Thread Synchronization Using a Mutex Lock
- **Source:** [`Assignment_2_3/src/Assignment_2_3.c`](Assignment_2_3/src/Assignment_2_3.c)
- **Objective:** Prevent race conditions when multiple threads update a shared counter concurrently.
- **How it works:**
  - Initializes a shared counter `count = 0` and a mutex `pthread_mutex_t lock` via `pthread_mutex_init()`.
  - Creates 2 threads (`t1`, `t2`), each executing 1,000 iterations.
  - Inside each iteration, the thread acquires the mutex (`pthread_mutex_lock`), increments `count++`, and releases the mutex (`pthread_mutex_unlock`).
  - After `pthread_join()` completes for both threads, `main()` prints `Final Count = 2000` and destroys the mutex with `pthread_mutex_destroy()`.
- **Key APIs:** `pthread_mutex_init()`, `pthread_mutex_lock()`, `pthread_mutex_unlock()`, `pthread_mutex_destroy()`.

---

### 5. `Assignment_2_4` — Parallel Array Updates Protected by a Mutex
- **Source:** [`Assignment_2_4/src/Assignment_2_4.c`](Assignment_2_4/src/Assignment_2_4.c)
- **Objective:** Create 4 threads that each update a 250-byte partition of a 1,000-byte array while guarding updates with a mutex lock.
- **How it works:**
  - Declares a shared `char a[1000]` buffer and a `pthread_mutex_t lock`.
  - Spawns 4 threads (`t[0..3]`), passing each thread its index `n` (`0..3`).
  - Each thread acquires `lock`, fills its 250-byte slice (`a[n*250]` through `a[(n+1)*250 - 1]`) with `n + 1`, prints `"Thread <n+1> completed"`, and releases `lock`.
  - The main thread joins all 4 threads, prints `"All 4 threads completed"`, and destroys the mutex.
- **Key APIs:** `pthread_create()`, `pthread_join()`, `pthread_mutex_lock()`, `pthread_mutex_unlock()`.

---

### 6. `Assignment_2_5` — Multithreaded State Machine (Mutex & Condition Variables)
- **Source:** [`Assignment_2_5/src/Assignment_2_5.c`](Assignment_2_5/src/Assignment_2_5.c)
- **Objective:** Implement a synchronized state machine coordinated between a main thread and a worker thread using a mutex and a POSIX condition variable.
- **How it works:**
  - Tracks shared `state` across three states: `0` (`IDLE`), `1` (`RUNNING`), and `2` (`COMPLETED`), protected by `pthread_mutex_t lock` and `pthread_cond_t cond`.
  - `main()` prints `"State: IDLE"`, creates worker thread `t`, locks `lock`, sets `state = 1`, prints `"State: RUNNING"`, signals `cond` (`pthread_cond_signal`), and waits in a loop (`while (state != 2) pthread_cond_wait(&cond, &lock)`).
  - The worker waits while `state == 0` (`pthread_cond_wait`), prints `"Worker: Running"`, transitions `state = 2`, signals `cond` back to `main()`, and unlocks `lock`.
  - `main()` resumes, prints `"State: COMPLETED"`, unlocks `lock`, joins `t`, and destroys both the mutex and condition variable.
- **Key APIs:** `pthread_cond_init()`, `pthread_cond_wait()`, `pthread_cond_signal()`, `pthread_cond_destroy()`.

---

## Building & Running

Each assignment includes a QNX `Makefile` targeting `x86_64` (`qcc -Vgcc_ntox86_64`) by default (`BUILD_PROFILE ?= debug`).

### Using QNX SDP CLI (with QNX environment sourced)
```sh
cd Assignment_2_5
make all
# Binary output: build/x86_64-debug/Assignment_2_5
```

To clean build outputs:
```sh
make clean
```

### Using QNX Momentics IDE
1. Open the workspace in QNX Momentics IDE (`8.0.3`).
2. Build the desired project (`Assignment_1` or `Assignment_2_1`–`Assignment_2_5`).
3. Run or debug on your configured QNX `x86_64` VMware target.
