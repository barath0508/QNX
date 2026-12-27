# Assignment 1 — Hello World on QNX Neutrino RTOS

## Concept
Introduces cross-compilation and target deployment in **QNX Neutrino RTOS 8.0** using **QNX Momentics IDE (8.0.3)** and the `qcc -Vgcc_ntox86_64` compiler toolchain. A program is compiled on Windows 11 for the `x86_64` target architecture and executed inside a QNX VMware virtual machine.

## Program
- **Source:** [`src/Assignment_1.c`](src/Assignment_1.c)
- **Makefile Artifact:** `Assignment_1` (`build/x86_64-debug/Assignment_1`)
- **How it works:**
  - `main()` prints `"Hello World!!"` via `printf()` and exits with status `0`.

## Build & Execution

### Build (QNX SDP 8.0 CLI on Windows)
```bat
call C:\Users\Barath\qnx800\qnxsdp-env.bat
cd Assignment_1
make all
```

### Run on QNX VMware Target
```sh
./build/x86_64-debug/Assignment_1
```
*(Or right-click `Assignment_1` in Momentics IDE → **Run As → QNX C/C++ Application** targeting `vm1`/`vm2`.)*

### Output Behavior
```text
Hello World!!
```
