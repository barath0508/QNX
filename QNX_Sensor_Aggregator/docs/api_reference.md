# API Reference

## 1. Common Headers & Utilities (`include/`, `common/`)

### `common/protocol.c` & `common/validation.c`
- `uint64_t common_monotonic_ns(void)` — Queries `CLOCK_MONOTONIC` via `clock_gettime()` and returns nanoseconds.
- `int common_sleep_ms(uint32_t ms)` — Bounded `nanosleep()` wrapper that resumes on `EINTR`.
- `uint32_t common_crc32(const void *data, size_t len)` — IEEE 802.3 CRC-32 checksum calculation.
- `const char *agg_error_to_str(agg_error_t err)` — Converts `agg_error_t` status values to diagnostic strings.
- `void sensor_thresholds_init_default(sensor_thresholds_t *thresholds)` — Populates default `[min, max]` limits (`Temp: 0..80 C`, `Humidity: 0..100 %`, `Gas: 0..1000 ppm`, `Pressure: 900..1100 hPa`).
- `void protocol_init_header(msg_header_t *hdr, uint16_t type, uint32_t request_id)` — Initializes protocol header fields (`magic`, `version`, `type`, `request_id`).
- `int validate_message_header(const msg_header_t *hdr)` — Validates magic, version, and known message types (`> _IO_MAX`).
- `int validate_thresholds(const sensor_thresholds_t *thresholds)` — Ensures finite limits with `min_valid < max_valid`.
- `int validate_submit_request(const msg_submit_req_t *req, size_t total_msg_len)` — Enforces payload >= `65536` bytes, <= `16 MB`, sample count consistency, window `[1..64]`, and total IOV message size match.
- `int validate_sensor_sample(const sensor_sample_t *sample)` — Ensures `sensor_type < 4` and finite `double value`.

## 2. Client APIs (`client/`)

### `client/sensor_generator.h` / `.c`
- `void sensor_generator_default_config(sensor_batch_config_t *cfg)` — Sets `2048` samples (`65536` bytes), seed `42`, anomaly rate `2%`, default thresholds.
- `int sensor_generator_create_batch(const sensor_batch_config_t *cfg, sensor_batch_t *batch)` — Allocates and populates interleaved sensor readings, optional injected anomalies, and CRC-32.
- `void sensor_generator_free_batch(sensor_batch_t *batch)` — Frees sample buffer and zeroes descriptor.

### `client/notification_client.h` / `.c`
- `int notification_client_init(notification_client_t *nc)` — Creates `_NTO_CHF_PRIVATE` channel and attaches self-connection via `ConnectAttach()`.
- `int notification_client_prepare_event(notification_client_t *nc, int server_coid, uint32_t request_id, struct sigevent *out_event)` — Initializes `SIGEV_PULSE_INT_INIT` with updateable value/code flags and registers it via `MsgRegisterEvent()`.
- `int notification_client_wait(notification_client_t *nc, uint32_t expected_request_id, uint32_t timeout_sec, int32_t *out_job_status)` — Waits on `MsgReceivePulse()` armed with `TimerTimeout(_NTO_TIMEOUT_RECEIVE)` and discards stale pulses.
- `void notification_client_release_event(notification_client_t *nc)` — Calls `MsgUnregisterEvent()`.
- `void notification_client_destroy(notification_client_t *nc)` — Releases event, detaches `coid`, and destroys `chid`.

## 3. Server APIs (`server/`)

### `server/server_ipc.h` / `.c`
- `int server_ipc_init(server_ipc_ctx_t *ctx, const char *attach_name, uint32_t max_requests, bool verbose)` — Registers `/dev/name/local/<attach_name>` with `name_attach()`, initializes mutexes/job slots, and spawns the 4-worker thread pool.
- `int server_ipc_run(server_ipc_ctx_t *ctx, volatile int *stop_flag)` — Executes `MsgReceivev()` dispatch loop handling `MSG_TYPE_*`, `_IO_MAX` rejection, `_PULSE_CODE_DISCONNECT`, and `_PULSE_CODE_UNBLOCK`.
- `void server_ipc_on_job_complete(sensor_job_t *job, void *user_ctx)` — Updates job state (or detaches disconnected client) and triggers asynchronous notification.
- `void server_ipc_destroy(server_ipc_ctx_t *ctx)` — Joins all threads, frees remaining buffers, destroys mutexes, and calls `name_detach()`.

### `server/thread_pool.h` / `.c`
- `int agg_thread_pool_init(agg_thread_pool_t *pool, job_completion_cb_t completion_cb, void *completion_ctx, bool verbose)` — Initializes mutex + 3 condvars, launches 4 worker threads and 1 aggregator thread, waits until all 4 workers are ready.
- `int agg_thread_pool_submit_job(agg_thread_pool_t *pool, sensor_job_t *job)` — Splits `sample_count` across 4 tasks and broadcasts on `task_available`.
- `void agg_thread_pool_destroy(agg_thread_pool_t *pool)` — Broadcasts shutdown, joins all threads, destroys sync objects.

### `server/sensor_processor.h` / `.c`
- `int sensor_processor_process_slice(sensor_job_t *job, uint32_t worker_id, uint32_t start_index, uint32_t end_index)` — Computes per-slice statistics, boundary-primed moving average, anomalies, and `CLOCK_MONOTONIC` duration.
- `int sensor_processor_aggregate_job(sensor_job_t *job)` — Combines all 4 slices into global `sensor_summary_t`.
- `int sensor_processor_compute_reference(...)` — Single-threaded reference used to validate parallel equivalence.

### `server/event_handler.h` / `.c`
- `int event_handler_verify_client_event(rcvid_t rcvid, const struct sigevent *event)` — Validates client event handle via `MsgVerifyEvent()`.
- `int event_handler_notify_completion(rcvid_t rcvid, struct sigevent *event, uint32_t request_id, int32_t job_status)` — Sends async completion pulse via `MsgDeliverEvent()`.
