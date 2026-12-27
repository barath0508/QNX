# Assignment 5 (Client) — Event Notification Pulse Client

## Concept
Demonstrates generating asynchronous application events via QNX **pulses** (`MsgSendPulse()`) directed to a named event-dispatcher server (`"event_server"`).

## Program
- **Source:** [`src/Assignment_5_Client.c`](src/Assignment_5_Client.c)
- **Companion Server:** [`../Assignment_5_Server`](../Assignment_5_Server/README.md) (`Assignment_5_Server`)
- **Makefile Artifact:** `Assignment_5_Client` (`build/x86_64-debug/Assignment_5_Client`)
- **Key APIs:** `name_open()`, `MsgSendPulse()`, `name_close()`
- **How it works:**
  - Connects to `"event_server"` via `name_open()`.
  - Sends three event pulses (`EVENT1`, `EVENT2`, `EVENT3` defined as `_PULSE_CODE_MINAVAIL + 1..3`) with integer payloads `100`, `200`, and `300`.
  - Closes the connection using `name_close(coid)`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_5_Client
make all
```

### Run on QNX VMware Target
```sh
./Assignment_5_Server &
./Assignment_5_Client
```

### Expected Client Output
```text
Event 1 Sent
Event 2 Sent
Event 3 Sent
```
