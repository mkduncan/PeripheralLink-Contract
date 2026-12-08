# Verification Ledger — `PeripheralLink-Contract` (`v0.1.0`)

Every build and test run cited for `PeripheralLink-Contract` is recorded below from clean, committed trees. Local runs replace cloud CI workflows.

**Host Machine:** Windows 10 Pro x64 (`Intel Core i5-1135G7`, 4C/8T) + WSL2 Ubuntu 26.04 LTS (`Linux 6.18.58.1-microsoft-standard-WSL2 x86_64`).

---

## 1. Recorded Clean-Tree Verification Runs (`2026-12-07`)

| Run | Tree State | Command | Toolchain & Version | Machine / Env | Date | Duration | Counts (Pass / Fail / Skip) | Fidelity Established | Log Path (local, gitignored) |
|---|---|---|---|---|---|---|---|---|---|
| **MSVC x64 Release Build + CTest** | Clean committed tree (`prepare-publication` pre-rebuild) | `cmake -S . -B build/msvc-x64 -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build/msvc-x64 -j 4 && ctest --test-dir build/msvc-x64 --output-on-failure -j 2` | MSVC `19.51.36263` x64 (`/W4 /WX /permissive-`), CMake `4.4.4`, Ninja `1.13.2` | Windows 10 Pro x64 (`i5-1135G7`) | 2026-12-07 | CTest `0.04 s` | **1 / 0 / 0** (`contract_conformance`) | **Contract unit / wire codec** | `../PeripheralLink/build/verify-msvc-x64.log` |
| **Clang 23 Freestanding C11 + ASan/UBSan** | Same clean tree | `clang -std=c11 -ffreestanding -O2 -Wall -Wextra -Wpedantic -Werror -Wconversion -Iinclude -c src/pl_contract_wire.c -o build/pl_contract_wire_clang.o` + `clang -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Wpedantic -Werror -Iinclude -Ivectors src/pl_contract_wire.c tests/test_contract.c -o build/test_contract_asan.exe && build/test_contract_asan.exe` | Clang `23.1.6` x64 (ASan + UBSan; LSan unavailable on Windows Clang) | Windows 10 Pro x64 (`i5-1135G7`) | 2026-12-07 | ~3 s | **PASS (0 warnings, 0 ASan/UBSan errors)** | **Freestanding C11 + sanitizer wire validation** | `../PeripheralLink/build/verify-clang-asan.log` |
| **Linux GCC 15.2 Freestanding C11 + Conformance** | Same clean tree | `gcc -std=c11 -ffreestanding -O2 -Wall -Wextra -Wpedantic -Werror -Wconversion -Iinclude -c src/pl_contract_wire.c` + `test_contract` (via `verify_linux_full.sh` & `verify_linux_v3.sh`) | GCC `15.2.0` (`Ubuntu 15.2.0-16ubuntu1`) | WSL2 Ubuntu 26.04 (`Linux 6.18.58.1-microsoft-standard-WSL2 x86_64`) | 2026-12-07 | < 2 s | **PASS (0 warnings)** | **Freestanding C11 Linux wire validation** | `../PeripheralLink/build/verify-wsl-linux.log` |
| **Hygiene & Process-Language Scan** | Same clean tree | `python ../PeripheralLink/scripts/hygiene_scan.py --no-history --check-process-language --denylist <external-denylist> --allowed-vid 1209 .` | Python 3 | Windows 10 Pro x64 | 2026-12-07 | < 1 s | **PASS (0 findings)** | **Publication hygiene** | Console verified |

---

## 2. Blocked & Unverified Runs (Explicit)

| Target / Run | Status | Reason Blocked / Open |
|---|---|---|
| **Windows WDK Kernel/UMDF Compilation (`IOCTL_PL_*` in WDF drivers)** | **Blocked** | Windows Driver Kit (WDK) is absent on this host. (Also note: `IOCTL_PL_*` `#ifdef CTL_CODE` guard & missing payload codecs are tracked for Phase 4 conformance work.) |
| **Linux Kernel Module (Kbuild `-nostdinc`) Compilation** | **Blocked / Not Implemented** | No Kbuild file or `<linux/types.h>` kernel header shim exists yet. |
| **macOS Compilation** | **Blocked** | No macOS host available. |
| **Coverage-Guided LibFuzzer Run (`fuzz_contract`)** | **Open / Pending** | Requires `-fsanitize=fuzzer-no-link` on `peripherallink_contract` and a tracked corpus run. |
