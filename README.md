# PeripheralLink-Contract (`v0.1.1`)

**Canonical freestanding C11 binary wire contract (`PLK1`, wire major version `1`)** shared by [`PeripheralLink`](https://github.com/mkduncan/PeripheralLink) (user-mode SDK) and [`PeripheralLink-Virtualization`](https://github.com/mkduncan/PeripheralLink-Virtualization) (virtual device driver cores).

> **Status:** Pre-1.0 preview (`v0.1.1`). **License:** [MIT License](LICENSE) (`SPDX: MIT`, Copyright (c) 2026 Michael Duncan).

---

## Overview

- **Problem:** User-mode connectivity tooling and virtual device backends drift when each maintains separate copies of wire structs or IOCTL definitions.
- **Implemented Today:** Freestanding C11 (`<stdint.h>`, `<stddef.h>`, `<stdbool.h>` only) with explicit little-endian serialization, IEEE 802.3 header CRC-32 validation (`pl_crc32_ieee`), checked overflow arithmetic, bounded lengths (`PL_CONTRACT_MAX_PAYLOAD = 1 MiB`), namespaced family/operation codes, `HELLO` capability/version negotiation, bounded UTF-8 string validation, and conformance unit tests (`tests/test_contract.c`) plus an optional local libFuzzer target (`tests/fuzz_contract.c`).
- **Platforms & Current Verification:** Verified via GitHub Actions CI (`ubuntu-24.04`, `windows-2025`, `macos-15`) and local host runs as a freestanding C99/C11 static library on Linux `x86_64` (GCC & Clang `-ffreestanding -Werror -Wconversion` C99/C11 + Clang ASan/fatal UBSan + 60-second push / 10-minute scheduled `libFuzzer` round-trip equality campaigns over the frame and all 13 codecs), Windows `x64` & `x86` (MSVC CTest), and macOS 15 `arm64` (AppleClang freestanding C11 `-Wconversion` + CTest). See [`docs/VERIFICATION.md`](docs/VERIFICATION.md) for every recorded CI run URL.
- **Not Yet Verified / Unsupported / Open:**
  - **Windows WDK & Linux Kbuild:** Standalone WDK compilation of `src/pl_contract_wire.c` (`/kernel /W4 /WX`) is verified in [`PeripheralLink-Virtualization`](https://github.com/mkduncan/PeripheralLink-Virtualization) CI; Linux `-nostdinc` Kbuild builds remain unimplemented (no kernel header shim exists yet).
  - **Payload Completeness:** Operations without dedicated C11 codecs (`PL_OP_DEVICE_LIST`, `PL_OP_QUERY_CAPS`, and the Parallel, Bluetooth, and Wi-Fi families) are explicitly marked as *reserved / not yet implemented* in `spec/contract-spec.md`.
  - **Other Targets:** Non-CI architectures (`ARM64` Windows/Linux, `RISC-V`) are not recorded.
  - **Out of Scope:** Never allocates heap memory, never transfers pointers or native OS handles across privilege boundaries, and never relies on compiler struct packing.

---

## Build & Local Verification (Hardware-Free, Standard User)

```powershell
cmake -S . -B build/msvc-x64 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/msvc-x64 -j 4
ctest --test-dir build/msvc-x64 --output-on-failure
```

```bash
# Freestanding C11 strict compile check (Linux GCC / Clang)
gcc -std=c11 -ffreestanding -O2 -Wall -Wextra -Wpedantic -Werror -Wconversion \
    -Iinclude -c src/pl_contract_wire.c -o /tmp/pl_contract_wire.o
```

- Normative wire specification: [`spec/contract-spec.md`](spec/contract-spec.md)
- Recorded CI and local verification runs: [`docs/VERIFICATION.md`](docs/VERIFICATION.md)

---

## Authorship Disclosure

Designed and maintained by Michael Duncan (`mkduncan`) with AI engineering assistance for specification drafting, C11 codec implementation, and test tooling. All verification claims are backed strictly by reproducible CI and local runs recorded in [`docs/VERIFICATION.md`](docs/VERIFICATION.md).
