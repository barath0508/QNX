# Assignment 4.2 (Server) — Multi-Code Pulse Dispatcher Server

## Concept
Demonstrates event-driven pulse dispatching in QNX Neutrino where a server decodes multiple application-defined pulse codes (`_PULSE_CODE_MINAVAIL + 1..3`) received on its channel.

## Program
- **Source:** [`src/Assignment_4_2_Server.c`](src/Assignment_4_2_Server.c)
- **Companion Client:** [`../Assignment_4_2_Client`](../Assignment_4_2_Client/README.md) (`Assignment_4_2_Client`)
- **Makefile Artifact:** `Assignment_4_2_Server` (`build/x86_64-debug/Assignment_4_2_Server`)
- **Key APIs:** `name_attach()`, `MsgReceive()`, `struct _pulse`
- **How it works:**
  - Registers `"pulse_server11"` using `name_attach()`.
  - Receives `struct _pulse` messages (`rcvid == 0`) in a loop and dispatches on `pulse.code` (`PULSE1`, `PULSE2`, `PULSE3`), printing each `pulse.value.sival_int`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_4_2_Server
make all
```

### Run on QNX VMware Target
```sh
./Assignment_4_2_Server &
./Assignment_4_2_Client
```

### Expected Server Output
```text
Pulse Server Started
Pulse 1 Received: 100
Pulse 2 Received: 200
Pulse 3 Received: 300
```
