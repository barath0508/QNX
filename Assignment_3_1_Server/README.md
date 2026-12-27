# Assignment 3.1 (Server) — QNX Native Message & Pulse Server

## Concept
Demonstrates a QNX channel server registering a local pathname (`/dev/name/local/pulse_server7`) via `name_attach()` and using a `union` receive buffer (`my_message` + `struct _pulse`) to distinguish **messages** (`rcvid > 0`) from **pulses** (`rcvid == 0`) returned by `MsgReceive()`.

## Program
- **Source:** [`src/Assignment_3_1.c`](src/Assignment_3_1.c)
- **Companion Client:** [`../Assignment_3_1_Client`](../Assignment_3_1_Client/README.md) (`Assignment_3_1_Client`)
- **Makefile Artifact:** `Assignment_3_1` (`build/x86_64-debug/Assignment_3_1`)
- **Key APIs:** `name_attach()`, `MsgReceive()`, `MsgReply()`, `name_detach()`
- **How it works:**
  - Registers service name `"pulse_server7"` via `name_attach(NULL, "pulse_server7", 0)`.
  - Loops in `MsgReceive(attach->chid, &data, sizeof(data), NULL)`:
    - When `rcvid == 0` and `data.pulse.code == _PULSE_CODE_MINAVAIL + 1`, prints the pulse integer value (`100`).
    - When `rcvid > 0`, prints the received text message and replies `"Message Received"` via `MsgReply()`.

## Build & Execution

### Build
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_3_1_Server
make all
```

### Run on QNX VMware Target
1. Start the server:
   ```sh
   ./Assignment_3_1 &
   ```
2. Run [`Assignment_3_1_Client`](../Assignment_3_1_Client/README.md):
   ```sh
   ./Assignment_3_1_Client
   ```
3. Stop the background server when done (`kill %1` or `Ctrl+C` if foregrounded).

### Expected Server Output
```text
Pulse and Message Server Started
Message Received: Hello from Client
Pulse Received: 100
```
