# Assignment 3.2 (Server) — Synchronous Send/Receive/Reply Server

## Concept
Demonstrates a basic QNX Neutrino **synchronous IPC server** registering a named channel with `name_attach()` and responding to client messages with `MsgReceive()` and `MsgReply()`.

## Program
- **Source:** [`src/Assignment_3_2_Server.c`](src/Assignment_3_2_Server.c)
- **Companion Client:** [`../Assignment_3_2_Client`](../Assignment_3_2_Client/README.md) (`Assignment_3_2_Client`)
- **Makefile Artifact:** `Assignment_3_2_Server` (`build/x86_64-debug/Assignment_3_2_Server`)
- **Key APIs:** `name_attach()`, `MsgReceive()`, `MsgReply()`
- **How it works:**
  - Registers `"my_server1"` via `name_attach(NULL, "my_server1", 0)`.
  - Prints `"Server Started"` and blocks in `MsgReceive()`.
  - Prints `msg.message` and replies `"Hello from Server"` via `MsgReply(rcvid, EOK, reply, sizeof(reply))`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_3_2_Server
make all
```

### Run on QNX VMware Target
```sh
./Assignment_3_2_Server &
./Assignment_3_2_Client
```

### Expected Server Output
```text
Server Started
Client Message: Hello from Client
```
