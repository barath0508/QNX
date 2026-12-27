# Assignment 7.1 — Periodic POSIX Timer Using QNX Pulse Notifications

## Concept
Demonstrates high-precision periodic **QNX Pulse-based Timers**. Configuring `timer_create()` with `SIGEV_PULSE_INIT()` decouples timer expiration from POSIX signal handlers, delivering deterministic queued pulses directly to `MsgReceivePulse()`.

## Program
- **Source:** [`src/Assignment_7_1.c`](src/Assignment_7_1.c)
- **Makefile Artifact:** `Assignment_7_1` (`build/x86_64-debug/Assignment_7_1`)
- **Key APIs:** `ChannelCreate()`, `ConnectAttach()`, `SIGEV_PULSE_INIT()`, `timer_create()`, `timer_settime()`, `MsgReceivePulse()`
- **How it works:**
  - Creates channel `chid` and side-channel connection `coid`.
  - Initializes a pulse event carrying code `_PULSE_CODE_MINAVAIL + 1` and value `100`.
  - Arms a `CLOCK_REALTIME` timer with initial delay `2s` and repeat interval `2s`.
  - Prints `"Timer Event Received: 100"` on every 2-second tick.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_7_1
make all
```

### Run on QNX VMware Target
```sh
./build/x86_64-debug/Assignment_7_1
```
*(Press `Ctrl+C` to exit.)*

### Expected Output (every 2 seconds)
```text
Periodic Timer Started
Timer Event Received: 100
Timer Event Received: 100
...
```
