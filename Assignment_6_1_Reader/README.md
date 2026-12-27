# Assignment 6.1 (Reader) — POSIX Shared Memory Reader

## Concept
Demonstrates high-speed **POSIX Shared Memory IPC** (`shm_open()` + `mmap()`) in QNX Neutrino RTOS. Unlike message passing, shared memory maps a common physical memory object (`/dev/shmem/myshm`) into multiple process address spaces for direct zero-copy reads.

## Program
- **Source:** [`src/Assignment_6_1_Reader.c`](src/Assignment_6_1_Reader.c)
- **Companion Writer:** [`../Assignment_6_1_Writer`](../Assignment_6_1_Writer/README.md) (`Assignment_6_1_Writer`)
- **Makefile Artifact:** `Assignment_6_1_Reader` (`build/x86_64-debug/Assignment_6_1_Reader`)
- **Key APIs:** `shm_open()`, `mmap()`, `munmap()`, `close()`, `shm_unlink()`
- **How it works:**
  - Opens existing shared memory object `"/myshm"` read-only (`O_RDONLY`).
  - Maps 100 bytes with `mmap(NULL, 100, PROT_READ, MAP_SHARED, fd, 0)`.
  - Prints the string written by the writer process.
  - Unmaps memory (`munmap()`), closes `fd`, and removes the shared object via `shm_unlink("/myshm")`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_6_1_Reader
make all
```

### Run on QNX VMware Target
Run the **Writer first**, then the **Reader**:
```sh
./Assignment_6_1_Writer
./Assignment_6_1_Reader
```

### Expected Reader Output
```text
Data Read: Hello from Shared Memory
```
