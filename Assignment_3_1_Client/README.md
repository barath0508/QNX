# Assignment 3.1 (Client) — QNX Native Message Passing & Pulse Client

## Concept
Demonstrates **QNX Native Inter-Process Communication (IPC)** combining **synchronous message passing (`MsgSend()`)** and **asynchronous non-blocking pulses (`MsgSendPulse()`)** to a named server (`"pulse_server7"`) discovered via `name_open()`.

## Program
- **Source:** [`src/Assignment_3_1_Client.c`](src/Assignment_3_1_Client.c)
- **Companion Server:** [`../Assignment_3_1_Server`](../Assignment_3_1_Server/README.md) (`Assignment_3_1`)
- **Makefile Artifact:** `Assignment_3_1_Client` (`build/x86_64-debug/Assignment_3_1_Client`)
- **Key APIs:** `name_open()`, `MsgSend()`, `MsgSendPulse()`, `name_close()`
- **How it works:**
  - Connects to `"pulse_server7"` with `name_open("pulse_server7", 0)`.
  - Sends `"Hello from Client"` synchronously via `MsgSend()` and prints the server reply.
  - Sends a non-blocking pulse with code `_PULSE_CODE_MINAVAIL + 1` and integer payload `100` via `MsgSendPulse()`.
  - Closes the connection via `name_close(coid)`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_3_1_Client
make all
```

### Run on QNX VMware Target
1. Start the server first (background `&` in single terminal, or Terminal 1):
   ```sh
   ./Assignment_3_1 &
   ```
2. Run this client:
   ```sh
   ./Assignment_3_1_Client
   ```

### Expected Client Output
```text
Server Reply: Message Received
Pulse Sent: 100
```
