# PeripheralLink Shared User/Kernel Contract Specification (`v0.1.0`, Wire Major `1`)

**Package:** `PeripheralLink-Contract`  
**Canonical Header Prefix:** `pl_contract_*.h`  
**Language Subset:** Freestanding C11 (`<stdint.h>`, `<stddef.h>`, `<stdbool.h>` only; no hosted libc headers, no dynamic allocation, no reliance on compiler struct padding or host endianness).  
**Owner:** PeripheralLink Contract Maintainers.

---

## 1. Design Goals & Safety Invariants

1. **Single Canonical Source:** Both `PeripheralLink` and `PeripheralLink-Virtualization` consume this package via CMake `find_package(PeripheralLinkContract 0.1 CONFIG REQUIRED)` or sibling workspace override (`PL_CONTRACT_DIR`). Hand-synchronized header copies are forbidden.
2. **Untrusted Input Assumption:** Kernel drivers and user-mode services treat every incoming byte buffer as untrusted. All decoders verify buffer size, magic, version, length, offset bounds, alignment-independent little-endian serialization, and arithmetic overflow before reading any field.
3. **TOCTOU Immunity:** When crossing a user/kernel boundary, the entire wire frame is copied into kernel-owned or private scratch storage before validation (`METHOD_BUFFERED` on Windows WDF; `copy_from_user` / Generic Netlink message buffer on Linux). Direct pointers or native OS handles NEVER appear on the wire.
4. **Open Extensibility:** Operation codes are namespaced by 16-bit interface family identifier (`family_id`) + 16-bit per-family operation code (`op_code`). Capabilities are negotiated via explicit bitmasks and extension capability descriptors so new transport families can be added without breaking `v1` wire compatibility.

---

## 2. Wire Byte Order & Framing

All multi-byte integers on the wire are encoded in **explicit little-endian** byte order using explicit shift/mask serialization routines (`pl_le16_read/write`, `pl_le32_read/write`, `pl_le64_read/write`). Struct layout in memory is NEVER cast directly from/to wire bytes; explicit encode/decode functions convert between C11 value structs and wire byte arrays.

### 2.1 Common Frame Header (`PL_CONTRACT_HEADER_SIZE = 64` bytes)

| Offset | Size | Field | Type | Description |
|---:|---:|---|---|---|
| 0 | 4 | `magic` | `uint32_t` | Constant `0x504C4B31u` (`"PLK1"` as numeric constant; little-endian wire bytes `31 4B 4C 50`) |
| 4 | 2 | `version_major` | `uint16_t` | Protocol major version (`1`) |
| 6 | 2 | `version_minor` | `uint16_t` | Protocol minor version (`0`) |
| 8 | 2 | `header_size` | `uint16_t` | Must equal `64` (`PL_CONTRACT_HEADER_SIZE`) for wire major version `1` |
| 10 | 2 | `flags` | `uint16_t` | Bit 0: `RESPONSE`, Bit 1: `EVENT`, Bit 2: `CANCEL`, Bit 3: `TRUNCATED`, Bits 4–15 reserved (must be 0) |
| 12 | 2 | `family_id` | `uint16_t` | Interface family namespace (see Section 3) |
| 14 | 2 | `op_code` | `uint16_t` | Operation code within `family_id` |
| 16 | 8 | `request_id` | `uint64_t` | Caller-unique monotonic request identifier (0 for unsolicited events) |
| 24 | 8 | `session_id` | `uint64_t` | Active control-plane session identifier |
| 32 | 8 | `device_id` | `uint64_t` | Virtual device instance identifier (`0` for controller/bus-level ops) |
| 40 | 4 | `device_generation` | `uint32_t` | Monotonic generation counter incremented on surprise removal / re-enumeration / reset |
| 44 | 4 | `event_seq` | `uint32_t` | Monotonic event sequence number for ordered notifications |
| 48 | 4 | `deadline_ms` | `uint32_t` | Relative operation deadline in milliseconds (`0` = default bounded cap, max `PL_CONTRACT_MAX_DEADLINE_MS = 300000`) |
| 52 | 4 | `status` | `int32_t` | Signed status code (`0` = `PL_CSTATUS_OK`, negative = error; see Section 5) |
| 56 | 4 | `payload_length` | `uint32_t` | Byte length of payload immediately following header (`<= PL_CONTRACT_MAX_PAYLOAD = 1048576` = 1 MiB) |
| 60 | 4 | `header_crc32` | `uint32_t` | IEEE 802.3 CRC-32 of header bytes `[0..59]`, always computed via `pl_crc32_ieee` |

**Validation Rules (Mandatory):**
- `buf_len >= 64`
- `magic == PL_CONTRACT_MAGIC` (`0x504C4B31u`)
- `version_major == PL_CONTRACT_VERSION_MAJOR` (`1`)
- `header_size == 64`
- `(flags & ~PL_CFLAG_VALID_MASK) == 0`
- `payload_length <= PL_CONTRACT_MAX_PAYLOAD` (1 MiB)
- Overflow-safe check: `payload_length <= buf_len - header_size`
- `header_crc32 == pl_crc32_ieee(buf, 60)`

---

## 3. Namespaced Family IDs & Operation Codes

| `family_id` | Constant | Scope |
|---:|---|---|
| `0x0000` | `PL_FAMILY_CONTROL` | Negotiation, heartbeat, capability query, cancel, device create/destroy/list, fault trigger |
| `0x0001` | `PL_FAMILY_SERIAL` | Virtual UART / COM port data, line coding, modem signals, break, line errors, flush/drain |
| `0x0002` | `PL_FAMILY_USB` | Virtual USB host controller, attach/detach, descriptors, control/bulk/interrupt/iso URBs, stall, reset |
| `0x0003` | `PL_FAMILY_PARALLEL` | Virtual IEEE 1284 port, forward data, status/control lines, mode negotiation, busy/fault |
| `0x0004` | `PL_FAMILY_BLUETOOTH` | Virtual HCI/VHCI adapter, RFCOMM channel, LE advertisement, GATT database & ATT ops, pairing/bond state |
| `0x0005` | `PL_FAMILY_NETWORK` | Virtual NIC / TAP / veth / netns lifecycle, link state, packet I/O, impairment (netem) parameters |
| `0x0006` | `PL_FAMILY_WIFI` | Virtual radio/AP/station, scan results, association/auth state, RSSI/channel impairment |
| `0x8000`–`0xFFFE` | `PL_FAMILY_EXTENSION_MIN..MAX` | Open vendor/third-party extension namespace registered via capability negotiation |

### 3.1 Core Control Operations (`PL_FAMILY_CONTROL = 0x0000`)

| `op_code` | Name | Payload |
|---:|---|---|
| `0x0001` | `PL_OP_HELLO` | `PlHelloPayload` (`24` bytes, naturally aligned): `min_major` (`uint16_t`, offset `0`), `max_major` (`uint16_t`, offset `2`), `preferred_minor` (`uint16_t`, offset `4`), `reserved` (`uint16_t`, offset `6`, must be `0`), `max_payload_bytes` (`uint32_t`, offset `8`), `fidelity_level` (`uint32_t`, offset `12`, `1..4`), `capability_mask` (`uint64_t`, offset `16`) |
| `0x0002` | `PL_OP_PING` | `PlPingPayload` (`16` bytes): `client_timestamp_ns` (`uint64_t`), `server_timestamp_ns` (`uint64_t`) |
| `0x0003` | `PL_OP_CANCEL` | `PlCancelPayload` (`8` bytes): `target_request_id` (`uint64_t`) -> cancels matching in-flight request deterministically |
| `0x0004` | `PL_OP_DEVICE_CREATE` | `PlDeviceCreateReq` (`16`-byte fixed header + bounded UTF-8 `name`, `<= 128` bytes): `family_id`, `flags`, `name_len`, `config_len`, `reserved` (`0`) |
| `0x0005` | `PL_OP_DEVICE_REMOVE` | `PlDeviceRemoveReq` (`16` bytes): `device_id` (`uint64_t`), `flags` (`PL_DEVICE_REMOVE_FLAG_SURPRISE`), `reserved` (`0`) -> completes pending I/O with `PL_CSTATUS_DEVICE_REMOVED` |
| `0x0006` | `PL_OP_DEVICE_LIST` | *Reserved (wire op code assigned; payload codec not yet implemented in `v0.1.0`)* |
| `0x0007` | `PL_OP_QUERY_CAPS` | *Reserved (wire op code assigned; payload codec not yet implemented in `v0.1.0`)* |
| `0x0008` | `PL_OP_FAULT_INJECT` | `PlFaultInjectPayload` (`32` bytes): `fault_code`, `probability_ppm` (`0..1000000`), `duration_ms`, `flags`, `seed`, `activation_limit` |
| `0x0009` | `PL_OP_SESSION_CLOSE` | Empty payload; graceful teardown cancelling all requests owned by `session_id` |

### 3.2 Serial Operations (`PL_FAMILY_SERIAL = 0x0001`)
- `0x0001` `PL_SERIAL_OP_SET_LINE_CODING` / `0x0002` `PL_SERIAL_OP_GET_LINE_CODING` — **Implemented codec:** `PlSerialLineCoding` (`16` bytes: `baud_rate`, `data_bits`, `stop_bits`, `parity`, `flow_control`, `flags`, `reserved`)
- `0x0003` `PL_SERIAL_OP_SET_MODEM_LINES` / `0x0004` `PL_SERIAL_OP_GET_MODEM_LINES` — **Implemented codec:** `PlSerialModemLines` (`8` bytes: `lines_mask`, `error_mask`)
- `0x0005` `PL_SERIAL_OP_TX_DATA` / `0x0006` `PL_SERIAL_OP_RX_DATA` — Raw byte payload (length bounded by `PL_CONTRACT_MAX_PAYLOAD`)
- `0x0007` `PL_SERIAL_OP_INJECT_ERROR` / `0x0008` `PL_SERIAL_OP_DRAIN` / `0x0009` `PL_SERIAL_OP_PURGE` — *Reserved (wire op codes assigned; dedicated payload codecs not yet implemented in `v0.1.0`)*

### 3.3 USB Operations (`PL_FAMILY_USB = 0x0002`)
- `0x0001` `PL_USB_OP_ATTACH_DEVICE` — *Reserved (wire op code assigned; payload codec not yet implemented in `v0.1.0`)*
- `0x0002` `PL_USB_OP_DETACH_DEVICE` — **Implemented codec:** `PlUsbDetachPayload` (`8` bytes: `port_index`, `reserved[3]`, `flags` with `PL_USB_DETACH_FLAG_SURPRISE`)
- `0x0003` `PL_USB_OP_SUBMIT_URB` / `0x0004` `PL_USB_OP_COMPLETE_URB` — **Implemented codec:** `PlUsbUrbHeader` (`28` bytes: `endpoint_address`, `transfer_type`, `urb_flags`, `urb_status`, `transfer_length`, `actual_length`, `setup_packet[8]`, `reserved`) + optional data payload
- `0x0005` `PL_USB_OP_SET_STALL` / `0x0006` `PL_USB_OP_CLEAR_STALL` — **Implemented codec:** `PlUsbStallPayload` (`8` bytes: `endpoint_address`, `stalled`, `reserved`, `flags`)
- `0x0007` `PL_USB_OP_BUS_RESET` — *Reserved (wire op code assigned; payload codec not yet implemented in `v0.1.0`)*

### 3.4 Parallel Operations (`PL_FAMILY_PARALLEL = 0x0003`) — *Reserved / Codecs Not Yet Implemented in `v0.1.0`*
Wire operation codes are assigned in `pl_contract_defs.h`; dedicated C11 payload codecs are **not yet implemented**:
- `0x0001` `PL_PAR_OP_WRITE_FORWARD`
- `0x0002` `PL_PAR_OP_READ_REVERSE` (nibble/byte/ECP/EPP)
- `0x0003` `PL_PAR_OP_SET_STATUS_LINES` (`BUSY`, `ACK`, `PAPER_OUT`, `SELECT`, `FAULT`)
- `0x0004` `PL_PAR_OP_GET_CONTROL_LINES` (`STROBE`, `AUTOFD`, `INIT`, `SELECTIN`)
- `0x0005` `PL_PAR_OP_NEGOTIATE_MODE` (IEEE 1284 extensibility byte)

### 3.5 Bluetooth Operations (`PL_FAMILY_BLUETOOTH = 0x0004`) — *Reserved / Codecs Not Yet Implemented in `v0.1.0`*
Wire operation codes are assigned in `pl_contract_defs.h`; dedicated C11 payload codecs are **not yet implemented**:
- `0x0001` `PL_BT_OP_HCI_PACKET` (H4 packet type + bounded HCI payload)
- `0x0002` `PL_BT_OP_GATT_EVENT` (service/char UUID, op read/write/notify/indicate, security level, payload)
- `0x0003` `PL_BT_OP_PAIRING_STATE` (bonded, encrypted, authenticated, MITM, stale-bond fault)
- `0x0004` `PL_BT_OP_RFCOMM_DATA`

### 3.6 Network (`PL_FAMILY_NETWORK = 0x0005`) & Wi-Fi (`PL_FAMILY_WIFI = 0x0006`) Operations
- `0x0001` `PL_NET_OP_SET_LINK_STATE` — **Implemented codec:** `PlNetLinkStatePayload` (`12` bytes: `link_up`, `reserved[3]`, `mtu` `68..9000`, `speed_mbps`)
- `0x0002` `PL_NET_OP_SET_IMPAIRMENT` — **Implemented codec:** `PlNetImpairmentPayload` (`24` bytes: `loss_ppm`, `dup_ppm`, `reorder_ppm`, `delay_us`, `jitter_us`, `rate_kbps`)
- `0x0003` `PL_NET_OP_FRAME_TX` / `0x0004` `PL_NET_OP_FRAME_RX` — Raw bounded Ethernet frame payload (`<= PL_CONTRACT_MAX_ETH_FRAME = 9022` bytes)
- `PL_WIFI_OP_SET_SCAN_TABLE` (`0x0001`) / `PL_WIFI_OP_ASSOC_EVENT` (`0x0002`) / `PL_WIFI_OP_SET_RSSI` (`0x0003`) — *Reserved (wire op codes assigned; payload codecs not yet implemented in `v0.1.0`)*

---

## 4. Version & Capability Negotiation

1. Client sends `PL_OP_HELLO` with the 24-byte `PlHelloPayload` (`min_major=1`, `max_major=1`, `preferred_minor=0`, `reserved=0`, `max_payload_bytes`, `fidelity_level`, `capability_mask`).
2. Server validates major version intersection (`pl_contract_negotiate`). If incompatible, negotiation fails with `PL_CSTATUS_VERSION_MISMATCH` (`-8`) and the session closes cleanly.
3. Negotiated `effective_caps = client_caps & server_caps`; `effective_max_payload = min(client_max_payload, server_max_payload, PL_CONTRACT_MAX_PAYLOAD)`.

---

## 5. Canonical Status & Error Codes

| Code | Name | Meaning |
|---:|---|---|
| `0` | `PL_CSTATUS_OK` | Success |
| `-1` | `PL_CSTATUS_INVALID_ARG` | Malformed field, out-of-range parameter, or unknown required flag |
| `-2` | `PL_CSTATUS_BUFFER_TOO_SMALL` | Output buffer insufficient or truncated input |
| `-3` | `PL_CSTATUS_BAD_MAGIC` | Wire frame magic mismatch |
| `-4` | `PL_CSTATUS_BAD_CHECKSUM` | Header CRC-32 mismatch |
| `-5` | `PL_CSTATUS_UNSUPPORTED_OP` | Family or op_code not supported |
| `-6` | `PL_CSTATUS_NOT_FOUND` | Device, session, or request ID not found |
| `-7` | `PL_CSTATUS_BUSY` | Resource busy / single-connection limit / device busy line asserted |
| `-8` | `PL_CSTATUS_VERSION_MISMATCH` | Incompatible major contract version |
| `-9` | `PL_CSTATUS_TIMEOUT` | Operation exceeded deadline |
| `-10` | `PL_CSTATUS_CANCELLED` | Operation cancelled by `PL_OP_CANCEL` or disconnect |
| `-11` | `PL_CSTATUS_DEVICE_REMOVED` | Device detached or generation counter stale |
| `-12` | `PL_CSTATUS_STALLED` | USB endpoint stalled (normal for unsupported soft-reset) |
| `-13` | `PL_CSTATUS_PERMISSION_DENIED` | Unauthorized session or ACL rejection |
| `-14` | `PL_CSTATUS_NO_MEMORY` | Bounded pool or queue limit reached |
| `-15` | `PL_CSTATUS_OVERFLOW` | Checked arithmetic / length overflow rejected |
| `-16` | `PL_CSTATUS_IO_ERROR` | Underlying transport/bus failure |
| `-17` | `PL_CSTATUS_DISCONNECTED` | Peer service crashed or closed transport |

---

## 6. Windows IOCTL & Linux Transport Binding

- **Windows:** `CTL_CODE(PL_WIN_DEVICE_TYPE /* 0x00008022u, vendor-range custom device type >= 0x8000 */, 0x800..0x80F, METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)` carrying serialized `PLK1` frames; driver ACL restricts access to Administrators + LocalSystem (`D:P(A;;GA;;;SY)(A;;GA;;;BA)`, never world-writable).
- **Linux (Planned / Not Yet Kernel-Built):** Reserved character-device / Generic Netlink constants (`PL_GENL_*`, `PL_LINUX_IOCTL_*`). No out-of-tree Linux `.ko` or Kbuild shim is currently implemented.

---

## 7. Conformance Vectors

`PeripheralLink-Contract` ships deterministic binary test vectors (`vectors/conformance_vectors.h` & `tests/test_contract.c`) verifying:
1. Golden byte-for-byte encodings and round-trip codecs for all 13 implemented payload codecs (`PlHelloPayload`, `PlPingPayload`, `PlCancelPayload`, `PlDeviceCreateReq`, `PlDeviceRemoveReq`, `PlFaultInjectPayload`, `PlSerialLineCoding`, `PlSerialModemLines`, `PlUsbUrbHeader`, `PlUsbDetachPayload`, `PlUsbStallPayload`, `PlNetLinkStatePayload`, and `PlNetImpairmentPayload`).
2. Rejection of bad magic, bad CRC-32, incompatible major version, `header_size != 64`, reserved flag bits set, `payload_length > PL_CONTRACT_MAX_PAYLOAD`, `payload_length + header_size` `uint32_t` wraparound (`0xFFFFFFFF`), truncated buffers, and invalid/oversized bounded UTF-8 strings. See `docs/VERIFICATION.md` for recorded test results.
