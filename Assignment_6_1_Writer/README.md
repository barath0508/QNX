# Assignment 6.1 (Writer) — POSIX Shared Memory Writer

## Concept
Demonstrates creating and populating a named **POSIX Shared Memory object** (`shm_open()`, `ftruncate()`, `mmap()`) so another independent process can map and read the same memory segment on QNX Neutrino RTOS.

## Program
- **Source:** [`src/Assignment_6_1_Writer.c`](src/Assignment_6_1_Writer.c)
- **Companion Reader:** [`../Assignment_6_1_Reader`](../Assignment_6_1_Reader/README.md) (`Assignment_6_1_Reader`)
- **Makefile Artifact:** `Assignment_6_1_Writer` (`build/x86_64-debug/Assignment_6_1_Writer`)
- **Key APIs:** `shm_open()`, `ftruncate()`, `mmap()`, `munmap()`, `close()`
- **How it works:**
  - Creates `"/myshm"` via `shm_open("/myshm", O_CREAT | O_RDWR, 0666)`.
  - Sizes the segment to 100 bytes with `ftruncate(fd, 100)`.
  - Maps with `PROT_READ | PROT_WRITE` and `MAP_SHARED`, copies `"Hello from Shared Memory"` into the region, prints confirmation, and unmaps/closes `fd` (leaving `"/myshm"` available for the reader).

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_6_1_Writer
make all
```

### Run on QNX VMware Target
```sh
./Assignment_6_1_Writer
./Assignment_6_1_Reader
```

### Expected Writer Output
```text
Data Written: Hello from Shared Memory
```
