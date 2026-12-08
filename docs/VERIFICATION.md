# Verification Ledger — `PeripheralLink-Contract` (`v0.1.0`)

Every build and test run cited for `PeripheralLink-Contract` is recorded below from clean, committed trees. Local runs replace cloud CI workflows.

**Host Machine:** Windows 10 Pro x64 (`Intel Core i5-1135G7`, 4C/8T) + WSL2 Ubuntu 26.04 LTS (`Linux 6.18.58.1-microsoft-standard-WSL2 x86_64`). All timings are host-specific and provisional.

---

## 1. Recorded Clean-Tree Verification Runs (`2026-12-07`, Commit `482c7a5`)

| Run | Commit | Command | Toolchain & Version | Machine / Env | Date | Duration | Counts (Pass / Fail / Skip) | Fidelity Established | Log Path (local, gitignored) |
|---|---|---|---|---|---|---|---|---|---|
| **MSVC x64 Release Build + CTest** | `482c7a5` | `cmake -S . -B build/msvc-x64 -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build/msvc-x64 -j 4 && ctest --test-dir build/msvc-x64 --output-on-failure` | MSVC `19.51.36263` x64 (`/W4 /WX /permissive-`), CMake `4.4.4`, Ninja `1.13.2` | Windows 10 Pro x64 (`i5-1135G7`) | 2026-12-07 | 3.13 s (CTest `0.15 s`) | **1 / 0 / 0** (`contract_conformance`) | **Contract unit / wire codec** | `build/msvc-x64/final_verify.log` |
| **Clang 23 Freestanding C11 + ASan/UBSan** | `482c7a5` | `clang -std=c11 -ffreestanding -O2 -Wall -Wextra -Wpedantic -Werror -Wconversion -Iinclude -c src/pl_contract_wire.c` + CMake Clang ASan/UBSan build & `ctest --test-dir build/clang-asan-ubsan --output-on-failure` | Clang `23.1.6` x64 (ASan + UBSan; LSan unavailable on Windows Clang) | Windows 10 Pro x64 (`i5-1135G7`) | 2026-12-07 | 8.20 s (CTest `0.18 s`) | **1 / 0 / 0** (0 freestanding warnings, 0 ASan/UBSan errors) | **Freestanding C11 + sanitizer wire validation** | `build/clang-asan-ubsan/final_verify.log` |
| **Linux GCC 15.2 Freestanding C11 + Conformance** | `482c7a5` | `gcc -std=c11 -ffreestanding -O2 -Wall -Wextra -Wpedantic -Werror -Wconversion -Iinclude -c src/pl_contract_wire.c` + `test_contract` (via `verify_linux_full.sh`) | GCC `15.2.0` (`Ubuntu 15.2.0-16ubuntu1`) | WSL2 Ubuntu 26.04 (`Linux 6.18.58.1-microsoft-standard-WSL2 x86_64`) | 2026-12-07 | Included in Linux batch | **PASS** (0 warnings, all vectors verified) | **Freestanding C11 Linux wire validation** | `../PeripheralLink/build/verify-wsl-linux-final.log` |
| **Full-History Hygiene & Process-Language Scan** | Final `v0.1.0` | `python ../PeripheralLink/scripts/hygiene_scan.py --check-process-language --denylist <external-denylist> --allowed-vid 1209 .` | Python 3 | Windows 10 Pro x64 | 2026-12-07 | < 1 s | **PASS (0 findings)** across tree & git history | **Publication hygiene** | Recorded below |

---

## 2. Conformance Defect Reproduction & Revert Proofs (Scratch Worktrees)

Each conformance fix was verified by reverting only the production code change in an isolated detached scratch worktree while keeping the new guarding test:

| Commit | Change Verified | Guarding Test | Revert Failure Proof |
|---|---|---|---|
| `97307fc` | Unconditional Windows IOCTL macro definitions (`IOCTL_PL_TRANSACT`, `IOCTL_PL_POLL_EVENT`, `IOCTL_PL_CANCEL_ALL`) independent of header include order, with `_Static_assert` cross-check when `CTL_CODE` is present | `test_ioctl_codes_unconditional()` in `tests/test_contract.c` | Reverting `include/pl_contract/pl_contract_ioctl.h` failed compilation (`exit=2`, `error C2065: 'IOCTL_PL_TRANSACT': undeclared identifier`) |
| `482c7a5` | Missing wire payload codecs (`PlPingPayload`, `PlDeviceCreateReq`, `PlDeviceRemoveReq`, `PlNetLinkStatePayload`, `PlUsbDetachPayload`, `PlUsbStallPayload`), encoder `version_major` check, RFC 3629 Table 3-7 UTF-8 test vectors, golden 64-byte header test, and `-fsanitize=fuzzer-no-link` library instrumentation | `tests/test_contract.c` (extended payload round-trips, invalid-major rejection, UTF-8 Table 3-7, golden header) | Reverting `include/pl_contract/pl_contract_wire.h` and `src/pl_contract_wire.c` failed compilation/test (`exit=2`) |

---

## 3. Blocked & Open Runs (Explicit)

| Target / Run | Status | Reason Blocked / Open |
|---|---|---|
| **Windows WDK Kernel/UMDF Compilation** | **Blocked** | Windows Driver Kit (WDK 10.0.26100) is absent on this host. |
| **Linux Kernel Module (Kbuild `-nostdinc`) Compilation** | **Blocked / Not Implemented** | No Kbuild file or `<linux/types.h>` kernel header shim exists yet. |
| **macOS Compilation** | **Blocked** | No macOS host available. |
| **Sustained Coverage-Guided LibFuzzer Campaign (`fuzz_contract`)** | **Open** | `-fsanitize=fuzzer-no-link` instrumentation is wired under `PL_CONTRACT_BUILD_FUZZ=ON`; a sustained corpus-tracked fuzz run remains to be scheduled. |
