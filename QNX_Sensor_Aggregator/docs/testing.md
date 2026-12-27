# Testing Plan, Methodology, and Verification Report

## 1. Environment & Verification Scope

- **Host Build Environment Verified:** Windows 11, QNX SDP 8.0 (`C:\Users\Barath\qnx800`), `qcc -Vgcc_ntox86_64` (GCC 12.2.0), GNU Make 4.4.1.
- **Compiled QNX x86_64 ELF Binaries (Debug & Release, 0 warnings with `-Wall -Wextra -Werror`):**
  - `build/x86_64-debug/sensor_server` & `build/x86_64-release/sensor_server`
  - `build/x86_64-debug/sensor_client` & `build/x86_64-release/sensor_client`
  - `build/x86_64-debug/test_sensor` & `build/x86_64-release/test_sensor`
  - `build/x86_64-debug/test_processor` & `build/x86_64-release/test_processor`
  - `build/x86_64-debug/test_protocol` & `build/x86_64-release/test_protocol`
- **Target Execution Status:** QNX VMware targets `vm1` (`192.168.177.130`) and `vm2` (`192.168.177.131`) require interactive SSH credentials or Momentics IDE deployment (`qconn` port 8000), so **live target execution on QNX VMware is marked `PENDING TARGET EXECUTION`**. No runtime results have been fabricated.

## 2. Independent Numerical Expected Values (`tests/test_processor.c`)

`test_processor` constructs a deterministic 2048-sample (`65536`-byte) dataset across all 4 sensor types (`512` samples each, `k = 0..511`), with `window = 4`:
- **Temperature:** `20.0 + 0.05 * k` (`[20.00 .. 45.55]`), except `seq = 12` (`k = 3`) overwritten with `95.0` (anomaly > `80.0`):
  - Exact sum = $512 \times \frac{20.0 + 45.55}{2} - 20.15 + 95.0 = 16780.80 - 20.15 + 95.0 = 16855.65$
  - Exact expected average = $16855.65 / 512 \approx 32.921191406$
  - Exact expected min = `20.0`, max = `95.0`
  - Exact 4-sample moving average at `seq = 12`: $(20.00 + 20.05 + 20.10 + 95.00) / 4 = 38.7875$
- **Cross-Worker Anomalies:** `seq = 12` (`95.0` in Worker 0), `seq = 513` (`-5.0` in Worker 1), `seq = 1026` (`1500.0` in Worker 2), `seq = 1603` (`850.0` in Worker 3) -> total `4` anomalies, `1` per worker.
- `test_processor` compares all 2048 filtered outputs and all summary statistics from the 4-worker parallel `agg_thread_pool` against both the closed-form expectations and the single-threaded reference within `1e-9`.

## 3. Mandatory 18 Test Cases Matrix

| Test ID | Test Case Description | Verification Mechanism / Command on QNX VM | Build Status | Target Runtime Status |
| :--- | :--- | :--- | :--- | :--- |
| **TEST 1** | Server starts successfully | `./sensor_server -v` registers `/dev/name/local/sensor_aggregator` (`name_attach`) | Compiled (`qcc`) | Pending VM run (`run_tests_qnx.sh`) |
| **TEST 2** | Client connects successfully | `./sensor_client -v` connects via `name_open()` | Compiled (`qcc`) | Pending VM run |
| **TEST 3** | Client cannot connect when server is unavailable | `./sensor_client -S sensor_aggregator_absent -t 10` exits non-zero | Compiled (`qcc`) | Pending VM run |
| **TEST 4** | Client timeout occurs after 10 seconds | Measure wall time of `./sensor_client -S sensor_aggregator_absent -t 10` (~10 s) | Compiled (`qcc`) | Pending VM run |
| **TEST 5** | 64 KB payload is transferred successfully | Default `./sensor_client -v` sends `2048 x 32 = 65536` bytes via `MsgSendv()` & CRC32 check | Compiled (`qcc`) | Pending VM run |
| **TEST 6** | Invalid message type is rejected | `./sensor_client --test-invalid-msg -v` & `./test_protocol` | Compiled (`qcc`) | Pending VM run |
| **TEST 7** | Four worker threads are created | `sensor_server -v` logs `sensor_wrk_0..3` startup; `test_processor` asserts `worker_count == 4` | Compiled (`qcc`) | Pending VM run |
| **TEST 8** | All worker threads process assigned data | Client report displays `[0..512)`, `[512..1024)`, `[1024..1536)`, `[1536..2048)` (`512` samples each) | Compiled (`qcc`) | Pending VM run |
| **TEST 9** | Average calculations are correct | `test_processor` compares parallel avg vs analytical formula (`tol 1e-9`) | Compiled (`qcc`) | Pending VM run |
| **TEST 10** | Minimum and maximum calculations are correct | `test_processor` asserts exact `20.0`, `95.0`, `-5.0`, `1500.0`, `850.0` | Compiled (`qcc`) | Pending VM run |
| **TEST 11** | Moving average filtering works | `test_processor` verifies `seq=12` MA (`38.7875`) and full 2048-point equivalence | Compiled (`qcc`) | Pending VM run |
| **TEST 12** | Anomaly detection works | `test_sensor`, `test_processor`, and `./sensor_client -a 2` verify threshold breaches | Compiled (`qcc`) | Pending VM run |
| **TEST 13** | Mutex synchronization works | `test_processor` runs 4 concurrent workers updating `job_mutex` & `pool->lock` | Compiled (`qcc`) | Pending VM run |
| **TEST 14** | Condition variable synchronization works | `test_processor` blocks/wakes on `task_available`, `worker_ready`, `job_completed` | Compiled (`qcc`) | Pending VM run |
| **TEST 15** | Asynchronous pulse notification works | `MsgRegisterEvent` + `MsgDeliverEvent` + `MsgReceivePulse` verified in live run | Compiled (`qcc`) | Pending VM run |
| **TEST 16** | Client receives correct completion notification | Client validates `pulse.code` and `pulse.value.sival_int == request_id` | Compiled (`qcc`) | Pending VM run |
| **TEST 17** | Repeated client requests work | `./sensor_client -r 5 -v` executes 5 sequential 64 KB async cycles | Compiled (`qcc`) | Pending VM run |
| **TEST 18** | Memory and resources cleaned up correctly | `./sensor_client --shutdown-server` / `Ctrl+C` joins all threads, frees jobs, calls `name_detach()` | Compiled (`qcc`) | Pending VM run |

## 4. How to Execute All 18 Tests on QNX VMware

Copy `build/x86_64-debug/` and `run_tests_qnx.sh` to the QNX VM and run:
```sh
chmod +x run_tests_qnx.sh build/x86_64-debug/sensor_server build/x86_64-debug/sensor_client build/x86_64-debug/test_*
./run_tests_qnx.sh build/x86_64-debug
```
