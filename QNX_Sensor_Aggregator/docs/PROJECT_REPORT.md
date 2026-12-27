# Real-Time Sensor Data Aggregator with Threaded Processing using QNX RTOS

---

## 1. Title Page

- **Project Title:** Real-Time Sensor Data Aggregator with Threaded Processing using QNX Neutrino RTOS
- **Academic Level:** Third-Year B.E. / B.Tech — Electronics and Communication Engineering (ECE)
- **Target Operating System:** QNX Neutrino RTOS 8.0 (QNX Software Development Platform 8.0)
- **Target Architecture:** x86_64 (QNX 8.0 VMware Virtual Machine)
- **Programming Language:** C (`gnu11`)
- **Compiler & IDE:** QNX GCC 12.2 (`qcc -Vgcc_ntox86_64`), QNX Momentics IDE 8.0.3 / Google Antigravity
- **Project Directory:** `QNX_Sensor_Aggregator/`

---

## 2. Abstract

Industrial telemetry and embedded monitoring systems must acquire high-volume multi-sensor data streams, transfer large payloads reliably across isolated address spaces, process readings concurrently across processor cores, and notify producer processes asynchronously without blocking or risking priority inversion. This project implements a **Real-Time Sensor Data Aggregator** on **QNX Neutrino RTOS 8.0 (x86_64)** using separate client (`sensor_client`) and server (`sensor_server`) processes. The client simulates four industrial sensor channels—Temperature (°C), Humidity (%), Gas (ppm), and Pressure (hPa)—generating payloads of at least 64 KB (`65,536` bytes, `2,048` samples of 32 bytes each) with deterministic PRNG seeding and optional anomaly injection. Data transfer uses QNX Native Message Passing with scatter-gather I/O vectors (`MsgSendv()`, `MsgReceivev()`, `MsgReadv()`, and `MsgReplyv()`), path-space service discovery (`name_attach()` and `name_open()`), and a bounded 10-second connection timeout. On receipt, the server validates protocol headers, payload bounds, CRC-32 checksums, and secure event handles (`MsgVerifyEvent()`), replies immediately with an acknowledgment, and dispatches four disjoint slices to a persistent 4-worker POSIX thread pool (`pthread_create()`, `pthread_mutex_t`, `pthread_cond_t`). Each worker computes statistical aggregates, boundary-exact moving average filtering, threshold-based anomaly detection, and monotonic execution times (`clock_gettime(CLOCK_MONOTONIC)`). An aggregator thread merges all worker outputs and triggers genuine asynchronous completion delivery using QNX secure events (`MsgRegisterEvent()` and `MsgDeliverEvent()`) via `SIGEV_PULSE_INT_INIT` pulses. The client retrieves the final summary and telemetry cleanly and releases all kernel and heap resources.

---

## 3. Introduction

Real-Time Operating Systems (RTOS) differ from general-purpose operating systems through deterministic microkernel scheduling, strict memory isolation between system services, and predictable inter-process communication (IPC). QNX Neutrino RTOS 8.0 adopts a true microkernel architecture where message passing serves as the fundamental synchronization and data-transfer primitive across processes.

In modern industrial automation, smart environmental sensing, and automotive telemetry nodes, multiple heterogeneous sensors continuously produce readings that must be validated, filtered for noise, analyzed for safety threshold violations, and aggregated into periodic health summaries. Performing these tasks sequentially in a single process limits CPU utilization and couples sensor acquisition tightly to heavy analytical workloads. Separating acquisition (`sensor_client`) from parallel analytics (`sensor_server`) via QNX Native IPC provides fault isolation, multi-core concurrency via POSIX threads, and deadlock-free asynchronous event notification via QNX pulses.

---

## 4. Problem Statement

Conventional single-process or naive synchronous client-server designs suffer from three key limitations in embedded telemetry:
1. **Blocking Stalls:** If a client sends large sensor batches (`>= 64 KB`) synchronously and remains `REPLY-blocked` throughout server-side computation, the client cannot perform concurrent acquisition or maintain responsive timing loops.
2. **Sequential Bottlenecks:** Processing thousands of multi-sensor readings on a single thread leaves multi-core processors underutilized and delays anomaly detection.
3. **Unprotected Shared State and Unsafe IPC:** Without message boundary checks, checksum validation, mutex/condition-variable synchronization, and QNX 8.0 secure event registration (`MsgRegisterEvent()`), servers risk buffer overflows, race conditions, leaked client connections, or stale/unauthorized pulse events.

This project solves these problems by designing and building a modular, validated, multi-threaded QNX 8.0 client-server sensor aggregation architecture.

---

## 5. Objectives

1. Establish separate `sensor_client` and `sensor_server` processes communicating over QNX Native IPC using `name_attach()` and `name_open()`.
2. Enforce a bounded 10-second client connection timeout when the server is unavailable.
3. Transfer bulk payloads of at least 64 KB (`65,536` bytes) using scatter-gather I/O vectors (`MsgSendv()`, `MsgReceivev()`, `MsgReadv()`, `MsgReplyv()`).
4. Implement a persistent thread pool with four worker threads synchronized via `pthread_mutex_t` and `pthread_cond_t` (zero busy-waiting).
5. Compute per-sensor average, minimum, maximum, moving average filtering, configurable anomaly detection, and monotonic execution times.
6. Implement genuine QNX asynchronous completion notification using `ChannelCreate()`, `ConnectAttach()`, `SIGEV_PULSE_INT_INIT`, `MsgRegisterEvent()`, `MsgVerifyEvent()`, `MsgDeliverEvent()`, and `MsgReceivePulse()`.
7. Ensure rigorous error checking, input/payload validation, client-disconnect cleanup, and zero resource leaks.

---

## 6. Existing System

In basic academic or legacy IPC examples:
- Communication is limited to small fixed buffers (`50`–`100` bytes) transferred via `MsgSend()` / `MsgReply()`.
- Servers either compute synchronously before calling `MsgReply()` (leaving clients blocked for the entire processing duration) or spawn new threads per request (incurring thread creation overhead).
- Older QNX codebases passed unregistered `struct sigevent` structures to `MsgDeliverEvent()`, which QNX SDP 8.0 rejects with `EACCES` under default secure-event enforcement.
- Many examples omit payload size checks, CRC integrity verification, connection timeouts, and `_PULSE_CODE_DISCONNECT` cleanup.

---

## 7. Proposed System

The proposed system modernizes the architecture specifically for **QNX SDP 8.0**:
- **Common Protocol Contract (`include/protocol.h`):** Defines fixed-size, naturally aligned 32-byte `sensor_sample_t` records, protocol headers (`magic`, `version`, `type > _IO_MAX`, `request_id`), and scatter-gather request/reply structures.
- **Bounded Connection & IPC Timeouts:** Client polls `name_open()` with `CLOCK_MONOTONIC` backoff up to `10` seconds and arms `TimerTimeout()` before blocking IPC calls.
- **Two-Stage Scatter-Gather IOV Flow:** Client sends header + `>= 64 KB` payload in a 2-part `MsgSendv()`. Server reads and validates the header via `MsgReceivev()`, reads the bulk payload directly into 4 worker-aligned IOV slices via `MsgReadv()`, verifies CRC-32 and `MsgVerifyEvent()`, and immediately sends an acknowledgment via `MsgReplyv()`.
- **Persistent 4-Worker Thread Pool + Aggregator:** Four worker threads process disjoint sample partitions concurrently, while a dedicated aggregator merges results and notifies the client asynchronously via `MsgDeliverEvent()`.
- **Multi-Part Result Pull:** Upon receiving the matching completion pulse (`pulse.value.sival_int == request_id`), the client unregisters its event handle and fetches the summary, 4 worker telemetry records, and anomaly records via a 3-part reply IOV.

---

## 8. System Architecture

```text
  sensor_client Process                                  sensor_server Process
 +--------------------------+                           +--------------------------------+
 | Sensor Batch Generator   |                           | Main Thread (MsgReceivev Loop) |
 | (Temp, Hum, Gas, Press)  |   MsgSendv [hdr + >=64KB] |  - name_attach()               |
 | >= 2048 samples (64 KB+) | ------------------------> |  - Header/size/CRC validation  |
 +--------------------------+                           |  - MsgVerifyEvent()            |
 | Notification Channel     |   MsgReplyv [SUBMIT_ACK]  |  - MsgReadv [4 slice IOVs]     |
 | - ChannelCreate(PRIVATE) | <------------------------ +---------------+----------------+
 | - ConnectAttach()        |                                           | Mutex + CondVar
 | - MsgRegisterEvent()     |                                           v
 | - TimerTimeout() +       |                           +--------------------------------+
 |   MsgReceivePulse()      |  MsgDeliverEvent(Pulse)   | Persistent 4-Worker Pool       |
 |   (blocks asynchronously)| <======================== | Worker 0..3 (Avg, Min, Max,    |
 +--------------------------+                           | Moving Avg, Anomaly, Timing)   |
 | Result Consumer          |   MsgSendv [GET_RESULT]   +---------------+----------------+
 | - 3-part riov display    | ------------------------>                 | done_cond
 | - MsgUnregisterEvent()   |   MsgReplyv [3-part IOV]                  v
 | - Free buffers/handles   | <------------------------ | Aggregator & Event Handler     |
 +--------------------------+                           +--------------------------------+
```

---

## 9. Hardware Requirements

- **Development Host:** x86_64 PC running Windows 11 (8+ GB RAM, multi-core CPU recommended for VMware).
- **Target Execution Platform:** VMware Workstation running QNX 8.0 x86_64 virtual machine (`vm1` / `vm2`, 1 GB RAM, 2 virtual CPUs, virtual NIC bridged/NAT on host-VM subnet).

---

## 10. Software Requirements

- **Host OS:** Windows 11
- **Target OS:** QNX Neutrino RTOS 8.0 (`x86_64`)
- **SDK:** QNX Software Development Platform 8.0 (`C:\Users\Barath\qnx800`)
- **Compiler:** QNX GCC 12.2.0 (`qcc -Vgcc_ntox86_64`)
- **Build Tool:** GNU Make 4.4.1 (bundled in QNX SDP host tools)
- **IDE:** QNX Momentics IDE 8.0.3 / Google Antigravity

---

## 11. QNX Native IPC Explanation

QNX Neutrino IPC is **channel-and-connection oriented** and operates directly across isolated process address spaces via microkernel copy primitives:
1. **`name_attach(NULL, "sensor_aggregator", 0)`** creates a kernel channel (`chid`) and publishes `/dev/name/local/sensor_aggregator` in the pathname space without requiring full resource-manager boilerplate.
2. **`name_open("sensor_aggregator", 0)`** resolves that pathname to a client-side connection ID (`coid`).
3. **`MsgSendv()` / `MsgReceivev()` / `MsgReplyv()`** implement synchronous send-receive-reply transactions with automatic **priority inheritance** from sender to receiver (preventing priority inversion).
4. **System Message & Pulse Hygiene:** Channels created by `name_attach()` automatically enable `_NTO_CHF_DISCONNECT`, `_NTO_CHF_COID_DISCONNECT`, and `_NTO_CHF_UNBLOCK`. Therefore, the server receive loop checks `rcvid == 0` for kernel pulses (`_PULSE_CODE_DISCONNECT` -> `ConnectDetach(scoid)`; `_PULSE_CODE_UNBLOCK` -> `MsgError(unblock_rcvid, ETIMEDOUT)`) and rejects unexpected system I/O messages (`type <= _IO_MAX`) with `MsgError(rcvid, ENOSYS)`.

---

## 12. IOV Transfer Explanation

Rather than copying headers and large sensor buffers into one contiguous temporary staging array on the client, **Input/Output Vectors (`iov_t`)** pass scatter-gather descriptors directly to the QNX kernel:
- On the client, `SETIOV(&siov[0], &submit_req, sizeof(submit_req))` and `SETIOV(&siov[1], batch.samples, batch.payload_bytes)` let the kernel stream header + `>= 64 KB` payload in a single `MsgSendv()` call.
- On the server, `MsgReceivev()` reads only the fixed header first (`sizeof(server_rx_buf_t)`). Only after validating `magic`, `version`, `type`, `payload_bytes >= 65536`, `info.srcmsglen`, and `MsgVerifyEvent()` does the server allocate heap memory and invoke `MsgReadv(rcvid, read_iov, 4, sizeof(msg_submit_req_t))`, pulling the payload across 4 slice-aligned IOV descriptors.
- When returning completed results (`MSG_TYPE_GET_RESULT`), `MsgReplyv()` gathers `msg_result_resp_t`, `worker_metrics_t[4]`, and `anomaly_record_t[32]` from three separate buffers in one IPC reply.

---

## 13. Thread Pool Architecture

Creating and destroying threads per request wastes kernel resources and introduces non-deterministic latency. The server therefore creates a **persistent thread pool** (`agg_thread_pool_t`) at startup:
- **4 Worker Threads (`sensor_wrk_0` .. `sensor_wrk_3`):** Spawned once via `pthread_create()` during `agg_thread_pool_init()`. At startup, each worker signals `worker_ready` so initialization completes only when all four threads are live.
- **Task Partitioning:** `agg_thread_pool_submit_job()` divides `sample_count` evenly across 4 contiguous slices (`base = N / 4`, `rem = N % 4`), enqueues 4 `worker_task_t` entries, and wakes all workers via `pthread_cond_broadcast(&pool->task_available)`.
- **1 Aggregator Thread (`sensor_agg`):** Waits on `job_completed` (`pthread_cond_wait()`). When the 4th worker finishes a job (`tasks_completed == 4`), the job is pushed onto `done_queue` and signaled to the aggregator, which runs `sensor_processor_aggregate_job()` and invokes `server_ipc_on_job_complete()` to deliver the asynchronous pulse.
- **Shutdown:** `agg_thread_pool_destroy()` sets `shutdown = true`, broadcasts all condition variables, and joins all 5 threads with `pthread_join()`.

---

## 14. Mutex and Condition Variable Explanation

- **Mutexes (`pthread_mutex_t`):**
  - `pool->lock` serializes enqueue/dequeue operations on `task_queue` and `done_queue` as well as `ready_count` and `shutdown`.
  - `job->job_mutex` protects per-job completion counters (`tasks_completed`, `tasks_failed`) and worker output arrays when workers write their completed slice telemetry.
  - `ctx->store_mutex` protects the 16-slot concurrent job table (`jobs[]`) shared between the IPC receiver thread and the aggregator thread.
- **Condition Variables (`pthread_cond_t`):**
  - Workers block inside `while (pool->q_count == 0U && !pool->shutdown) pthread_cond_wait(&pool->task_available, &pool->lock);`, eliminating busy-waiting and handling spurious wakeups correctly.
  - The aggregator thread blocks similarly on `pool->job_completed`.
- **Deadlock Avoidance:** Every lock acquisition follows a strict non-nested discipline (`lock depth <= 1` across `store_mutex`, `pool->lock`, and `job_mutex`), and all blocking/IPC operations (`MsgDeliverEvent()`, `MsgReplyv()`, `printf()`) execute outside locks.

---

## 15. Sensor Processing Algorithms

For each batch of $N$ interleaved samples ($N \ge 2048$) across four sensor types $s \in \{\text{Temp}, \text{Humidity}, \text{Gas}, \text{Pressure}\}$:
1. **Average ($\mu_s$):** Each worker accumulates partial sum $\sum x_i$ and count $n_s$ on its slice; the aggregator computes $\mu_s = \frac{\sum_{w=0}^3 S_{w,s}}{\sum_{w=0}^3 n_{w,s}}$.
2. **Minimum and Maximum:** Workers track slice extrema; the aggregator computes global $\min_s$ and $\max_s$.
3. **Boundary-Exact Moving Average Filter (Window $W \in [1, 64]$):**
   - Before scanning `[start_index, end_index)`, each worker primes a per-sensor circular ring buffer of capacity $W$ using up to $W - 1$ preceding readings of each sensor type from `samples[0 .. start_index - 1]` (immutable shared input).
   - During the slice scan, each reading updates the $O(1)$ running sum $\tilde{x}_i = \frac{1}{c_i}\sum_{j=\max(0, i-W+1)}^{i} x_j$ and writes only to disjoint output `filtered_values[i]`.
   - This produces filtered outputs mathematically identical to a sequential full-batch pass with zero cross-thread data races.
4. **Anomaly Detection:** Each sample `raw` is compared against configurable inclusive bounds $[L_{\min,s}, L_{\max,s}]$ (defaults: Temp `[0, 80]` °C, Humidity `[0, 100]` %, Gas `[0, 1000]` ppm, Pressure `[900, 1100]` hPa). Out-of-range samples increment per-sensor/global anomaly counters and record up to `32` `anomaly_record_t` entries.
5. **Performance Measurement:** `clock_gettime(CLOCK_MONOTONIC)` records per-worker duration, queue wait duration, and total job processing duration in nanoseconds.

---

## 16. Asynchronous Pulse Notification

QNX SDP 8.0 enforces **secure event registration** by default:
1. Client creates a private channel (`ChannelCreate(_NTO_CHF_PRIVATE)`) and self-connection (`ConnectAttach(0, 0, chid, _NTO_SIDE_CHANNEL, 0)`).
2. Client initializes a pulse event with `SIGEV_PULSE_INT_INIT(&ev, nc->coid, SIGEV_PULSE_PRIO_INHERIT, PULSE_CODE_JOB_COMPLETE, (int)request_id)` plus `SIGEV_MAKE_UPDATEABLE(&ev)` and `SIGEV_FLAG_CODE_UPDATEABLE`.
3. Client calls `MsgRegisterEvent(&ev, srv_coid)`, converting the `sigevent` into a kernel-authenticated handle bound strictly to `srv_coid`.
4. Client sends the handle inside `msg_submit_req_t`. Server calls `MsgVerifyEvent(rcvid, &req.notify_event)`, immediately replies ACK via `MsgReplyv()`, and runs the 4 workers asynchronously.
5. After aggregation, `event_handler_notify_completion()` sets `sigev_code` (`PULSE_CODE_JOB_COMPLETE` or `PULSE_CODE_JOB_FAILED`) and `sigev_value.sival_int = request_id`, then invokes non-blocking `MsgDeliverEvent(rcvid, &ev)`.
6. Client waits in `MsgReceivePulse()` armed with a 10-second `TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_RECEIVE, ...)`, verifies `pulse.value.sival_int == expected_request_id` (discarding stale pulses), unregisters the handle via `MsgUnregisterEvent()`, and fetches results via `MSG_TYPE_GET_RESULT`.

---

## 17. Flowchart

```mermaid
flowchart TD
    A["Start Server: name_attach() & Spawn 4 Workers + Aggregator"] --> B["Server Blocks in MsgReceivev()"]
    C["Start Client: ChannelCreate() & ConnectAttach()"] --> D["Connect via name_open() (10s Timeout)"]
    D --> E{"Connected?"}
    E -- "No (Timeout 10s)" --> F["Log ERR_CONNECT_TIMEOUT & Cleanup"]
    E -- "Yes" --> G["Generate >=64KB Sensor Batch & CRC32"]
    G --> H["MsgRegisterEvent() -> MsgSendv(SUBMIT_DATA, 2 IOVs)"]
    B --> I{"Valid Header, Size >=64KB, VerifyEvent & CRC32?"}
    I -- "No" --> J["MsgError() -> Reject Request"]
    I -- "Yes" --> K["MsgReadv(4 Slice IOVs) -> MsgReplyv(SUBMIT_ACK)"]
    K --> L["Dispatch 4 Slices to Thread Pool"]
    L --> M["Workers 0..3 Process Slices in Parallel"]
    M --> N["Aggregator Merges Stats & Calls MsgDeliverEvent()"]
    H --> O["Client Waits in TimerTimeout + MsgReceivePulse()"]
    N --> O
    O --> P{"Matching request_id Pulse?"}
    P -- "No (Stale)" --> O
    P -- "Timeout" --> Q["MsgUnregisterEvent() & Exit Error"]
    P -- "Yes" --> R["MsgUnregisterEvent() -> MsgSendv(GET_RESULT)"]
    R --> S["Server MsgReplyv(3 IOVs) & Free Job Slot"]
    S --> T["Client Displays Report & Releases Resources"]
```

---

## 18. Sequence Diagram

```mermaid
sequenceDiagram
    participant C as "sensor_client"
    participant K as "QNX Microkernel"
    participant S as "sensor_server Main"
    participant P as "4-Worker Pool & Aggregator"

    C->>K: ChannelCreate(_NTO_CHF_PRIVATE) + ConnectAttach()
    S->>K: name_attach("sensor_aggregator")
    C->>K: name_open("sensor_aggregator") [<=10s retry]
    C->>K: MsgRegisterEvent(&ev, srv_coid)
    C->>S: MsgSendv(SUBMIT_DATA, header + >=64KB payload)
    S->>K: MsgVerifyEvent() + MsgReadv(4 IOVs)
    S-->>C: MsgReplyv(SUBMIT_ACK) [client unblocked]
    S->>P: Enqueue 4 slice tasks + pthread_cond_broadcast
    C->>K: TimerTimeout(10s) + MsgReceivePulse()
    Note over P: Workers 0..3 compute stats, moving avg, anomalies
    P->>P: Aggregator merges slices (pthread_cond_wait)
    P->>K: MsgDeliverEvent(rcvid, &ev)
    K-->>C: Deliver Pulse (code=10, value=request_id)
    C->>K: MsgUnregisterEvent(&ev)
    C->>S: MsgSendv(GET_RESULT, request_id)
    S-->>C: MsgReplyv(summary + 4 worker metrics + anomalies)
    C->>K: name_close() + ConnectDetach() + ChannelDestroy()
```

---

## 19. Source Code Explanation

| Module | File(s) | Responsibility |
| :--- | :--- | :--- |
| **Shared Config & Types** | `include/config.h`, `include/common.h`, `include/error_codes.h`, `include/sensor_data.h`, `include/protocol.h` | System constants (`65536` B min, `4` workers, `10s` timeout), error enums, `32`-byte `sensor_sample_t`, IPC message structs |
| **Common Helpers** | `common/protocol.c`, `common/validation.c` | `CLOCK_MONOTONIC` clock helpers, `nanosleep`, IEEE CRC-32, header/size/threshold/sample validation |
| **Client Core & Generator** | `client/client.c`, `client/sensor_generator.c` | CLI handling, 10s `name_open()` loop, `MsgSendv()` with `TimerTimeout()`, >=64KB data generator, formatted report output |
| **Client Notification** | `client/notification_client.c` | Private pulse channel setup, `MsgRegisterEvent()`, timed `MsgReceivePulse()`, stale pulse filtering, `MsgUnregisterEvent()` |
| **Server Entry & IPC** | `server/server.c`, `server/server_ipc.c` | Signal handling (`SIGINT`/`SIGTERM`), `name_attach()`, `MsgReceivev()`, `MsgReadv()`, `MsgReplyv()`, job table, `_PULSE_CODE_DISCONNECT` cleanup |
| **Thread Pool** | `server/thread_pool.c` | 4 worker threads + 1 aggregator thread, `pthread_mutex_t` / `pthread_cond_t` queues, clean `pthread_join()` shutdown |
| **Sensor Processor** | `server/sensor_processor.c` | Per-slice stats, boundary-primed ring-buffer moving average, anomaly capture, slice & global aggregation |
| **Async Event Delivery** | `server/event_handler.c` | `MsgVerifyEvent()` validation and non-blocking `MsgDeliverEvent()` pulse emission |
| **Unit Tests** | `tests/test_sensor.c`, `tests/test_processor.c`, `tests/test_protocol.c` | Independent analytical verification, 4-worker parallel equivalence, protocol/bounds validation |

---

## 20. Compilation Procedure

1. Open a Windows command prompt and load the QNX SDP 8.0 environment:
   ```bat
   call C:\Users\Barath\qnx800\qnxsdp-env.bat
   cd /d C:\Users\Barath\ide-8.0.3-workspace\QNX_Sensor_Aggregator
   ```
2. Build debug executables (`x86_64-debug`):
   ```bat
   make rebuild
   make tests
   ```
3. (Optional) Build optimized release executables (`x86_64-release`):
   ```bat
   make BUILD_PROFILE=release rebuild
   make BUILD_PROFILE=release tests
   ```
4. Verify output artifacts in `build/x86_64-debug/`: `sensor_server`, `sensor_client`, `test_sensor`, `test_processor`, `test_protocol`.

---

## 21. Runtime Execution Procedure

Deploy the `build/x86_64-debug/` executables and `run_tests_qnx.sh` to the QNX 8.0 VMware virtual machine (`192.168.177.131` or `192.168.177.130`).

**Terminal 1 (Start Server):**
```sh
./sensor_server -v
```

**Terminal 2 (Run Client):**
```sh
./sensor_client -v
```

**Additional Verification Runs (Terminal 2):**
- 5 repeated 64 KB requests: `./sensor_client -r 5 -s 42 -w 8 -v`
- Invalid message type test: `./sensor_client --test-invalid-msg -v`
- Undersized payload test: `./sensor_client --test-small-payload -v`
- 10-second timeout test (run while server is stopped): `./sensor_client -t 10`
- Automated full suite: `./run_tests_qnx.sh build/x86_64-debug`

---

## 22. Testing Methodology

Testing spans two layers:
1. **Cross-Compilation & Static Verification (Host Windows 11 + QNX SDP 8.0):**
   - Strict compilation with `-std=gnu11 -Wall -Wextra -Werror` across debug (`-g -O0`) and release (`-O2`) profiles.
   - ELF header and dynamic library dependency verification (`x86_64-pc-nto-qnx8.0.0-readelf`).
   - API signature and macro inspection directly against QNX 8.0 headers (`sys/neutrino.h`, `sys/dispatch.h`, `sys/siginfo.h`).
2. **Target Unit & End-to-End Integration Testing (QNX 8.0 VMware):**
   - Three standalone QNX test binaries (`test_protocol`, `test_sensor`, `test_processor`) plus live `sensor_server`/`sensor_client` scenarios covering all 18 mandatory test cases (`docs/testing.md`).

---

## 23. Actual Test Results

### Verified Host Build & Binary Inspection Results (Observed)
- **Debug Build (`make rebuild && make tests`):** Exited with code `0`; zero warnings/errors; generated `sensor_server`, `sensor_client`, `test_sensor`, `test_processor`, `test_protocol`.
- **Release Build (`make BUILD_PROFILE=release rebuild && make BUILD_PROFILE=release tests`):** Exited with code `0`; zero warnings/errors.
- **ELF Inspection (`readelf -h` & `readelf -d` on `sensor_server`):** Confirmed `ELF64`, `Advanced Micro Devices X86-64`, PIE executable dynamically linked to `libm.so.3`, `libc.so.6`, `libgcc_s.so.1`.

### QNX VMware Target Runtime Execution Results
- **Status:** `PENDING TARGET EXECUTION` — QNX VMware hosts (`192.168.177.130` and `192.168.177.131`) had `qconn` (8000) and `ssh` (22) open, but automated non-interactive SSH keys were not provisioned in the environment, so live guest outputs are not fabricated. Execute `./run_tests_qnx.sh build/x86_64-debug` inside the QNX VMware console or Momentics IDE 8.0.3 and record actual captured outputs here.

---

## 24. Screenshots Checklist

When capturing lab record screenshots on Windows 11 and QNX VMware:
1. `qcc` clean build terminal output (`make rebuild && make tests`).
2. Terminal 1 showing `sensor_server -v` startup, `name_attach`, and worker thread creation.
3. Terminal 2 showing `sensor_client -t 10` connection timeout after 10 seconds when server is stopped.
4. Terminal 2 showing `sensor_client -v` 64 KB transfer (`65536` bytes), per-sensor table, 4 worker slices, and detected anomalies.
5. Terminal 2 showing `sensor_client --test-invalid-msg` rejection and `-r 5` repeated requests.
6. Automated `./run_tests_qnx.sh` summary showing all 3 unit binaries and 18 test cases passing.
7. `Ctrl+C` or `--shutdown-server` output demonstrating clean server teardown (`name_detach` + thread joins).

---

## 25. Advantages

- Genuine QNX microkernel IPC isolation and priority inheritance.
- Zero-copy-overhead scatter-gather IOV transfer (`MsgSendv`, `MsgReadv`, `MsgReplyv`).
- Non-blocking asynchronous completion notification using QNX 8.0 secure registered pulses.
- Persistent 4-worker thread pool with zero busy-waiting and boundary-exact parallel moving average filtering.
- Strong defensive validation against malformed headers, undersized payloads, CRC mismatches, stale pulses, and abrupt client disconnects.

---

## 26. Limitations

- Simulated sensor data uses deterministic PRNG math rather than physical ADC/I2C/SPI hardware drivers.
- Default scheduling uses standard inherited POSIX priorities; hard real-time guarantees require explicit privileged `SCHED_FIFO` / CPU affinity tuning and worst-case execution time profiling on target hardware.
- Maximum concurrent active/unclaimed jobs are bounded to `MAX_CONCURRENT_JOBS = 16` to prevent unbounded memory exhaustion.

---

## 27. Future Enhancements

- Integrate real hardware sensor device drivers via QNX Resource Managers (`/dev/sensors/*`).
- Add `SCHED_FIFO` real-time priority configuration and QNX System Profiler trace instrumentation (`traceprinter`) for kernel-level latency graphs.
- Persist anomaly logs to circular flash storage or stream summaries over TCP/MQTT from an edge gateway thread.

---

## 28. Conclusion

This project successfully designed, implemented, and cross-compiled a complete multi-process, multi-threaded **Real-Time Sensor Data Aggregator** tailored for **QNX Neutrino RTOS 8.0 (x86_64)**. By combining QNX Native IOV message passing (`>= 64 KB`), a synchronized 4-worker POSIX thread pool, boundary-exact statistical and moving-average processing, configurable anomaly detection, and QNX 8.0 secure pulse notifications (`MsgRegisterEvent()` / `MsgDeliverEvent()`), the system demonstrates production-grade embedded software engineering practices suitable for undergraduate ECE systems design.

---

## 29. References

1. QNX Software Systems, *QNX SDP 8.0 C Library Reference* (`MsgSendv`, `MsgReceivev`, `MsgReadv`, `MsgReplyv`, `MsgRegisterEvent`, `MsgVerifyEvent`, `MsgDeliverEvent`, `TimerTimeout`, `name_attach`, `name_open`), installed locally at `C:\Users\Barath\qnx800\target\qnx\usr\help\`.
2. QNX Software Systems, *Getting Started with the QNX OS — Message Passing & Pulses*, QNX SDP 8.0 Documentation.
3. QNX Software Systems, *QNX OS System Architecture — Interprocess Communication (IPC) and Events*, QNX SDP 8.0 Documentation.
4. POSIX.1-2008 / IEEE Std 1003.1 Threads (`pthread_create`, `pthread_mutex_*`, `pthread_cond_*`) & Real-Time Clocks (`clock_gettime`, `nanosleep`).
