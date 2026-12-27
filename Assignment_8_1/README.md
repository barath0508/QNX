# Assignment 8.1 — Basic Character Device Resource Manager (`/dev/mydevice`)

## Concept
Introduces **QNX Resource Managers**, the microkernel mechanism that implements device drivers (`/dev/*`) and filesystems in user space. Using the QNX dispatch framework (`dispatch_*` and `iofunc_*`), a user-space process registers a pathname device node and handles POSIX I/O messages via default POSIX-compliant handlers.

## Program
- **Source:** [`src/Assignment_8_1.c`](src/Assignment_8_1.c)
- **Makefile Artifact:** `Assignment_8_1` (`build/x86_64-debug/Assignment_8_1`)
- **Key APIs:** `dispatch_create()`, `iofunc_func_init()`, `iofunc_attr_init()`, `resmgr_attach()`, `dispatch_context_alloc()`, `dispatch_block()`, `dispatch_handler()`, `dispatch_destroy()`
- **How it works:**
  - Creates a dispatch handle with `dispatch_create()`.
  - Initializes default POSIX connect and I/O tables (`iofunc_func_init()`) and character-device attributes (`S_IFCHR | 0666`).
  - Registers `"/dev/mydevice"` in QNX pathname space via `resmgr_attach()`.
  - Allocates a dispatch context (`dispatch_context_alloc()`) and runs the event loop (`dispatch_block()` → `dispatch_handler()`).

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_8_1
make all
```

### Run on QNX VMware Target
Run as `root` (registering under `/dev/` requires pathspace permissions):
```sh
./build/x86_64-debug/Assignment_8_1 &
ls -l /dev/mydevice
```
*(Stop the background resource manager with `kill %1` when done.)*

### Expected Output
```text
Character Device Started
Device: /dev/mydevice
```
