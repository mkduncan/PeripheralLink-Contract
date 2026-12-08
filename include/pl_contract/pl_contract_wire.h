#ifndef PL_CONTRACT_WIRE_H
#define PL_CONTRACT_WIRE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "pl_contract/pl_contract_defs.h"
#include "pl_contract/pl_contract_status.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Fixed-width value structures (never cast directly to/from wire bytes) */
typedef struct PlContractHeader {
    uint32_t magic;
    uint16_t version_major;
    uint16_t version_minor;
    uint16_t header_size;
    uint16_t flags;
    uint16_t family_id;
    uint16_t op_code;
    uint64_t request_id;
    uint64_t session_id;
    uint64_t device_id;
    uint32_t device_generation;
    uint32_t event_seq;
    uint32_t deadline_ms;
    int32_t  status;
    uint32_t payload_length;
    uint32_t header_crc32;
} PlContractHeader;

#define PL_HELLO_PAYLOAD_SIZE 24u
typedef struct PlHelloPayload {
    uint16_t min_major;
    uint16_t max_major;
    uint16_t preferred_minor;
    uint16_t reserved;
    uint32_t max_payload_bytes;
    uint32_t fidelity_level; /* 1..4 */
    uint64_t capability_mask;
} PlHelloPayload;

#define PL_CANCEL_PAYLOAD_SIZE 8u
typedef struct PlCancelPayload {
    uint64_t target_request_id;
} PlCancelPayload;

#define PL_SERIAL_LINE_CODING_SIZE 16u
typedef struct PlSerialLineCoding {
    uint32_t baud_rate;
    uint8_t  data_bits;     /* 5, 6, 7, 8 */
    uint8_t  stop_bits;     /* 0=1, 1=1.5, 2=2 */
    uint8_t  parity;        /* 0=None, 1=Odd, 2=Even, 3=Mark, 4=Space */
    uint8_t  flow_control;  /* 0=None, 1=RTS/CTS, 2=DTR/DSR, 3=XON/XOFF */
    uint32_t flags;         /* bit 0: RS485, bit 1: half-duplex */
    uint32_t reserved;
} PlSerialLineCoding;

#define PL_SERIAL_MODEM_SIZE 8u
typedef struct PlSerialModemLines {
    uint32_t lines_mask;
    uint32_t error_mask;
} PlSerialModemLines;

#define PL_USB_URB_HEADER_SIZE 28u
typedef struct PlUsbUrbHeader {
    uint8_t  endpoint_address;
    uint8_t  transfer_type; /* PlUsbTransferType */
    uint16_t urb_flags;
    int32_t  urb_status;
    uint32_t transfer_length;
    uint32_t actual_length;
    uint8_t  setup_packet[8];
    uint32_t reserved;
} PlUsbUrbHeader;

#define PL_FAULT_INJECT_SIZE 32u
typedef struct PlFaultInjectPayload {
    uint32_t fault_code;
    uint32_t probability_ppm; /* 0..1000000 */
    uint32_t duration_ms;
    uint32_t flags;
    uint64_t seed;
    uint64_t activation_limit;
} PlFaultInjectPayload;

#define PL_NET_IMPAIRMENT_SIZE 24u
typedef struct PlNetImpairmentPayload {
    uint32_t loss_ppm;
    uint32_t dup_ppm;
    uint32_t reorder_ppm;
    uint32_t delay_us;
    uint32_t jitter_us;
    uint32_t rate_kbps;
} PlNetImpairmentPayload;

/* Checked arithmetic & CRC-32 helpers (freestanding C11) */
bool pl_checked_add_size(size_t a, size_t b, size_t* out);
bool pl_checked_add_u32(uint32_t a, uint32_t b, uint32_t* out);
uint32_t pl_crc32_ieee(const uint8_t* data, size_t len);

/* Endian-independent little-endian codecs */
uint16_t pl_le16_read(const uint8_t* p);
uint32_t pl_le32_read(const uint8_t* p);
uint64_t pl_le64_read(const uint8_t* p);
void pl_le16_write(uint8_t* p, uint16_t v);
void pl_le32_write(uint8_t* p, uint32_t v);
void pl_le64_write(uint8_t* p, uint64_t v);

/* Header & frame encode/decode/validate */
void pl_contract_header_init(PlContractHeader* hdr,
                             uint16_t family_id,
                             uint16_t op_code,
                             uint64_t request_id,
                             uint64_t session_id,
                             uint64_t device_id);

PlContractStatus pl_contract_encode_frame(const PlContractHeader* hdr,
                                          const uint8_t* payload,
                                          size_t payload_len,
                                          uint8_t* out_buf,
                                          size_t out_cap,
                                          size_t* out_written);

PlContractStatus pl_contract_decode_header(const uint8_t* buf,
                                           size_t buf_len,
                                           PlContractHeader* out_hdr);

PlContractStatus pl_contract_validate_frame(const uint8_t* buf,
                                            size_t buf_len,
                                            PlContractHeader* out_hdr,
                                            const uint8_t** out_payload,
                                            size_t* out_payload_len);

/* Payload codecs */
PlContractStatus pl_hello_encode(const PlHelloPayload* in, uint8_t* out, size_t cap);
PlContractStatus pl_hello_decode(const uint8_t* in, size_t len, PlHelloPayload* out);

PlContractStatus pl_contract_negotiate(const PlHelloPayload* client_hello,
                                       const PlHelloPayload* server_caps,
                                       PlHelloPayload* out_negotiated);

PlContractStatus pl_cancel_encode(const PlCancelPayload* in, uint8_t* out, size_t cap);
PlContractStatus pl_cancel_decode(const uint8_t* in, size_t len, PlCancelPayload* out);

PlContractStatus pl_serial_line_coding_encode(const PlSerialLineCoding* in, uint8_t* out, size_t cap);
PlContractStatus pl_serial_line_coding_decode(const uint8_t* in, size_t len, PlSerialLineCoding* out);

PlContractStatus pl_serial_modem_encode(const PlSerialModemLines* in, uint8_t* out, size_t cap);
PlContractStatus pl_serial_modem_decode(const uint8_t* in, size_t len, PlSerialModemLines* out);

PlContractStatus pl_usb_urb_header_encode(const PlUsbUrbHeader* in, uint8_t* out, size_t cap);
PlContractStatus pl_usb_urb_header_decode(const uint8_t* in, size_t len, PlUsbUrbHeader* out);

PlContractStatus pl_fault_inject_encode(const PlFaultInjectPayload* in, uint8_t* out, size_t cap);
PlContractStatus pl_fault_inject_decode(const uint8_t* in, size_t len, PlFaultInjectPayload* out);

PlContractStatus pl_net_impairment_encode(const PlNetImpairmentPayload* in, uint8_t* out, size_t cap);
PlContractStatus pl_net_impairment_decode(const uint8_t* in, size_t len, PlNetImpairmentPayload* out);

/* Bounded UTF-8 string validation (no embedded NUL, no C0 control chars unless allowed) */
PlContractStatus pl_validate_bounded_str(const uint8_t* bytes,
                                         size_t len,
                                         size_t max_len,
                                         bool allow_control_chars);

#ifdef __cplusplus
}
#endif

#endif /* PL_CONTRACT_WIRE_H */
