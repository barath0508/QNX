# Assignment 6.2 — Interrupt Service Thread (IST) Simulation with Timer Pulses

## Concept
Demonstrates the QNX **Interrupt Service Thread (IST)** architectural pattern. In QNX, user-space driver threads avoid running heavy logic inside interrupt context; instead, an event source (here simulated via a periodic POSIX timer firing `SIGEV_PULSE`) wakes an IST blocked on `MsgReceivePulse()` to handle the event safely in thread context.

## Program
- **Source:** [`src/Assignment_6_2.c`](src/Assignment_6_2.c)
- **Makefile Artifact:** `Assignment_6_2` (`build/x86_64-debug/Assignment_6_2`)
- **Key APIs:** `ChannelCreate()`, `ConnectAttach()`, `SIGEV_PULSE_INIT()`, `timer_create()`, `timer_settime()`, `MsgReceivePulse()`
- **How it works:**
  - Creates a channel (`ChannelCreate(0)`) and side-channel self-connection (`ConnectAttach(..., _NTO_SIDE_CHANNEL, 0)`).
  - Configures a `SIGEV_PULSE` notification via `SIGEV_PULSE_INIT(&event, coid, SIGEV_PULSE_PRIO_INHERIT, PULSE_CODE, 1)`.
  - Creates and arms a 2-second periodic `CLOCK_REALTIME` timer (`timer_create()` + `timer_settime()`).
  - Loops in `MsgReceivePulse()`, simulating IST processing whenever `PULSE_CODE` arrives.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_6_2
make all
```

### Run on QNX VMware Target
```sh
./build/x86_64-debug/Assignment_6_2
```
*(Press `Ctrl+C` to stop the periodic loop.)*

### Expected Output (every 2 seconds)
```text
IST Simulation Started
Waiting for Timer Interrupt...
Interrupt Notification Received
Interrupt Handled by IST
...
```
