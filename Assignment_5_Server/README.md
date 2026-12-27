# Assignment 5 (Server) — Event Notification Pulse Server

## Concept
Demonstrates a QNX **event-handler loop** using `name_attach()` and `MsgReceive()` to handle multiple distinct pulse event codes asynchronously without blocking sender processes.

## Program
- **Source:** [`src/Assignment_5_Server.c`](src/Assignment_5_Server.c)
- **Companion Client:** [`../Assignment_5_Client`](../Assignment_5_Client/README.md) (`Assignment_5_Client`)
- **Makefile Artifact:** `Assignment_5_Server` (`build/x86_64-debug/Assignment_5_Server`)
- **Key APIs:** `name_attach()`, `MsgReceive()`, `struct _pulse`
- **How it works:**
  - Attaches `"event_server"` with `name_attach()`.
  - Waits in `MsgReceive(attach->chid, &pulse, sizeof(pulse), NULL)` and switches on `pulse.code` (`EVENT1`, `EVENT2`, `EVENT3`), printing the received event payload (`pulse.value.sival_int`).

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_5_Server
make all
```

### Run on QNX VMware Target
```sh
./Assignment_5_Server &
./Assignment_5_Client
```

### Expected Server Output
```text
Event Server Started
Event 1 Received: 100
Event 2 Received: 200
Event 3 Received: 300
```
