# Verification Ledger — `PeripheralLink-Contract`

Every CI and local verification run cited for `PeripheralLink-Contract` is recorded below from clean, committed trees using standard free GitHub-hosted runners.

---

## 1. Recorded GitHub Actions CI, Fuzz & Release Runs

| Workflow | Branch / Tag | Date | Commit | Run URL | Jobs Passed / Total | Key Counts & Fidelity |
|---|---|---|---|---|---|---|
| **CI (`ci.yml`)** | `main` (`v0.1.0`) | 2026-12-08 | `4f1389f` | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/48190288115 | **4 / 4** | GCC `-ffreestanding -Werror -Wconversion` C99/C11, Clang C99/C11, ASan+UBSan, `fuzz_contract` 25,000-run smoke (0 crashes), Win x64/x86 CTest `1/1`, macOS 15 freestanding + direct binary `1/1` |
| **CI (`ci.yml`)** | `main` (`v0.1.1` code) | 2026-12-10 | `388cc5f` | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/48478303557 | **4 / 4** | GCC/Clang `-Wconversion` C99/C11, ASan + fatal UBSan, 60s round-trip `fuzz_contract` (`35,139,172` runs in `61 s`, 0 crashes/UBSan), Win2025 x64/x86 CTest `1/1`, macOS 15 CTest `1/1` |
| **Scheduled Fuzz (`fuzz.yml`, manual dispatch)** | `main` (`v0.1.1` code, `workflow_dispatch`) | 2026-12-10 | `388cc5f` | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/48478304234 | **1 / 1** | 10-minute decode-then-encode round-trip `fuzz_contract` + ASan + fatal UBSan (`281,998,832` runs in `601 s`, 0 crashes/UBSan; `schedule` cron has not yet fired) |
| **CI (`ci.yml`)** | `main` (`v0.1.1`) | 2026-12-10 | `8bb7423` | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/48480306652 | **4 / 4** | Exact-commit green CI gate before `v0.1.1` tag (`1/1` CTest x4, 60s round-trip fuzz + fatal UBSan) |
| **Release (`release.yml`)** | Tag `v0.1.1` (`8bb7423`) | 2026-12-10 | `8bb7423` | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/48480499408 | **4 / 4** | Workflow-built `linux-x64`, `windows-x64`, `macos-arm64` archives + build-derived CycloneDX 1.5 SBOM + `SHA256SUMS.txt` (all 5 hashed assets verified equal to GitHub asset digests) + SLSA build-provenance attestations (`v0.1.1` pre-release) |
| **`main` CI (`ci.yml`, PR #4 Merge)** | `main` | 2026-12-11 | `c1608a7` | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/48730680819 | **4 / 4** | Merge commit after recording `v0.1.1` release asset digests (`1/1` CTest x4, freestanding C99/C11, 60s ASan+fatal UBSan round-trip fuzz) |
| **`main` CI (`ci.yml`, PR #5 Merge)** | `main` | 2026-12-13 | `186f361` | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/49089507353 | **4 / 4** | Merge commit after scheduled-fuzz wording update (`1/1` CTest x4, freestanding C99/C11, 60s ASan+fatal UBSan round-trip fuzz) |
| **Scheduled Fuzz (`fuzz.yml`, `schedule`)** | `main` (`schedule`) | 2026-12-13 | `186f361` | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/49151447999 | **1 / 1** | First `schedule`-event 10-minute round-trip `fuzz_contract` + ASan + fatal UBSan (`391,800,750` runs in `601 s`, `0` crashes/ASan/UBSan findings) |
| **`main` CI (`ci.yml`, PR #6 Merge)** | `main` | 2026-12-18 | `7133b67` | https://github.com/mkduncan/PeripheralLink-Contract/actions/runs/50215476075 | **4 / 4** | Merge commit after recording `49089507353`, `49151447999`, and branch disposition (`1/1` CTest x4, freestanding C99/C11, 60s ASan+fatal UBSan round-trip fuzz); wire headers unchanged from `v0.1.1` |

### Verified Release Asset Digests (`v0.1.1`)

| Asset | SHA-256 (`SHA256SUMS.txt` & GitHub Release Digest) |
|---|---|
| `NOTICE.txt` | `1dd3511f0e507873621811bfbc4ddc4a628f9badb4b0faa60616cbf1d692b80d` |
| `peripherallink-contract-v0.1.1-linux-x64.tar.gz` | `1e1baffbbc43d0cae8ab4c99251aa90cc1335fe9113dd31c2fe3875aede22dce` |
| `peripherallink-contract-v0.1.1-macos-arm64.tar.gz` | `f25d4428adec5fb835433dc62d3a1c2f2001b0b5d7dbc8c5e1e906eb1fa419ef` |
| `peripherallink-contract-v0.1.1-windows-x64.zip` | `b99c2bf79df76939adb5393b7aefb222061368d335222990a3702453bdf5041c` |
| `sbom-contract.cdx.json` | `f241065ed5c9178e04282c9763c78dc31f11f3d2fbadab47f047b55c6b4524de` |
| `SHA256SUMS.txt` *(GitHub asset digest)* | `cd49c45fe593860bb44054a4844188be3e3c8710486b67dc7c36310a5eea1aad` |

---

## 2. Recorded Local Runs & Revert Proofs

| Date | Commit | Environment / Toolchain | Command / Check | Outcome & Fidelity |
|---|---|---|---|---|
| 2026-12-07 | `482c7a5` | Windows 10 x64 (`MSVC 19.51`, `Clang 23.1.6`) + WSL2 Ubuntu (`GCC 15.2`) | `cmake --build` + `ctest`; freestanding `-ffreestanding -Werror -Wconversion` (GCC & Clang); Clang ASan+UBSan (`1/1`) | **PASS (`1 / 0 / 0`)**, 0 warnings, 0 ASan/UBSan errors (LSan unavailable on Windows Clang) |
| 2026-12-10 | `work/v0.1.1` (pre-push) | Windows 10 x64 (`MSVC 19.52.37029.0`) | `cmake -S . -B build/msvc-x64 -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build/msvc-x64 -j 4 && ctest --test-dir build/msvc-x64 --output-on-failure` | **PASS (`1 / 0 / 0`)** (`PeripheralLink-Contract 0.1.1 conformance passed (wire PLK1 v1.0, all vectors verified).`) |
| 2026-12-10 | Detached `4f1389f` + new `tests/test_contract.c` | Windows 10 x64 (`MSVC 19.52.37029.0`) | Scratch-worktree revert proof reverting canonical decode bounds (`pl_net_link_state_decode`, `pl_usb_detach_decode`, `pl_usb_stall_decode`) | **FAILED as expected (`exit=8`, 4 assertions failed)** proving the guarding tests catch non-canonical wire inputs |
| 2026-12-07 | `97307fc` | Detached scratch worktree | Revert proof for unconditional IOCTL macro definitions (`include/pl_contract/pl_contract_ioctl.h`) | **FAILED compilation as expected (`exit=2`)** |
| 2026-12-07 | `482c7a5` | Detached scratch worktree | Revert proof for extended payload codecs, `version_major` encoder check, UTF-8 Table 3-7 vectors, golden header | **FAILED compile/test as expected (`exit=2`)** |

---

## 3. Blocked & Unverified Scope

| Target / Run | Status | Reason Blocked / Open |
|---|---|---|
| **Windows WDK Standalone Object Check** | **Verified in Sibling CI** | Standalone `src/pl_contract_wire.c` compilation (`/kernel /TC /std:c11 /W4 /WX`) is verified under NuGet WDK in `PeripheralLink-Virtualization` CI; no `.sys` driver is built in this repository. |
| **Linux Kernel Module (`Kbuild -nostdinc`) Compilation** | **Blocked / Not Implemented** | No `Kbuild` target or `<linux/types.h>` kernel header shim exists yet. |
| **Additional Targets (`ARM64` Windows/Linux, `RISC-V`)** | **Unrun** | Not present on current CI runners (`ubuntu-24.04` x64, `windows-2025` x64/x86, `macos-15` arm64). |

---

## 4. Branch Disposition

| Branch | Head Commit | Pull Request | Disposition |
|---|---|---|---|
| `work/v0.1.1` | `7fbad4d` | PR #1 (merged 2026-12-10) | Deleted remote branch on 2026-12-17 (0 commits ahead of `main`; all changes already merged). |
| `work/v0.1.1-ledger` | `f3468b4` | PR #2 (merged 2026-12-10) | Merged and deleted. |
| `work/v0.1.1-release-ledger` | `d56d29c` | PR #3 (merged 2026-12-10) | Merged and deleted. |
| `work/item1-open-findings` | `986cd12` | PR #4 (merged 2026-12-11) | Merged and deleted. |
| `work/item1-scheduled-fuzz-text` | `60cd093` | PR #5 (merged 2026-12-13) | Merged and deleted. |
| `work/record-fuzz-and-main-runs` | `439c83d` | PR #6 (merged 2026-12-18 into `main` at `7133b67`) | Merged and deleted; `main` CI `50215476075` passed `4/4`. |
