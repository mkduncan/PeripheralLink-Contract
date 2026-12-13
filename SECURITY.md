# Security Policy

## Supported Versions

| Version | Supported |
|---|---|
| `0.1.x` | Pre-1.0 preview (best-effort fixes) |

## Scope & Safety Invariants (`PeripheralLink-Contract`)

This repository contains only the freestanding C11 binary wire contract (`PLK1`) headers, codecs, conformance vectors, and optional local libFuzzer harness:

- **Zero heap allocation, zero pointers/handles on wire:** All framing encoders and decoders operate on caller-supplied bounded buffers with explicit little-endian serialization and checked overflow arithmetic.
- **Strict frame validation:** Every decoded frame verifies magic (`PLK1`), wire major version, fixed 64-byte header size, reserved flags, IEEE 802.3 CRC-32 checksum, `PL_CONTRACT_MAX_PAYLOAD` ceiling (`1 MiB`), and strict UTF-8 bounded string rules.
- **Fuzzing harness:** `tests/fuzz_contract.c` enforces byte-for-byte decode-then-encode round-trip equality across frames and all 13 implemented codecs plus bounded UTF-8 checks under `PL_CONTRACT_BUILD_FUZZ=ON` (Clang `libFuzzer` + ASan + fatal UBSan `-fno-sanitize-recover=all`), running for 60 seconds on every CI push (`ci.yml`) and 10 minutes via the scheduled campaign workflow (`fuzz.yml`).

## Reporting a Vulnerability

Please **do not** open a public GitHub issue for security vulnerabilities. Use GitHub **Private Vulnerability Reporting** (Security tab -> *Report a vulnerability*) with a minimal reproduction byte vector and affected commit.
