# Assignment 4.1 (Server) — Scatter-Gather IOV Reply Server (`MsgReplyv()`)

## Concept
Demonstrates receiving multi-part messages sent by an IOV client and replying using vector-based `MsgReplyv()` and `SETIOV()`. The kernel transparently lays gathered client segments into the server's receive buffer.

## Program
- **Source:** [`src/Assignment_4_1_Server.c`](src/Assignment_4_1_Server.c)
- **Companion Client:** [`../Assignment_4_1_Client`](../Assignment_4_1_Client/README.md) (`Assignment_4_1_Client`)
- **Makefile Artifact:** `Assignment_4_1_Server` (`build/x86_64-debug/Assignment_4_1_Server`)
- **Key APIs:** `name_attach()`, `MsgReceive()`, `SETIOV()`, `MsgReplyv()`
- **How it works:**
  - Registers `"iov_server"` with `name_attach(NULL, "iov_server", 0)`.
  - Receives into `msg` (`data1[50]`, `data2[50]`), prints both parts, configures `sparts[0]` via `SETIOV()`, and replies `"Hello from Server"` with `MsgReplyv(rcvid, EOK, sparts, 1)`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_4_1_Server
make all
```

### Run on QNX VMware Target
```sh
./Assignment_4_1_Server &
./Assignment_4_1_Client
```

### Expected Server Output
```text
IOV Server Started
Message Part 1: Hello
Message Part 2: QNX Client
```
