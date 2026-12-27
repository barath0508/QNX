# QNX Neutrino RTOS 8.0 — Lab Assignments & Capstone Project

QNX Neutrino RTOS C programming assignments and final project developed in **QNX Software Development Platform 8.0 / Momentics IDE (8.0.3)** targeting **`x86_64`** on a **QNX 8.0 VMware Virtual Machine**.

---

## Repository Structure

```text
.
├── Assignment_1/            # Week 1: Hello World on Momentics IDE & QNX VM
├── Assignment_2_1/          # Week 2.1: Multi-process creation using fork() and wait()
├── Assignment_2_2/          # Week 2.2: Multi-threaded array summation with POSIX threads
├── Assignment_2_3/          # Week 2.3: Thread synchronization using a mutex lock
├── Assignment_2_4/          # Week 2.4: Parallel array slice updates protected by a mutex
├── Assignment_2_5/          # Week 2.5: Multithreaded state machine with mutex & condition variable
├── Assignment_3_1_Client/   # Week 3.1: QNX message + pulse IPC client ("pulse_server7")
├── Assignment_3_1_Server/   # Week 3.1: QNX message + pulse IPC server ("pulse_server7")
├── Assignment_3_2_Client/   # Week 3.2: Synchronous MsgSend() IPC client ("my_server1")
├── Assignment_3_2_Server/   # Week 3.2: Synchronous MsgReceive()/MsgReply() server ("my_server1")
├── Assignment_3_3_Client/   # Week 3.3: Named channel message + pulse client ("named_server")
├── Assignment_3_3_Server/   # Week 3.3: Named channel message + pulse server ("named_server")
├── Assignment_4_1_Client/   # Week 4.1: Scatter-gather IOV MsgSendv() client ("iov_server")
├── Assignment_4_1_Server/   # Week 4.1: Scatter-gather IOV MsgReplyv() server ("iov_server")
├── Assignment_4_2_Client/   # Week 4.2: Multi-code pulse sender client ("pulse_server11")
├── Assignment_4_2_Server/   # Week 4.2: Multi-code pulse dispatcher server ("pulse_server11")
├── Assignment_5_Client/     # Week 5: Event notification pulse client ("event_server")
├── Assignment_5_Server/     # Week 5: Event notification pulse server ("event_server")
├── Assignment_6_1_Reader/   # Week 6.1: POSIX shared memory reader (/myshm)
├── Assignment_6_1_Writer/   # Week 6.1: POSIX shared memory writer (/myshm)
├── Assignment_6_2/          # Week 6.2: Interrupt Service Thread (IST) simulation with timer pulses
├── Assignment_7_1/          # Week 7.1: Periodic POSIX timer via SIGEV_PULSE_INIT()
├── Assignment_7_2/          # Week 7.2: Periodic POSIX timer via SIGEV_SIGNAL (SIGALRM)
├── Assignment_7_3/          # Week 7.3: Read/update CLOCK_REALTIME (clock_gettime / clock_settime)
├── Assignment_8_1/          # Week 8.1: Basic Character Device Resource Manager (/dev/mydevice)
├── Assignment_8_2/          # Week 8.2: Character Device Resource Manager with custom io_read() (/dev/myread)
├── QNX_Sensor_Aggregator/   # Capstone Project: Real-Time Sensor Data Aggregator (IOV >= 64KB, 4-worker pool, async MsgDeliverEvent pulses)
└── Docs/                    # Lab record & project Word documents (Assignment_1.docx – Assignment_8.docx, QNX_Sensor_Aggregator_*.docx)
```

Each folder includes its own `README.md` explaining the **Concept**, **Program**, and **Build & Execution** steps.

---

## Programs Overview

### Week 1–2: Fundamentals, Processes & POSIX Threads
| Project | Concept | Key APIs | Guide |
| :--- | :--- | :--- | :--- |
| `Assignment_1` | Cross-compiled QNX Hello World | `printf()` | [`Assignment_1/README.md`](Assignment_1/README.md) |
| `Assignment_2_1` | Multi-process creation & reaping | `fork()`, `getpid()`, `getppid()`, `wait()` | [`Assignment_2_1/README.md`](Assignment_2_1/README.md) |
| `Assignment_2_2` | Parallel array summation (2 threads) | `pthread_create()`, `pthread_join()` | [`Assignment_2_2/README.md`](Assignment_2_2/README.md) |
| `Assignment_2_3` | Race-condition protection via mutex | `pthread_mutex_init/lock/unlock/destroy()` | [`Assignment_2_3/README.md`](Assignment_2_3/README.md) |
| `Assignment_2_4` | Parallel 4-thread array slice updates | `pthread_create()`, `pthread_mutex_t` | [`Assignment_2_4/README.md`](Assignment_2_4/README.md) |
| `Assignment_2_5` | State machine synchronization | `pthread_cond_init/wait/signal/destroy()` | [`Assignment_2_5/README.md`](Assignment_2_5/README.md) |

### Week 3–5: QNX Native IPC, IOVs & Event Pulses
| Client / Server Pair | Concept | Service Name / Key APIs | Guides |
| :--- | :--- | :--- | :--- |
| `Assignment_3_1` | Sync message + async pulse IPC | `"pulse_server7"`, `name_attach/open`, `MsgSend/Pulse` | [Client](Assignment_3_1_Client/README.md) · [Server](Assignment_3_1_Server/README.md) |
| `Assignment_3_2` | Basic Send/Receive/Reply | `"my_server1"`, `MsgSend()`, `MsgReceive()`, `MsgReply()` | [Client](Assignment_3_2_Client/README.md) · [Server](Assignment_3_2_Server/README.md) |
| `Assignment_3_3` | Named channel message + pulse | `"named_server"`, `MsgSend()`, `MsgSendPulse()` | [Client](Assignment_3_3_Client/README.md) · [Server](Assignment_3_3_Server/README.md) |
| `Assignment_4_1` | Scatter-gather IOV transfer | `"iov_server"`, `SETIOV()`, `MsgSendv()`, `MsgReplyv()` | [Client](Assignment_4_1_Client/README.md) · [Server](Assignment_4_1_Server/README.md) |
| `Assignment_4_2` | Multi-code pulse dispatching | `"pulse_server11"`, `MsgSendPulse()`, `struct _pulse` | [Client](Assignment_4_2_Client/README.md) · [Server](Assignment_4_2_Server/README.md) |
| `Assignment_5` | Multi-event pulse notification | `"event_server"`, `EVENT1..3`, `MsgSendPulse()` | [Client](Assignment_5_Client/README.md) · [Server](Assignment_5_Server/README.md) |

### Week 6–8: Shared Memory, Timers, Clocks & Resource Managers
| Project | Concept | Key APIs / Resource | Guide |
| :--- | :--- | :--- | :--- |
| `Assignment_6_1` | POSIX Shared Memory IPC (`"/myshm"`) | `shm_open()`, `ftruncate()`, `mmap()`, `shm_unlink()` | [Reader](Assignment_6_1_Reader/README.md) · [Writer](Assignment_6_1_Writer/README.md) |
| `Assignment_6_2` | Interrupt Service Thread (IST) pulse simulation | `ChannelCreate()`, `ConnectAttach()`, `SIGEV_PULSE_INIT()`, `timer_create()` | [`Assignment_6_2/README.md`](Assignment_6_2/README.md) |
| `Assignment_7_1` | Periodic timer via QNX pulses | `SIGEV_PULSE_INIT()`, `MsgReceivePulse()` | [`Assignment_7_1/README.md`](Assignment_7_1/README.md) |
| `Assignment_7_2` | Periodic timer via `SIGALRM` signal | `SIGEV_SIGNAL`, `signal()`, `pause()` | [`Assignment_7_2/README.md`](Assignment_7_2/README.md) |
| `Assignment_7_3` | Read/set system real-time clock | `clock_gettime()`, `clock_settime()` | [`Assignment_7_3/README.md`](Assignment_7_3/README.md) |
| `Assignment_8_1` | Character device resource manager (`/dev/mydevice`) | `dispatch_create()`, `resmgr_attach()`, `dispatch_handler()` | [`Assignment_8_1/README.md`](Assignment_8_1/README.md) |
| `Assignment_8_2` | Resource manager with custom `io_read()` (`/dev/myread`) | `iofunc_read_verify()`, `SETIOV()`, `_IO_SET_READ_NBYTES()` | [`Assignment_8_2/README.md`](Assignment_8_2/README.md) |

### Capstone Project: `QNX_Sensor_Aggregator`
- **Directory:** [`QNX_Sensor_Aggregator/`](QNX_Sensor_Aggregator/README.md)
- **Executables:** `sensor_server`, `sensor_client`, `test_sensor`, `test_processor`, `test_protocol`
- **Overview:** Full industrial multi-sensor aggregation system featuring:
  - QNX Native IPC (`name_attach()`, `name_open()` with 10-second `CLOCK_MONOTONIC` connection timeout)
  - Multi-part scatter-gather IOV transfers (`>= 65,536` bytes via `MsgSendv()`, `MsgReceivev()`, `MsgReadv()`, `MsgReplyv()`) with CRC-32 validation
  - Persistent 4-worker POSIX thread pool + completion aggregator (`pthread_mutex_t`, `pthread_cond_t`)
  - Statistical aggregation (Avg, Min, Max), boundary-exact Moving Average filter, configurable Anomaly Detection, and nanosecond timing telemetry
  - Genuine asynchronous completion notifications using QNX 8.0 secure registered pulse events (`MsgRegisterEvent()`, `MsgVerifyEvent()`, `MsgDeliverEvent()`, `MsgReceivePulse()`)
  - Full documentation and 29-section ECE report in [`QNX_Sensor_Aggregator/docs/PROJECT_REPORT.md`](QNX_Sensor_Aggregator/docs/PROJECT_REPORT.md)
  - Assignment-style Word document: [`Docs/QNX_Sensor_Aggregator_Assignment.docx`](Docs/QNX_Sensor_Aggregator_Assignment.docx)
  - Complete 29-section Word Project Report: [`Docs/QNX_Sensor_Aggregator_Project_Report.docx`](Docs/QNX_Sensor_Aggregator_Project_Report.docx)

---

## Building & Running

### Build from Windows Command Line (QNX SDP 8.0)
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd <ProjectDirectory>
make all
```
Clean build artifacts:
```bat
make clean
```

### Run on QNX VMware Target (Single Terminal Example)
For client-server or resource-manager pairs when working inside a single VMware console:
```sh
./<ServerBinary> &
./<ClientBinary>
```
*(Or open two SSH windows from Windows via `ssh -m hmac-sha2-256 qnxuser@192.168.177.131` with default `mkqnximage` password `qnxuser`.)*

### Using QNX Momentics IDE (8.0.3)
1. Open `C:\Users\Barath\ide-8.0.3-workspace` in QNX Momentics IDE.
2. Build the desired project (for `QNX_Sensor_Aggregator`, import it via **File → Import → Existing Projects into Workspace**).
3. Run/debug against your QNX `x86_64` VMware target (`vm1` / `vm2` via `qconn` port `8000`).
