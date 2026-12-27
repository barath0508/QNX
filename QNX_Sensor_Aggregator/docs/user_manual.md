# User Manual: QNX Real-Time Sensor Data Aggregator

## 1. Prerequisites
- **Host:** Windows 11 with QNX SDP 8.0 installed at `C:\Users\Barath\qnx800` (and optional QNX Momentics IDE 8.0.3).
- **Target:** QNX Neutrino RTOS 8.0 x86_64 VMware virtual machine (`vm2` at `192.168.177.131` or `vm1` at `192.168.177.130`).

## 2. Building on Windows 11

### Option A: Command Line (QNX SDP Environment)
Open Windows `cmd.exe` (or wrap via `cmd /c` in PowerShell):
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd /d C:\Users\Barath\ide-8.0.3-workspace\QNX_Sensor_Aggregator
make rebuild
make tests
```
Optional release build (`-O2`):
```bat
make BUILD_PROFILE=release rebuild
make BUILD_PROFILE=release tests
```

### Option B: QNX Momentics IDE 8.0.3
1. Open workspace `C:\Users\Barath\ide-8.0.3-workspace`.
2. Choose **File -> Import -> Existing Projects into Workspace** and select `QNX_Sensor_Aggregator`.
3. Build configuration `x86_64-debug`.
4. Use Momentics Run/Debug Configurations targeting `vm2` (`qconn` port `8000`) to launch `sensor_server` and `sensor_client`.

## 3. Deploying to QNX VMware
From Windows PowerShell / cmd (enter your VM password when prompted by `scp` / `ssh`):
```bat
ssh -m hmac-sha2-256 qnxuser@192.168.177.131 "mkdir -p /tmp/sensor_agg/build/x86_64-debug"
scp -o MACs=hmac-sha2-256 build\x86_64-debug\sensor_server build\x86_64-debug\sensor_client build\x86_64-debug\test_sensor build\x86_64-debug\test_processor build\x86_64-debug\test_protocol qnxuser@192.168.177.131:/tmp/sensor_agg/build/x86_64-debug/
scp -o MACs=hmac-sha2-256 run_tests_qnx.sh qnxuser@192.168.177.131:/tmp/sensor_agg/
```

## 4. Running Manually in Two Terminals on QNX VM

### Terminal 1 (Server)
```sh
cd /tmp/sensor_agg
./build/x86_64-debug/sensor_server -v
```
Options:
- `-n <name>`: custom service attach name (default: `sensor_aggregator`).
- `-m <count>`: automatically exit after completing `<count>` jobs.
- `-v`: verbose IPC, worker, and async pulse logging.

### Terminal 2 (Client)
```sh
cd /tmp/sensor_agg
./build/x86_64-debug/sensor_client -v
```
Useful client invocations:
- Default 64 KB batch (`2048` samples), seed `42`, window `8`:
  `./build/x86_64-debug/sensor_client -v`
- Larger 128 KB batch (`4096` samples) repeated 5 times:
  `./build/x86_64-debug/sensor_client -n 4096 -r 5 -w 12 -v`
- Normal readings only (`0%` anomaly injection):
  `./build/x86_64-debug/sensor_client -N -v`
- Verify 10-second connection timeout when server is stopped:
  `./build/x86_64-debug/sensor_client -t 10`
- Verify invalid message rejection:
  `./build/x86_64-debug/sensor_client --test-invalid-msg -v`
- Verify < 64 KB payload rejection:
  `./build/x86_64-debug/sensor_client --test-small-payload -v`
- Gracefully stop server remotely:
  `./build/x86_64-debug/sensor_client --shutdown-server`

## 5. Troubleshooting
- **`Corrupted MAC on input` in Windows OpenSSH:** Add `-m hmac-sha2-256` (for `ssh`) or `-o MACs=hmac-sha2-256` (for `scp`).
- **`name_attach` fails with `EEXIST`:** Another instance of `sensor_server` is still running; terminate it or pass `-n <alt_name>`.
- **`MsgRegisterEvent` or `MsgDeliverEvent` returns `EACCES`:** Ensure `sensor_client` registered the event against the exact `srv_coid` returned by `name_open()` and did not attempt to deliver an unregistered `sigevent`.
