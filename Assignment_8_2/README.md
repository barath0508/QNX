# Assignment 8.2 — Character Device Resource Manager with Custom `io_read()` (`/dev/myread`)

## Concept
Extends the QNX Resource Manager pattern (`Assignment_8_1`) by overriding the default `read()` I/O handler (`io_func.read = io_read`). Standard POSIX utilities (`cat`, `read()`, `open()`) reading `/dev/myread` transparently receive data streamed directly from the user-space resource manager via QNX IOVs.

## Program
- **Source:** [`src/Assignment_8_2.c`](src/Assignment_8_2.c)
- **Makefile Artifact:** `Assignment_8_2` (`build/x86_64-debug/Assignment_8_2`)
- **Key APIs:** `dispatch_create()`, `iofunc_func_init()`, `iofunc_read_verify()`, `iofunc_attr_init()`, `resmgr_attach()`, `SETIOV()`, `_IO_READ_GET_NBYTES()`, `_IO_SET_READ_NBYTES()`, `_RESMGR_NPARTS()`, `dispatch_block()`, `dispatch_handler()`
- **How it works:**
  - Registers `"/dev/myread"` (`S_IFCHR | 0666`) with `ioattr.nbytes = strlen(device_data)` and overrides `io_func.read = io_read`.
  - When a client reads `/dev/myread`, `io_read()`:
    1. Verifies read permissions via `iofunc_read_verify()` and checks `_IO_XTYPE_NONE`.
    2. Returns `0` bytes (EOF) once `ocb->offset >= strlen(device_data)`.
    3. Slices remaining bytes up to `_IO_READ_GET_NBYTES(msg)`, binds `ctp->iov` using `SETIOV()`, advances `ocb->offset`, marks `IOFUNC_ATTR_ATIME`, sets `_IO_SET_READ_NBYTES(ctp, nbytes)`, and returns `_RESMGR_NPARTS(1)`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_8_2
make all
```

### Run on QNX VMware Target
Run as `root` (needed to attach `/dev/myread`), then read the device with `cat`:
```sh
./build/x86_64-debug/Assignment_8_2 &
cat /dev/myread
```
*(Stop the background resource manager with `kill %1` when done.)*

### Expected Output
```text
Character Device Resource Manager Started
Device: /dev/myread
Hello from QNX Character Device
```
