# Changelog

All notable changes to `PeripheralLink-Contract` are documented in this file.

## [Unreleased]

Wire headers (`include/pl_contract/`) are unchanged since `v0.1.1` (`8bb7423`); no new release is cut.

### Changed
- Corrected `[0.1.0]` date in `CHANGELOG.md` from `2026-12-07` to its UTC release publication date (`2026-12-09`).
- Recorded `main` CI run `49089507353`, first `schedule`-event `fuzz.yml` run `49151447999` (2026-12-13, `391,800,750` runs, `0` findings), PR #6 merge `main` CI run `50215476075` (`7133b67`), and branch disposition entries in `docs/VERIFICATION.md`.

## [0.1.1] - 2026-12-10

Pre-1.0 hardening, fatal UBSan, round-trip fuzzing, and workflow-built release packaging.

### Changed / Added
- Enabled fatal UBSan (`-fno-sanitize-recover=all`, `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`) in CI and fuzz builds, and added `-Wconversion` to Clang freestanding and macOS checks plus CTest execution on macOS 15.
- Tightened canonical validation in `pl_net_link_state_decode`, `pl_usb_detach_decode`, and `pl_usb_stall_decode` so every decoded struct encodes back identically.
- Added byte-for-byte decode-then-encode round-trip equality assertions to `tests/fuzz_contract.c`, extended push fuzzing to 60 seconds, and added weekly 10-minute `fuzz.yml`.
- Updated `tests/test_contract.c` version printout to report `0.1.1 conformance passed (wire PLK1 v1.0, ...)` instead of `v1.0 conformance passed`.
- Added automated `release.yml` packaging (`linux-x64`, `windows-x64`, `macos-arm64`), `siblings.lock`, build-derived CycloneDX 1.5 SBOM / `SHA256SUMS.txt` generation, and SLSA build-provenance attestations.

## [0.1.0] - 2026-12-09

Initial pre-1.0 engineering preview (MIT License, copyright Michael Duncan).

### Added
- Freestanding C11 binary wire contract (`PLK1`, wire major version `1`) with explicit little-endian serialization, IEEE 802.3 header CRC-32, checked overflow arithmetic, vendor IOCTL device type `0x8022`, symmetric HELLO payload bounds, and strict UTF-8 bounded string validation.
- Deterministic conformance test suite (`tests/test_contract.c`) and optional Clang libFuzzer target (`tests/fuzz_contract.c`).
- Recorded local verification ledger in `docs/VERIFICATION.md`.
