# Assignment 4.1 (Client) — Scatter-Gather IOV Message Client (`MsgSendv()`)

## Concept
Demonstrates **Input/Output Vector (IOV)** scatter-gather message passing in QNX Neutrino using `SETIOV()` and `MsgSendv()`. Multiple non-contiguous or separate memory buffers are gathered by the kernel into a single logical IPC message without extra `memcpy()` staging.

## Program
- **Source:** [`src/Assignment_4_1_Client.c`](src/Assignment_4_1_Client.c)
- **Companion Server:** [`../Assignment_4_1_Server`](../Assignment_4_1_Server/README.md) (`Assignment_4_1_Server`)
- **Makefile Artifact:** `Assignment_4_1_Client` (`build/x86_64-debug/Assignment_4_1_Client`)
- **Key APIs:** `name_open()`, `SETIOV()`, `MsgSendv()`, `name_close()`
- **How it works:**
  - Connects to `"iov_server"` using `name_open("iov_server", 0)`.
  - Populates two buffers (`msg.data1 = "Hello"`, `msg.data2 = "QNX Client"`).
  - Builds a 2-part send vector (`send_parts[0]`, `send_parts[1]`) and 1-part reply vector (`receive_parts[0]`) via `SETIOV()`.
  - Sends both parts atomically with `MsgSendv(coid, send_parts, 2, receive_parts, 1)` and prints the reply.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_4_1_Client
make all
```

### Run on QNX VMware Target
```sh
./Assignment_4_1_Server &
./Assignment_4_1_Client
```

### Expected Client Output
```text
Server Reply: Hello from Server
```
