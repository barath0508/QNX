# Real-Time Sensor Data Aggregator with Threaded Processing (QNX RTOS 8.0)

A modular QNX Neutrino RTOS 8.0 (`x86_64`) client-server application demonstrating QNX Native IPC (`name_attach` / `name_open`), scatter-gather IOV bulk transfers (`>= 64 KB` via `MsgSendv`, `MsgReceivev`, `MsgReadv`, `MsgReplyv`), a persistent 4-worker POSIX thread pool with `pthread_mutex_t` and `pthread_cond_t`, statistical + moving-average + anomaly sensor analytics, and genuine asynchronous completion notification via QNX 8.0 secure events (`MsgRegisterEvent` / `MsgDeliverEvent` / `SIGEV_PULSE_INT_INIT`).

---

## Project Structure

```text
QNX_Sensor_Aggregator/
├── include/          # Shared config, error codes, sensor structs, IPC protocol
├── common/           # CRC-32, CLOCK_MONOTONIC helpers, message/sample validation
├── client/           # sensor_client, deterministic sensor generator, pulse endpoint
├── server/           # sensor_server, IPC loop, 4-worker thread pool, processor, event handler
├── tests/            # QNX-compiled unit test suites (test_sensor, test_processor, test_protocol)
├── docs/             # Architecture, design, API reference, testing, user manual, full report
├── build/            # QNX x86_64-debug and x86_64-release build outputs
├── Makefile          # QNX SDP 8.0 Makefile (qcc -Vgcc_ntox86_64)
├── run_tests_qnx.sh  # Automated QNX VMware test script (unit + 18 integration tests)
├── PROJECT_REQUIREMENTS.md
└── DEVELOPMENT_STATUS.md
```

---

## HOW TO BUILD

### 1. Configure QNX SDP 8.0 Environment (Windows 11)
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd /d C:\Users\Barath\ide-8.0.3-workspace\QNX_Sensor_Aggregator
```

### 2. Compile Server, Client, and Unit Tests
```bat
make rebuild
make tests
```
Or build individually:
```bat
make server
make client
make tests
```
Build outputs (`x86_64-debug`):
- `build\x86_64-debug\sensor_server`
- `build\x86_64-debug\sensor_client`
- `build\x86_64-debug\test_sensor`
- `build\x86_64-debug\test_processor`
- `build\x86_64-debug\test_protocol`

Clean build artifacts:
```bat
make clean
```

---

## HOW TO RUN (QNX 8.0 VMware Target)

First deploy the binaries from Windows to your QNX VM (`192.168.177.131` for `vm2`, or `192.168.177.130` for `vm1`):
```bat
ssh -m hmac-sha2-256 qnxuser@192.168.177.131 "mkdir -p /tmp/sensor_agg/build/x86_64-debug"
scp -o MACs=hmac-sha2-256 build\x86_64-debug\sensor_server build\x86_64-debug\sensor_client build\x86_64-debug\test_sensor build\x86_64-debug\test_processor build\x86_64-debug\test_protocol qnxuser@192.168.177.131:/tmp/sensor_agg/build/x86_64-debug/
scp -o MACs=hmac-sha2-256 run_tests_qnx.sh qnxuser@192.168.177.131:/tmp/sensor_agg/
```

### Terminal 1: Start the Server
```sh
cd /tmp/sensor_agg
./build/x86_64-debug/sensor_server -v
```

### Terminal 2: Start the Client
```sh
cd /tmp/sensor_agg
./build/x86_64-debug/sensor_client -v
```

---

## HOW TO VERIFY

1. **Verify 64 KB IOV Transfer:**
   Run `./build/x86_64-debug/sensor_client -v`. Confirm the output prints `Payload Size : 65536 bytes (2048 samples)` and the server logs `Accepted req=1 ... samples=2048 bytes=65536`.
2. **Verify Four Worker Threads:**
   Inspect the `Worker Thread Pool Telemetry` table in client output showing `Worker 0` (`[0..512)`), `Worker 1` (`[512..1024)`), `Worker 2` (`[1024..1536)`), and `Worker 3` (`[1536..2048)`), each processing `512` samples with individual `CLOCK_MONOTONIC` timings.
3. **Verify Sensor Processing (Avg, Min/Max, Moving Avg, Anomalies):**
   Check the `Per-Sensor Aggregated Statistics` table (`Temperature`, `Humidity`, `Gas`, `Pressure`) and `Sample Anomaly Records`, and execute `./build/x86_64-debug/test_processor` to compare parallel 4-worker results against analytical closed-form expectations.
4. **Verify Asynchronous Pulse Notification:**
   With `-v` enabled on both terminals, observe the server replying `ACK` immediately, completing the 4 workers, and logging `sending async pulse`, followed by the client logging `Received async completion pulse for req=1` before issuing `MSG_TYPE_GET_RESULT`.
5. **Verify 10-Second Connection Timeout & Negative Protocol Checks:**
   - Stop `sensor_server` and run `./build/x86_64-debug/sensor_client -t 10` (times out after ~10 seconds).
   - Start `sensor_server` and run `./build/x86_64-debug/sensor_client --test-invalid-msg -v` and `./build/x86_64-debug/sensor_client --test-small-payload -v`.
   - Run 5 repeated requests: `./build/x86_64-debug/sensor_client -r 5 -v`.
6. **Run All Automated Checks at Once:**
   ```sh
   chmod +x /tmp/sensor_agg/run_tests_qnx.sh /tmp/sensor_agg/build/x86_64-debug/*
   cd /tmp/sensor_agg
   ./run_tests_qnx.sh build/x86_64-debug
   ```

---

## Documentation Index

- [System Architecture](docs/architecture.md)
- [Detailed Design](docs/design.md)
- [API Reference](docs/api_reference.md)
- [Testing & Verification Matrix](docs/testing.md)
- [User Manual](docs/user_manual.md)
- [Full ECE Project Report (29 Sections)](docs/PROJECT_REPORT.md)
- [Word Assignment Record (`Docs/QNX_Sensor_Aggregator_Assignment.docx`)](../Docs/QNX_Sensor_Aggregator_Assignment.docx)
- [Word Project Report (`Docs/QNX_Sensor_Aggregator_Project_Report.docx`)](../Docs/QNX_Sensor_Aggregator_Project_Report.docx)
- [Requirements Compliance Checklist](PROJECT_REQUIREMENTS.md)
- [Development Status Log](DEVELOPMENT_STATUS.md)
