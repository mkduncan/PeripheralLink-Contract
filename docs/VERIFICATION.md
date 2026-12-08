# Verification Ledger — `PeripheralLink-Contract` (`v0.1.0`)

Every build and test run cited for `PeripheralLink-Contract` is recorded below from clean, committed trees. On `2026-12-08`, GitHub Actions was re-enabled on `mkduncan/PeripheralLink-Contract` (`gh api repos/mkduncan/PeripheralLink-Contract/actions/permissions` -> `"enabled": true`) on standard free GitHub-hosted runners only.

**Host Machine:** Windows 10 Pro x64 (`Intel Core i5-1135G7`, 4C/8T) + WSL2 Ubuntu 26.04 LTS (`Linux 6.18.58.1-microsoft-standard-WSL2 x86_64`). All timings are host-specific and provisional.

---

## 1. Recorded GitHub Actions CI Runs (`2026-12-08`, Standard Free Hosted Runners)

| Run | Branch / Commit | Workflow / Jobs | Toolchain & Runners | Date | Counts (Pass / Fail / Skip) | Fidelity Established | CI Run URL |
|---|---|---|---|---|---|---|---|
| **Baseline CI (`ci.yml`)** | `ci/baseline` (`2529db0`; code identical to published `main` `e43d1a8`, workflow-only diff replacing retired `macos-14` -> `macos-15`) | 4 jobs: Linux GCC & Clang Freestanding C99/C11 + ASan/UBSan (`43 s`), Windows MSVC x64 (`25 s`), Windows MSVC x86 (`29 s`), macOS Clang Freestanding (`6 s`) | `ubuntu-24.04` (GCC + Clang), `windows-latest` (MSVC `19.52.37029` x64 & x86), `macos-15` (AppleClang) | 2026-12-08 | **4 / 0 / 0 jobs** (`contract_conformance` `1/1` on all 4 jobs; C99 & C11 freestanding `-Werror` PASS; Linux Clang ASan/UBSan PASS; macOS arm64 PASS) | **Freestanding C99/C11 + ASan/UBSan + cross-OS/arch unit validation** | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/48174948557 |
| **Spec & 13-Codec Fuzz CI (`ci.yml`)** | `ci/baseline` (`2160d68`: aligned `PlHelloPayload` 24-byte spec, marked reserved codecs, extended `fuzz_contract.c` to all 13 codecs, added CI libFuzzer smoke run) | 4 jobs: Linux GCC & Clang Freestanding C99/C11 + ASan/UBSan + `fuzz_contract` (`25,000` runs, 0 crashes), Windows MSVC x64 (`1/1`), Windows MSVC x86 (`1/1`), macOS Clang Freestanding (`1/1`) | `ubuntu-24.04` (GCC + Clang + libFuzzer), `windows-latest` (MSVC `19.52.37029` x64 & x86), `macos-15` (AppleClang) | 2026-12-08 | **4 / 0 / 0 jobs** (`contract_conformance` `1/1` on all 4 jobs; `fuzz_contract` `Done 25000 runs in 0 second(s)` under ASan+UBSan, 0 failures) | **Freestanding C99/C11 + ASan/UBSan + bounded libFuzzer smoke (all 13 codecs)** | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/48177245575 |

---

## 2. Recorded Local Clean-Tree Verification Runs (`2026-12-07`, Commit `482c7a5`)

| Run | Commit | Command | Toolchain & Version | Machine / Env | Date | Duration | Counts (Pass / Fail / Skip) | Fidelity Established | Log Path (local, gitignored) |
|---|---|---|---|---|---|---|---|---|---|
| **MSVC x64 Release Build + CTest** | `482c7a5` | `cmake -S . -B build/msvc-x64 -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build/msvc-x64 -j 4 && ctest --test-dir build/msvc-x64 --output-on-failure` | MSVC `19.51.36263` x64 (`/W4 /WX /permissive-`), CMake `4.4.4`, Ninja `1.13.2` | Windows 10 Pro x64 (`i5-1135G7`) | 2026-12-07 | 3.13 s (CTest `0.15 s`) | **1 / 0 / 0** (`contract_conformance`) | **Contract unit / wire codec** | `build/msvc-x64/final_verify.log` |
| **Clang 23 Freestanding C11 + ASan/UBSan** | `482c7a5` | `clang -std=c11 -ffreestanding -O2 -Wall -Wextra -Wpedantic -Werror -Wconversion -Iinclude -c src/pl_contract_wire.c` + CMake Clang ASan/UBSan build & `ctest --test-dir build/clang-asan-ubsan --output-on-failure` | Clang `23.1.6` x64 (ASan + UBSan; LSan unavailable on Windows Clang) | Windows 10 Pro x64 (`i5-1135G7`) | 2026-12-07 | 8.20 s (CTest `0.18 s`) | **1 / 0 / 0** (0 freestanding warnings, 0 ASan/UBSan errors) | **Freestanding C11 + sanitizer wire validation** | `build/clang-asan-ubsan/final_verify.log` |
| **Linux GCC 15.2 Freestanding C11 + Conformance** | `482c7a5` | `gcc -std=c11 -ffreestanding -O2 -Wall -Wextra -Wpedantic -Werror -Wconversion -Iinclude -c src/pl_contract_wire.c` + `test_contract` (via `verify_linux_full.sh`) | GCC `15.2.0` (`Ubuntu 15.2.0-16ubuntu1`) | WSL2 Ubuntu 26.04 (`Linux 6.18.58.1-microsoft-standard-WSL2 x86_64`) | 2026-12-07 | Included in Linux batch | **PASS** (0 warnings, all vectors verified) | **Freestanding C11 Linux wire validation** | `../PeripheralLink/build/verify-wsl-linux-final.log` |
| **Full-History Hygiene & Process-Language Scan** | `2160d68` (pre-push) | `python ../PeripheralLink/scripts/hygiene_scan.py --check-process-language --denylist <external-denylist> --allowed-vid 1209 .` | Python 3 | Windows 10 Pro x64 | 2026-12-08 | < 1 s | **PASS (0 findings)** across tree, full git history, commit messages & identities | **Publication hygiene** | `HYGIENE SCAN PASSED across 1 repo(s) (0 findings)` |

---

## 3. Conformance Defect Reproduction & Revert Proofs (Scratch Worktrees)

Each conformance fix was verified by reverting only the production code change in an isolated detached scratch worktree while keeping the new guarding test:

| Commit | Change Verified | Guarding Test | Revert Failure Proof |
|---|---|---|---|
| `97307fc` | Unconditional Windows IOCTL macro definitions (`IOCTL_PL_TRANSACT`, `IOCTL_PL_POLL_EVENT`, `IOCTL_PL_CANCEL_ALL`) independent of header include order, with `_Static_assert` cross-check when `CTL_CODE` is present | `test_ioctl_codes_unconditional()` in `tests/test_contract.c` | Reverting `include/pl_contract/pl_contract_ioctl.h` failed compilation (`exit=2`, `error C2065: 'IOCTL_PL_TRANSACT': undeclared identifier`) |
| `482c7a5` | Missing wire payload codecs (`PlPingPayload`, `PlDeviceCreateReq`, `PlDeviceRemoveReq`, `PlNetLinkStatePayload`, `PlUsbDetachPayload`, `PlUsbStallPayload`), encoder `version_major` check, RFC 3629 Table 3-7 UTF-8 test vectors, golden 64-byte header test, and `-fsanitize=fuzzer-no-link` library instrumentation | `tests/test_contract.c` (extended payload round-trips, invalid-major rejection, UTF-8 Table 3-7, golden header) | Reverting `include/pl_contract/pl_contract_wire.h` and `src/pl_contract_wire.c` failed compilation/test (`exit=2`) |

---

## 4. Blocked & Open Runs (Explicit)

| Target / Run | Status | Reason Blocked / Open |
|---|---|---|
| **Windows WDK Kernel/UMDF Compilation** | **Blocked** | Windows Driver Kit (WDK) is absent on host and dropped from `windows-2025` runner images. |
| **Linux Kernel Module (Kbuild `-nostdinc`) Compilation** | **Blocked / Not Implemented** | No Kbuild file or `<linux/types.h>` kernel header shim exists yet. |
| **Sustained Multi-Hour LibFuzzer Campaign (`fuzz_contract`)** | **Open (Smoke Verified)** | A bounded 25,000-run libFuzzer + ASan + UBSan smoke campaign over all 13 codecs passed in Linux CI (`48177245575`); multi-hour persistent corpus fuzzing remains open. |
