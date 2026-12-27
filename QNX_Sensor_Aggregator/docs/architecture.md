# System Architecture: Real-Time Sensor Data Aggregator on QNX Neutrino RTOS 8.0

## 1. Overview

The **Real-Time Sensor Data Aggregator** is a modular, multi-process, multi-threaded embedded application engineered for **QNX Neutrino RTOS 8.0 (x86_64)**. It demonstrates deterministic inter-process communication (QNX Native Message Passing with scatter-gather IOVs), parallel sensor data processing across a persistent 4-worker POSIX thread pool, mutex/condition-variable synchronization, and genuine asynchronous completion notification using QNX secure events (`MsgRegisterEvent()` / `MsgDeliverEvent()`) and pulses.

## 2. High-Level Process & Thread Topology

```text
+------------------------------------------+          QNX Native IPC           +--------------------------------------------------+
|          CLIENT PROCESS                  |       (/dev/name/local/...)       |                 SERVER PROCESS                   |
|          (sensor_client)                 |                                   |                 (sensor_server)                  |
+------------------------------------------+                                   +--------------------------------------------------+
| 1. Sensor Generator                      |                                   | 1. Main IPC Receiver Thread                      |
|    - Temp, Humidity, Gas, Pressure       |   MsgSendv() [2 IOVs >= 64 KB]    |    - name_attach(NULL, "sensor_aggregator", 0)   |
|    - >= 2048 samples (>= 65536 bytes)    | --------------------------------> |    - MsgReceivev() -> validates header & type    |
|    - Deterministic PRNG + anomaly flags  |                                   |    - MsgVerifyEvent() -> validates client handle |
|                                          |   MsgReplyv() [ACK immediately]   |    - MsgReadv() [4 slice IOVs] -> verifies CRC32 |
| 2. Notification Endpoint                 | <-------------------------------- |    - Enqueues job -> returns to MsgReceivev()    |
|    - ChannelCreate(_NTO_CHF_PRIVATE)     |                                   +------------------------+-------------------------+
|    - ConnectAttach(..., _NTO_SIDE_CHANNEL)|                                                           | (Mutex + CondVar)
|    - SIGEV_PULSE_INT_INIT                |                                                            v
|    - MsgRegisterEvent(&ev, srv_coid)     |                                   +--------------------------------------------------+
|    - TimerTimeout + MsgReceivePulse()    |   MsgDeliverEvent(rcvid, &ev)     | 2. Persistent 4-Worker Thread Pool               |
|      (waits asynchronously for pulse)    | <================================ |    - Worker 0: Slice [0 .. N/4)                  |
|                                          |   (QNX Kernel Pulse Delivery)     |    - Worker 1: Slice [N/4 .. N/2)                |
| 3. Result Retrieval & Display            |                                   |    - Worker 2: Slice [N/2 .. 3N/4)               |
|    - MsgSendv(MSG_TYPE_GET_RESULT)       | --------------------------------> |    - Worker 3: Slice [3N/4 .. N)                 |
|    - Multi-part riov[3] (Summary +       |   MsgReplyv() [3 IOVs]            |      (Avg, Min, Max, Moving Avg, Anomaly, Time)  |
|      Worker Metrics + Anomaly Records)   | <-------------------------------- +------------------------+-------------------------+
+------------------------------------------+                                                            | (done_cond)
                                                                                                        v
                                                                               +--------------------------------------------------+
                                                                               | 3. Aggregator & Event Handler Thread             |
                                                                               |    - Merges 4 worker slice results               |
                                                                               |    - Publishes summary to result store           |
                                                                               |    - Calls MsgDeliverEvent(rcvid, &notify_event) |
                                                                               +--------------------------------------------------+
```

## 3. QNX 8.0 API & Security Architecture Decisions

1. **Name Resolution (`name_attach` / `name_open`)**:
   - Server registers `"sensor_aggregator"` under `/dev/name/local/sensor_aggregator` via `name_attach(NULL, name, 0)`.
   - Client connects via `name_open(name, 0)` inside a bounded 10-second `CLOCK_MONOTONIC` retry loop (`nanosleep` backoff, no busy waiting).
   - Server properly handles system messages (`type <= _IO_MAX` -> `MsgError(rcvid, ENOSYS)`), `_PULSE_CODE_DISCONNECT` (`ConnectDetach(pulse.scoid)` plus job/result cleanup), and `_PULSE_CODE_UNBLOCK`.

2. **Two-Stage Scatter-Gather IOV Transfer (`MsgSendv` / `MsgReceivev` / `MsgReadv` / `MsgReplyv`)**:
   - Client sends a 2-part IOV (`msg_submit_req_t` header + `sensor_sample_t[]` payload >= 65,536 bytes).
   - Server calls `MsgReceivev()` to capture only the fixed header (or pulse) first, validates `magic`, `version`, `type`, `payload_bytes >= 65536`, `sample_count`, and `info.srcmsglen` **before** allocating payload memory, then uses a 4-part `MsgReadv()` to pull the 4 slice segments into the job buffer and verifies the CRC32 checksum.
   - Server immediately replies with `MSG_SUBMIT_ACK` via `MsgReplyv()` so the client unblocks and never stalls in `REPLY-blocked` state during multi-thread processing.

3. **QNX 8.0 Secure Event Notification (`MsgRegisterEvent` + `MsgDeliverEvent`)**:
   - QNX Neutrino 8.0 enforces registered secure events by default.
   - Client creates a private notification channel (`ChannelCreate(_NTO_CHF_PRIVATE)`) and self-connection (`ConnectAttach`), initializes a `SIGEV_PULSE_INT_INIT` pulse with `SIGEV_MAKE_UPDATEABLE` and `SIGEV_FLAG_CODE_UPDATEABLE`, and registers it via `MsgRegisterEvent(&ev, srv_coid)`.
   - Server validates the handle with `MsgVerifyEvent(rcvid, &req.notify_event)` on receipt.
   - Once all 4 worker threads finish and the aggregator finalizes results, the event handler delivers the completion pulse (`PULSE_CODE_JOB_COMPLETE` or `PULSE_CODE_JOB_FAILED`, carrying `request_id` in `sival_int`) via non-blocking `MsgDeliverEvent(job->rcvid, &job->notify_event)`.
   - Client receives the pulse via `MsgReceivePulse()` armed with `TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_RECEIVE, ...)`, verifies `sival_int == request_id` to prevent stale notifications, unregisters the event handle (`MsgUnregisterEvent`), and pulls the complete results with `MSG_TYPE_GET_RESULT` using a 3-part reply IOV.

4. **Thread Pool & Synchronization**:
   - Four persistent worker threads created at server startup via `pthread_create()` and joined on shutdown via `pthread_join()`.
   - Task queue protected by `pthread_mutex_t` and `pthread_cond_t` (`task_available`, `job_completed`, `worker_ready`).
   - Disjoint output slice ownership (`filtered_values[start..end)`) eliminates write-write data races; worker partial stats merge sequentially in the aggregator once all 4 workers finish.

5. **Timing & Real-Time Metrics**:
   - Total processing time and per-worker execution times are measured with `clock_gettime(CLOCK_MONOTONIC, ...)` in nanoseconds.
   - No unverified hard real-time guarantees are claimed; standard POSIX scheduling applies unless explicit priority/FIFO parameters are configured by a privileged deployment.
