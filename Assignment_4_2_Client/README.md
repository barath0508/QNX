# Assignment 4.2 (Client) — Multi-Code Pulse Sender Client

## Concept
Demonstrates **non-blocking asynchronous QNX pulses** carrying distinct event codes (`PULSE1`, `PULSE2`, `PULSE3`) and 32-bit integer values (`100`, `200`, `300`) over a named connection.

## Program
- **Source:** [`src/Assignment_4_2_Client.c`](src/Assignment_4_2_Client.c)
- **Companion Server:** [`../Assignment_4_2_Server`](../Assignment_4_2_Server/README.md) (`Assignment_4_2_Server`)
- **Makefile Artifact:** `Assignment_4_2_Client` (`build/x86_64-debug/Assignment_4_2_Client`)
- **Key APIs:** `name_open()`, `MsgSendPulse()`, `name_close()`
- **How it works:**
  - Connects to `"pulse_server11"` with `name_open()`.
  - Sends three consecutive pulses using `MsgSendPulse()`:
    - `PULSE1` (`_PULSE_CODE_MINAVAIL + 1`) with value `100`
    - `PULSE2` (`_PULSE_CODE_MINAVAIL + 2`) with value `200`
    - `PULSE3` (`_PULSE_CODE_MINAVAIL + 3`) with value `300`
  - Closes connection via `name_close(coid)`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_4_2_Client
make all
```

### Run on QNX VMware Target
```sh
./Assignment_4_2_Server &
./Assignment_4_2_Client
```

### Expected Client Output
```text
Pulse 1 Sent
Pulse 2 Sent
Pulse 3 Sent
```
