# Assignment 3.3 (Server) — Named Channel Message & Pulse Server

## Concept
Demonstrates a QNX named channel server (`"named_server"`) receiving both synchronous client messages and asynchronous pulses through one unified `MsgReceive()` loop.

## Program
- **Source:** [`src/Assignment_3_3.c`](src/Assignment_3_3.c)
- **Companion Client:** [`../Assignment_3_3_Client`](../Assignment_3_3_Client/README.md) (`Assignment_3_3_Client`)
- **Makefile Artifact:** `Assignment_3_3` (`build/x86_64-debug/Assignment_3_3`)
- **Key APIs:** `name_attach()`, `MsgReceive()`, `MsgReply()`, `name_detach()`
- **How it works:**
  - Calls `name_attach(NULL, "named_server", 0)` and prints `"Named Channel Server Started"`.
  - Handles pulses (`rcvid == 0`, code `MY_PULSE = _PULSE_CODE_MINAVAIL + 2`) and client messages (`rcvid > 0`, replying `"Server Reply"`).

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_3_3_Server
make all
```

### Run on QNX VMware Target
```sh
./Assignment_3_3 &
./Assignment_3_3_Client
```

### Expected Server Output
```text
Named Channel Server Started
Message Received: Hello from Client
Pulse Received: 50
```
