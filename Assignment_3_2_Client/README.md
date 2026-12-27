# Assignment 3.2 (Client) — Synchronous Send/Receive/Reply Client

## Concept
Demonstrates QNX **Synchronous Message Passing** (`MsgSend()` → `MsgReceive()` → `MsgReply()`). The client blocks in `SEND`/`REPLY` states until the server receives the request and replies, providing automatic synchronization and data transfer.

## Program
- **Source:** [`src/Assignment_3_2_Client.c`](src/Assignment_3_2_Client.c)
- **Companion Server:** [`../Assignment_3_2_Server`](../Assignment_3_2_Server/README.md) (`Assignment_3_2_Server`)
- **Makefile Artifact:** `Assignment_3_2_Client` (`build/x86_64-debug/Assignment_3_2_Client`)
- **Key APIs:** `name_open()`, `MsgSend()`, `name_close()`
- **How it works:**
  - Opens connection to `"my_server1"` via `name_open("my_server1", 0)`.
  - Sends `"Hello from Client"` in a `request` struct via `MsgSend()`.
  - Prints the server's reply and closes the connection with `name_close(coid)`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_3_2_Client
make all
```

### Run on QNX VMware Target
```sh
./Assignment_3_2_Server &
./Assignment_3_2_Client
```

### Expected Client Output
```text
Server Reply: Hello from Server
```
