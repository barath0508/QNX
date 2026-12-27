# Detailed Software Design Specification

## 1. Binary Protocol & Alignment Design

Every IPC transfer relies on fixed-width `<stdint.h>` integers and IEEE 754 `double` fields without compiler-dependent `long` or pointer types inside shared structs (except QNX's `struct sigevent` inside `msg_submit_req_t`, which is kernel-defined for the target ABI).

- **`sensor_sample_t` (32 bytes, compile-time verified with `_Static_assert`):**
  - `sequence_id` (`uint32_t`, offset 0)
  - `sensor_type` (`uint32_t`, offset 4)
  - `timestamp_ns` (`uint64_t`, offset 8)
  - `value` (`double`, offset 16)
  - `sensor_node_id` (`uint32_t`, offset 24)
  - `flags` (`uint32_t`, offset 28)
- **Minimum 64 KB Payload:**
  - `MIN_PAYLOAD_BYTES = 65536U` -> `MIN_SAMPLE_COUNT = 2048U` (`2048 * 32 = 65536` bytes).
  - Interleaving sensor types (`sequence_id % 4`) ensures every worker's contiguous quarter (`[0..512)`, `[512..1024)`, `[1024..1536)`, `[1536..2048)`) processes all four sensor channels equally (`128` samples each per worker in the default batch).

## 2. Two-Stage IOV Transfer & Scatter-Gather Layout

### Stage A: Submission (`MSG_TYPE_SUBMIT_DATA`)
- **Client `MsgSendv()`:**
  - `siov[0]`: `msg_submit_req_t` (header + metadata + `notify_event` handle)
  - `siov[1]`: `sensor_sample_t[sample_count]` (`>= 65536` bytes)
  - `riov[0]`: `msg_submit_ack_t`
- **Server `MsgReceivev()` + `MsgReadv()`:**
  - `MsgReceivev(attach->chid, recv_iov, 1, &info)` reads up to `sizeof(server_rx_buf_t)` into stack storage.
  - Validates `type > _IO_MAX`, `magic == MSG_PROTOCOL_MAGIC`, `version == MSG_PROTOCOL_VERSION`, `payload_bytes >= 65536`, `payload_bytes <= 16 MB`, `info.srcmsglen == sizeof(msg_submit_req_t) + payload_bytes`, and `MsgVerifyEvent(rcvid, &req.notify_event)`.
  - Allocates `samples` (`calloc`) and builds 4 worker-aligned `iov_t` segments `read_iov[0..3]`.
  - Calls `MsgReadv(rcvid, read_iov, 4, sizeof(msg_submit_req_t))` to gather the payload into `samples`.
  - Verifies IEEE CRC-32 against `req.payload_crc32`, then replies immediately via `MsgReplyv(rcvid, EOK, ack_iov, 1)`.

### Stage B: Result Retrieval (`MSG_TYPE_GET_RESULT`)
- **Client `MsgSendv()`:**
  - `siov[0]`: `msg_result_req_t` (`request_id`)
  - `riov[0]`: `msg_result_resp_t` (global summary)
  - `riov[1]`: `worker_metrics_t[4]` (per-worker timing & counts)
  - `riov[2]`: `anomaly_record_t[32]` (first 32 anomaly details)
- **Server `MsgReplyv()`:**
  - Verifies ownership (`slot->client_scoid == info->scoid`), copies completed data out of the slot, frees slot buffers, and replies with `MsgReplyv(rcvid, EOK, rep_iov, 3)`.

## 3. Concurrency, Locking Order & Deadlock Prevention

Three mutexes exist with strict non-nested or single-direction discipline:
1. `store_mutex` (`server_ipc_ctx_t`): protects `jobs[0..15]` allocation, lookup, state transitions, and `completed_jobs`.
2. `pool->lock` (`agg_thread_pool_t`): protects `task_queue`, `done_queue`, `ready_count`, and `shutdown`.
3. `job->job_mutex` (`sensor_job_t`): protects per-job `tasks_completed`, `tasks_failed`, `worker_metrics[]`, `worker_stats[][]`, and `summary`.

**Invariant:** No thread ever holds `store_mutex` while acquiring `pool->lock`, and no thread ever holds `pool->lock` while acquiring `job->job_mutex` or calling blocking I/O / `MsgDeliverEvent()`. Thus circular wait is structurally impossible.

## 4. Client Disconnect & Resource Lifecycle

- Normal flow: Client sends `SUBMIT_DATA` -> Server replies ACK -> Workers finish -> Aggregator calls `MsgDeliverEvent` -> Client receives pulse -> Client unregisters handle via `MsgUnregisterEvent` -> Client sends `GET_RESULT` -> Server frees `samples` and `filtered_values` and returns result -> Client calls `name_close` -> Server receives `_PULSE_CODE_DISCONNECT` and calls `ConnectDetach(pulse.scoid)`.
- Abrupt client crash during processing: `_PULSE_CODE_DISCONNECT` marks active jobs for `scoid` as `client_disconnected = true`; when the last active job for `scoid` finishes in the aggregator, buffers are freed and `ConnectDetach(scoid)` runs cleanly without leaking connections or memory.
