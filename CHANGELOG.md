# Changelog

All notable changes to `PeripheralLink-Contract` are documented in this file.

## [0.1.0] - 2026-12-07

Initial pre-1.0 engineering preview (MIT License, copyright Michael Duncan).

### Added
- Freestanding C99/C11 binary wire contract (`PLK1`, wire major version `1`) with explicit little-endian serialization, IEEE 802.3 header CRC-32, checked overflow arithmetic, vendor IOCTL device type `0x8022`, symmetric HELLO payload bounds, and strict UTF-8 bounded string validation.
- Deterministic conformance test suite (`tests/test_contract.c`) and optional Clang libFuzzer target (`tests/fuzz_contract.c`).
- Recorded local verification ledger in `docs/VERIFICATION.md`.
