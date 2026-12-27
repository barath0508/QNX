# Assignment 7.3 — Reading and Updating System Clock (`clock_gettime` & `clock_settime`)

## Concept
Demonstrates querying and setting the POSIX wall-clock (`CLOCK_REALTIME`) on QNX Neutrino RTOS using `clock_gettime()`, `clock_settime()`, `localtime()`, and `asctime()`.

## Program
- **Source:** [`src/Assignment_7_3.c`](src/Assignment_7_3.c)
- **Makefile Artifact:** `Assignment_7_3` (`build/x86_64-debug/Assignment_7_3`)
- **Key APIs:** `clock_gettime()`, `clock_settime()`, `localtime()`, `asctime()`
- **How it works:**
  - If invoked with `set <unix_epoch_seconds>`, constructs a `struct timespec` and calls `clock_settime(CLOCK_REALTIME, &ts)` (requires `root` privileges on QNX).
  - Always reads current time via `clock_gettime(CLOCK_REALTIME, &ts)` and prints formatted human-readable local time via `asctime(localtime(&t))`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_7_3
make all
```

### Run on QNX VMware Target
- **Read current system time:**
  ```sh
  ./build/x86_64-debug/Assignment_7_3
  ```
- **Set system time (run as `root` with Unix epoch timestamp):**
  ```sh
  ./build/x86_64-debug/Assignment_7_3 set 1766841600
  ```

### Expected Output
```text
System Time Updated Successfully
Current System Time: <Day Mon DD HH:MM:SS YYYY>
```
