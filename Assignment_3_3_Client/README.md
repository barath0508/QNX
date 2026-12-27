# Assignment 3.3 (Client) — Named Channel Message & Pulse Client

## Concept
Demonstrates client-side communication over a **QNX named channel** (`"named_server"`), sending both a blocking request (`MsgSend()`) and a non-blocking pulse (`MsgSendPulse()`) with pulse code `MY_PULSE` (`_PULSE_CODE_MINAVAIL + 2`).

## Program
- **Source:** [`src/Assignment_3_3_Client.c`](src/Assignment_3_3_Client.c)
- **Companion Server:** [`../Assignment_3_3_Server`](../Assignment_3_3_Server/README.md) (`Assignment_3_3`)
- **Makefile Artifact:** `Assignment_3_3_Client` (`build/x86_64-debug/Assignment_3_3_Client`)
- **Key APIs:** `name_open()`, `MsgSend()`, `MsgSendPulse()`, `name_close()`
- **How it works:**
  - Connects to `"named_server"` via `name_open()`.
  - Sends `"Hello from Client"` via `MsgSend()` and prints the reply.
  - Sends pulse `MY_PULSE` with value `50` via `MsgSendPulse(coid, -1, MY_PULSE, 50)`.
  - Detaches using `name_close(coid)`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_3_3_Client
make all
```

### Run on QNX VMware Target
```sh
./Assignment_3_3 &
./Assignment_3_3_Client
```

### Expected Client Output
```text
Server Reply: Server Reply
Pulse Sent: 50
```
