/*
 * Freestanding C11 implementation of the PeripheralLink wire contract (PLK1 wire major v1, package v0.1.1).
 * Uses ONLY <stdint.h>, <stddef.h>, <stdbool.h> — zero hosted libc calls,
 * zero dynamic allocation, zero reliance on compiler struct padding or endianness.
 */

#include "pl_contract/pl_contract_wire.h"

const char* pl_cstatus_name(int32_t status) {
    switch (status) {
        case PL_CSTATUS_OK:                return "OK";
        case PL_CSTATUS_INVALID_ARG:       return "INVALID_ARG";
        case PL_CSTATUS_BUFFER_TOO_SMALL:  return "BUFFER_TOO_SMALL";
        case PL_CSTATUS_BAD_MAGIC:         return "BAD_MAGIC";
        case PL_CSTATUS_BAD_CHECKSUM:      return "BAD_CHECKSUM";
        case PL_CSTATUS_UNSUPPORTED_OP:    return "UNSUPPORTED_OP";
        case PL_CSTATUS_NOT_FOUND:         return "NOT_FOUND";
        case PL_CSTATUS_BUSY:              return "BUSY";
        case PL_CSTATUS_VERSION_MISMATCH:  return "VERSION_MISMATCH";
        case PL_CSTATUS_TIMEOUT:           return "TIMEOUT";
        case PL_CSTATUS_CANCELLED:         return "CANCELLED";
        case PL_CSTATUS_DEVICE_REMOVED:    return "DEVICE_REMOVED";
        case PL_CSTATUS_STALLED:           return "STALLED";
        case PL_CSTATUS_PERMISSION_DENIED: return "PERMISSION_DENIED";
        case PL_CSTATUS_NO_MEMORY:         return "NO_MEMORY";
        case PL_CSTATUS_OVERFLOW:          return "OVERFLOW";
        case PL_CSTATUS_IO_ERROR:          return "IO_ERROR";
        case PL_CSTATUS_DISCONNECTED:      return "DISCONNECTED";
        default:                           return "UNKNOWN";
    }
}

bool pl_checked_add_size(size_t a, size_t b, size_t* out) {
    if (out == NULL) {
        return false;
    }
    if (b > (SIZE_MAX - a)) {
        return false;
    }
    *out = a + b;
    return true;
}

bool pl_checked_add_u32(uint32_t a, uint32_t b, uint32_t* out) {
    if (out == NULL) {
        return false;
    }
    if (b > (UINT32_MAX - a)) {
        return false;
    }
    *out = a + b;
    return true;
}

/* Standard IEEE 802.3 CRC-32 (polynomial 0xEDB88320 reflected), nibble-table compact */
uint32_t pl_crc32_ieee(const uint8_t* data, size_t len) {
    static const uint32_t kTable[16] = {
        0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu,
        0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
        0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
        0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu
    };
    uint32_t crc = 0xFFFFFFFFu;
    size_t i;
    if (data == NULL) {
        return 0u;
    }
    for (i = 0; i < len; ++i) {
        crc ^= (uint32_t)data[i];
        crc = (crc >> 4) ^ kTable[crc & 0x0Fu];
        crc = (crc >> 4) ^ kTable[crc & 0x0Fu];
    }
    return crc ^ 0xFFFFFFFFu;
}

uint16_t pl_le16_read(const uint8_t* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

uint32_t pl_le32_read(const uint8_t* p) {
    return ((uint32_t)p[0])
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

uint64_t pl_le64_read(const uint8_t* p) {
    return ((uint64_t)pl_le32_read(p))
         | ((uint64_t)pl_le32_read(p + 4) << 32);
}

void pl_le16_write(uint8_t* p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

void pl_le32_write(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

void pl_le64_write(uint8_t* p, uint64_t v) {
    pl_le32_write(p,     (uint32_t)(v & 0xFFFFFFFFu));
    pl_le32_write(p + 4, (uint32_t)((v >> 32) & 0xFFFFFFFFu));
}

static void pl_copy_bytes(uint8_t* dst, const uint8_t* src, size_t n) {
    size_t i;
    for (i = 0; i < n; ++i) {
        dst[i] = src[i];
    }
}

void pl_contract_header_init(PlContractHeader* hdr,
                             uint16_t family_id,
                             uint16_t op_code,
                             uint64_t request_id,
                             uint64_t session_id,
                             uint64_t device_id) {
    if (hdr == NULL) {
        return;
    }
    hdr->magic = PL_CONTRACT_MAGIC;
    hdr->version_major = PL_CONTRACT_VERSION_MAJOR;
    hdr->version_minor = PL_CONTRACT_VERSION_MINOR;
    hdr->header_size = PL_CONTRACT_HEADER_SIZE;
    hdr->flags = 0u;
    hdr->family_id = family_id;
    hdr->op_code = op_code;
    hdr->request_id = request_id;
    hdr->session_id = session_id;
    hdr->device_id = device_id;
    hdr->device_generation = 0u;
    hdr->event_seq = 0u;
    hdr->deadline_ms = 5000u;
    hdr->status = PL_CSTATUS_OK;
    hdr->payload_length = 0u;
    hdr->header_crc32 = 0u;
}

PlContractStatus pl_contract_encode_frame(const PlContractHeader* hdr,
                                          const uint8_t* payload,
                                          size_t payload_len,
                                          uint8_t* out_buf,
                                          size_t out_cap,
                                          size_t* out_written) {
    size_t total_size = 0;
    uint32_t crc;

    if (hdr == NULL || out_buf == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (hdr->version_major != PL_CONTRACT_VERSION_MAJOR) {
        return PL_CSTATUS_VERSION_MISMATCH;
    }
    if (payload_len > 0 && payload == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (payload_len > (size_t)PL_CONTRACT_MAX_PAYLOAD) {
        return PL_CSTATUS_OVERFLOW;
    }
    if ((hdr->flags & (uint16_t)(~PL_CFLAG_VALID_MASK)) != 0u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (hdr->deadline_ms > PL_CONTRACT_MAX_DEADLINE_MS) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (!pl_checked_add_size((size_t)PL_CONTRACT_HEADER_SIZE, payload_len, &total_size)) {
        return PL_CSTATUS_OVERFLOW;
    }
    if (out_cap < total_size) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }

    pl_le32_write(out_buf + 0,  PL_CONTRACT_MAGIC);
    pl_le16_write(out_buf + 4,  hdr->version_major);
    pl_le16_write(out_buf + 6,  hdr->version_minor);
    pl_le16_write(out_buf + 8,  PL_CONTRACT_HEADER_SIZE);
    pl_le16_write(out_buf + 10, hdr->flags);
    pl_le16_write(out_buf + 12, hdr->family_id);
    pl_le16_write(out_buf + 14, hdr->op_code);
    pl_le64_write(out_buf + 16, hdr->request_id);
    pl_le64_write(out_buf + 24, hdr->session_id);
    pl_le64_write(out_buf + 32, hdr->device_id);
    pl_le32_write(out_buf + 40, hdr->device_generation);
    pl_le32_write(out_buf + 44, hdr->event_seq);
    pl_le32_write(out_buf + 48, hdr->deadline_ms);
    pl_le32_write(out_buf + 52, (uint32_t)hdr->status);
    pl_le32_write(out_buf + 56, (uint32_t)payload_len);

    crc = pl_crc32_ieee(out_buf, 60u);
    pl_le32_write(out_buf + 60, crc);

    if (payload_len > 0) {
        pl_copy_bytes(out_buf + PL_CONTRACT_HEADER_SIZE, payload, payload_len);
    }
    if (out_written != NULL) {
        *out_written = total_size;
    }
    return PL_CSTATUS_OK;
}

PlContractStatus pl_contract_decode_header(const uint8_t* buf,
                                           size_t buf_len,
                                           PlContractHeader* out_hdr) {
    uint32_t magic;
    uint32_t expected_crc;
    uint32_t actual_crc;
    uint16_t hdr_size;
    uint16_t ver_major;
    uint16_t flags;
    uint32_t deadline_ms;
    uint32_t payload_len;

    if (buf == NULL || out_hdr == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (buf_len < (size_t)PL_CONTRACT_HEADER_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }

    magic = pl_le32_read(buf + 0);
    if (magic != PL_CONTRACT_MAGIC) {
        return PL_CSTATUS_BAD_MAGIC;
    }

    expected_crc = pl_le32_read(buf + 60);
    actual_crc = pl_crc32_ieee(buf, 60u);
    if (expected_crc != actual_crc) {
        return PL_CSTATUS_BAD_CHECKSUM;
    }

    ver_major = pl_le16_read(buf + 4);
    if (ver_major != PL_CONTRACT_VERSION_MAJOR) {
        return PL_CSTATUS_VERSION_MISMATCH;
    }

    hdr_size = pl_le16_read(buf + 8);
    if (hdr_size != PL_CONTRACT_HEADER_SIZE) {
        return PL_CSTATUS_INVALID_ARG;
    }

    flags = pl_le16_read(buf + 10);
    if ((flags & (uint16_t)(~PL_CFLAG_VALID_MASK)) != 0u) {
        return PL_CSTATUS_INVALID_ARG;
    }

    deadline_ms = pl_le32_read(buf + 48);
    if (deadline_ms > PL_CONTRACT_MAX_DEADLINE_MS) {
        return PL_CSTATUS_INVALID_ARG;
    }

    payload_len = pl_le32_read(buf + 56);
    if (payload_len > PL_CONTRACT_MAX_PAYLOAD) {
        return PL_CSTATUS_OVERFLOW;
    }

    out_hdr->magic = magic;
    out_hdr->version_major = ver_major;
    out_hdr->version_minor = pl_le16_read(buf + 6);
    out_hdr->header_size = hdr_size;
    out_hdr->flags = flags;
    out_hdr->family_id = pl_le16_read(buf + 12);
    out_hdr->op_code = pl_le16_read(buf + 14);
    out_hdr->request_id = pl_le64_read(buf + 16);
    out_hdr->session_id = pl_le64_read(buf + 24);
    out_hdr->device_id = pl_le64_read(buf + 32);
    out_hdr->device_generation = pl_le32_read(buf + 40);
    out_hdr->event_seq = pl_le32_read(buf + 44);
    out_hdr->deadline_ms = deadline_ms;
    out_hdr->status = (int32_t)pl_le32_read(buf + 52);
    out_hdr->payload_length = payload_len;
    out_hdr->header_crc32 = expected_crc;
    return PL_CSTATUS_OK;
}

PlContractStatus pl_contract_validate_frame(const uint8_t* buf,
                                            size_t buf_len,
                                            PlContractHeader* out_hdr,
                                            const uint8_t** out_payload,
                                            size_t* out_payload_len) {
    PlContractHeader hdr;
    PlContractStatus st;
    size_t required = 0;

    st = pl_contract_decode_header(buf, buf_len, &hdr);
    if (st != PL_CSTATUS_OK) {
        return st;
    }
    if (!pl_checked_add_size((size_t)hdr.header_size, (size_t)hdr.payload_length, &required)) {
        return PL_CSTATUS_OVERFLOW;
    }
    if (buf_len < required) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    if (out_hdr != NULL) {
        *out_hdr = hdr;
    }
    if (out_payload != NULL) {
        *out_payload = (hdr.payload_length > 0u) ? (buf + hdr.header_size) : NULL;
    }
    if (out_payload_len != NULL) {
        *out_payload_len = (size_t)hdr.payload_length;
    }
    return PL_CSTATUS_OK;
}

PlContractStatus pl_hello_encode(const PlHelloPayload* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (cap < PL_HELLO_PAYLOAD_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    if (in->min_major > in->max_major || in->max_payload_bytes == 0u || in->max_payload_bytes > PL_CONTRACT_MAX_PAYLOAD) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (in->fidelity_level == 0u || in->fidelity_level > 4u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    pl_le16_write(out + 0,  in->min_major);
    pl_le16_write(out + 2,  in->max_major);
    pl_le16_write(out + 4,  in->preferred_minor);
    pl_le16_write(out + 6,  0u);
    pl_le32_write(out + 8,  in->max_payload_bytes);
    pl_le32_write(out + 12, in->fidelity_level);
    pl_le64_write(out + 16, in->capability_mask);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_hello_decode(const uint8_t* in, size_t len, PlHelloPayload* out) {
    uint16_t min_maj, max_maj, resv;
    uint32_t max_pay, fid;
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (len < PL_HELLO_PAYLOAD_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    min_maj = pl_le16_read(in + 0);
    max_maj = pl_le16_read(in + 2);
    resv    = pl_le16_read(in + 6);
    max_pay = pl_le32_read(in + 8);
    fid     = pl_le32_read(in + 12);
    if (min_maj > max_maj || resv != 0u || max_pay == 0u || max_pay > PL_CONTRACT_MAX_PAYLOAD || fid == 0u || fid > 4u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    out->min_major = min_maj;
    out->max_major = max_maj;
    out->preferred_minor = pl_le16_read(in + 4);
    out->reserved = 0u;
    out->max_payload_bytes = max_pay;
    out->fidelity_level = fid;
    out->capability_mask = pl_le64_read(in + 16);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_contract_negotiate(const PlHelloPayload* client_hello,
                                       const PlHelloPayload* server_caps,
                                       PlHelloPayload* out_negotiated) {
    uint16_t lo, hi;
    uint32_t max_pay;
    if (client_hello == NULL || server_caps == NULL || out_negotiated == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (client_hello->min_major > client_hello->max_major || server_caps->min_major > server_caps->max_major) {
        return PL_CSTATUS_INVALID_ARG;
    }
    lo = (client_hello->min_major > server_caps->min_major) ? client_hello->min_major : server_caps->min_major;
    hi = (client_hello->max_major < server_caps->max_major) ? client_hello->max_major : server_caps->max_major;
    if (lo > hi) {
        return PL_CSTATUS_VERSION_MISMATCH;
    }
    max_pay = client_hello->max_payload_bytes;
    if (server_caps->max_payload_bytes < max_pay) {
        max_pay = server_caps->max_payload_bytes;
    }
    if (PL_CONTRACT_MAX_PAYLOAD < max_pay) {
        max_pay = PL_CONTRACT_MAX_PAYLOAD;
    }
    if (max_pay == 0u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    out_negotiated->min_major = hi;
    out_negotiated->max_major = hi;
    out_negotiated->preferred_minor = (client_hello->preferred_minor < server_caps->preferred_minor)
                                    ? client_hello->preferred_minor
                                    : server_caps->preferred_minor;
    out_negotiated->reserved = 0u;
    out_negotiated->max_payload_bytes = max_pay;
    out_negotiated->fidelity_level = server_caps->fidelity_level;
    out_negotiated->capability_mask = client_hello->capability_mask & server_caps->capability_mask;
    return PL_CSTATUS_OK;
}

PlContractStatus pl_cancel_encode(const PlCancelPayload* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (cap < PL_CANCEL_PAYLOAD_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    pl_le64_write(out, in->target_request_id);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_cancel_decode(const uint8_t* in, size_t len, PlCancelPayload* out) {
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (len < PL_CANCEL_PAYLOAD_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    out->target_request_id = pl_le64_read(in);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_serial_line_coding_encode(const PlSerialLineCoding* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (cap < PL_SERIAL_LINE_CODING_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    if (in->baud_rate == 0u || in->data_bits < 5u || in->data_bits > 8u ||
        in->stop_bits > 2u || in->parity > 4u || in->flow_control > 3u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    pl_le32_write(out + 0,  in->baud_rate);
    out[4] = in->data_bits;
    out[5] = in->stop_bits;
    out[6] = in->parity;
    out[7] = in->flow_control;
    pl_le32_write(out + 8,  in->flags);
    pl_le32_write(out + 12, 0u);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_serial_line_coding_decode(const uint8_t* in, size_t len, PlSerialLineCoding* out) {
    uint32_t baud, resv;
    uint8_t db, sb, par, fc;
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (len < PL_SERIAL_LINE_CODING_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    baud = pl_le32_read(in + 0);
    db = in[4];
    sb = in[5];
    par = in[6];
    fc = in[7];
    resv = pl_le32_read(in + 12);
    if (baud == 0u || db < 5u || db > 8u || sb > 2u || par > 4u || fc > 3u || resv != 0u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    out->baud_rate = baud;
    out->data_bits = db;
    out->stop_bits = sb;
    out->parity = par;
    out->flow_control = fc;
    out->flags = pl_le32_read(in + 8);
    out->reserved = 0u;
    return PL_CSTATUS_OK;
}

PlContractStatus pl_serial_modem_encode(const PlSerialModemLines* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (cap < PL_SERIAL_MODEM_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    pl_le32_write(out + 0, in->lines_mask);
    pl_le32_write(out + 4, in->error_mask);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_serial_modem_decode(const uint8_t* in, size_t len, PlSerialModemLines* out) {
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (len < PL_SERIAL_MODEM_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    out->lines_mask = pl_le32_read(in + 0);
    out->error_mask = pl_le32_read(in + 4);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_usb_urb_header_encode(const PlUsbUrbHeader* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (cap < PL_USB_URB_HEADER_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    if (in->transfer_type > (uint8_t)PL_USB_XFER_INTERRUPT ||
        in->transfer_length > PL_CONTRACT_MAX_PAYLOAD ||
        in->actual_length > in->transfer_length) {
        return PL_CSTATUS_INVALID_ARG;
    }
    out[0] = in->endpoint_address;
    out[1] = in->transfer_type;
    pl_le16_write(out + 2,  in->urb_flags);
    pl_le32_write(out + 4,  (uint32_t)in->urb_status);
    pl_le32_write(out + 8,  in->transfer_length);
    pl_le32_write(out + 12, in->actual_length);
    pl_copy_bytes(out + 16, in->setup_packet, 8u);
    pl_le32_write(out + 24, 0u);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_usb_urb_header_decode(const uint8_t* in, size_t len, PlUsbUrbHeader* out) {
    uint8_t xtype;
    uint32_t tlen, alen, resv;
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (len < PL_USB_URB_HEADER_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    xtype = in[1];
    tlen = pl_le32_read(in + 8);
    alen = pl_le32_read(in + 12);
    resv = pl_le32_read(in + 24);
    if (xtype > (uint8_t)PL_USB_XFER_INTERRUPT || tlen > PL_CONTRACT_MAX_PAYLOAD || alen > tlen || resv != 0u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    out->endpoint_address = in[0];
    out->transfer_type = xtype;
    out->urb_flags = pl_le16_read(in + 2);
    out->urb_status = (int32_t)pl_le32_read(in + 4);
    out->transfer_length = tlen;
    out->actual_length = alen;
    pl_copy_bytes(out->setup_packet, in + 16, 8u);
    out->reserved = 0u;
    return PL_CSTATUS_OK;
}

PlContractStatus pl_fault_inject_encode(const PlFaultInjectPayload* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (cap < PL_FAULT_INJECT_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    if (in->probability_ppm > 1000000u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    pl_le32_write(out + 0,  in->fault_code);
    pl_le32_write(out + 4,  in->probability_ppm);
    pl_le32_write(out + 8,  in->duration_ms);
    pl_le32_write(out + 12, in->flags);
    pl_le64_write(out + 16, in->seed);
    pl_le64_write(out + 24, in->activation_limit);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_fault_inject_decode(const uint8_t* in, size_t len, PlFaultInjectPayload* out) {
    uint32_t ppm;
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (len < PL_FAULT_INJECT_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    ppm = pl_le32_read(in + 4);
    if (ppm > 1000000u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    out->fault_code = pl_le32_read(in + 0);
    out->probability_ppm = ppm;
    out->duration_ms = pl_le32_read(in + 8);
    out->flags = pl_le32_read(in + 12);
    out->seed = pl_le64_read(in + 16);
    out->activation_limit = pl_le64_read(in + 24);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_net_impairment_encode(const PlNetImpairmentPayload* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (cap < PL_NET_IMPAIRMENT_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    if (in->loss_ppm > 1000000u || in->dup_ppm > 1000000u || in->reorder_ppm > 1000000u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    pl_le32_write(out + 0,  in->loss_ppm);
    pl_le32_write(out + 4,  in->dup_ppm);
    pl_le32_write(out + 8,  in->reorder_ppm);
    pl_le32_write(out + 12, in->delay_us);
    pl_le32_write(out + 16, in->jitter_us);
    pl_le32_write(out + 20, in->rate_kbps);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_net_impairment_decode(const uint8_t* in, size_t len, PlNetImpairmentPayload* out) {
    uint32_t loss, dup, reord;
    if (in == NULL || out == NULL) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (len < PL_NET_IMPAIRMENT_SIZE) {
        return PL_CSTATUS_BUFFER_TOO_SMALL;
    }
    loss = pl_le32_read(in + 0);
    dup = pl_le32_read(in + 4);
    reord = pl_le32_read(in + 8);
    if (loss > 1000000u || dup > 1000000u || reord > 1000000u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    out->loss_ppm = loss;
    out->dup_ppm = dup;
    out->reorder_ppm = reord;
    out->delay_us = pl_le32_read(in + 12);
    out->jitter_us = pl_le32_read(in + 16);
    out->rate_kbps = pl_le32_read(in + 20);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_ping_encode(const PlPingPayload* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) return PL_CSTATUS_INVALID_ARG;
    if (cap < PL_PING_PAYLOAD_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    pl_le64_write(out + 0, in->client_timestamp_ns);
    pl_le64_write(out + 8, in->server_timestamp_ns);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_ping_decode(const uint8_t* in, size_t len, PlPingPayload* out) {
    if (in == NULL || out == NULL) return PL_CSTATUS_INVALID_ARG;
    if (len < PL_PING_PAYLOAD_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    out->client_timestamp_ns = pl_le64_read(in + 0);
    out->server_timestamp_ns = pl_le64_read(in + 8);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_device_create_encode(const PlDeviceCreateReq* in, const uint8_t* name,
                                         uint8_t* out, size_t cap, size_t* out_written) {
    size_t total = 0u;
    PlContractStatus st;
    if (in == NULL || out == NULL || in->reserved != 0u) return PL_CSTATUS_INVALID_ARG;
    if (in->name_len > 0u && name == NULL) return PL_CSTATUS_INVALID_ARG;
    st = pl_validate_bounded_str(name, (size_t)in->name_len, PL_DEVICE_CREATE_MAX_NAME, false);
    if (st != PL_CSTATUS_OK) return st;
    if (!pl_checked_add_size(PL_DEVICE_CREATE_FIXED_SIZE, (size_t)in->name_len, &total)) {
        return PL_CSTATUS_OVERFLOW;
    }
    if (cap < total) return PL_CSTATUS_BUFFER_TOO_SMALL;
    pl_le16_write(out + 0, in->family_id);
    pl_le16_write(out + 2, in->flags);
    pl_le32_write(out + 4, in->name_len);
    pl_le32_write(out + 8, in->config_len);
    pl_le32_write(out + 12, 0u);
    if (in->name_len > 0u) {
        pl_copy_bytes(out + PL_DEVICE_CREATE_FIXED_SIZE, name, (size_t)in->name_len);
    }
    if (out_written != NULL) *out_written = total;
    return PL_CSTATUS_OK;
}

PlContractStatus pl_device_create_decode(const uint8_t* in, size_t len, PlDeviceCreateReq* out,
                                         const uint8_t** out_name) {
    uint32_t name_len, config_len, reserved;
    size_t need = 0u;
    PlContractStatus st;
    if (in == NULL || out == NULL) return PL_CSTATUS_INVALID_ARG;
    if (len < PL_DEVICE_CREATE_FIXED_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    name_len = pl_le32_read(in + 4);
    config_len = pl_le32_read(in + 8);
    reserved = pl_le32_read(in + 12);
    if (reserved != 0u) return PL_CSTATUS_INVALID_ARG;
    if (!pl_checked_add_size(PL_DEVICE_CREATE_FIXED_SIZE, (size_t)name_len, &need)) {
        return PL_CSTATUS_OVERFLOW;
    }
    if (need > len) return PL_CSTATUS_BUFFER_TOO_SMALL;
    st = pl_validate_bounded_str(in + PL_DEVICE_CREATE_FIXED_SIZE, (size_t)name_len, PL_DEVICE_CREATE_MAX_NAME, false);
    if (st != PL_CSTATUS_OK) return st;
    out->family_id = pl_le16_read(in + 0);
    out->flags = pl_le16_read(in + 2);
    out->name_len = name_len;
    out->config_len = config_len;
    out->reserved = 0u;
    if (out_name != NULL) *out_name = (name_len > 0u) ? (in + PL_DEVICE_CREATE_FIXED_SIZE) : NULL;
    return PL_CSTATUS_OK;
}

PlContractStatus pl_device_remove_encode(const PlDeviceRemoveReq* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL || in->reserved != 0u) return PL_CSTATUS_INVALID_ARG;
    if ((in->flags & ~PL_DEVICE_REMOVE_FLAG_SURPRISE) != 0u) return PL_CSTATUS_INVALID_ARG;
    if (cap < PL_DEVICE_REMOVE_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    pl_le64_write(out + 0, in->device_id);
    pl_le32_write(out + 8, in->flags);
    pl_le32_write(out + 12, 0u);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_device_remove_decode(const uint8_t* in, size_t len, PlDeviceRemoveReq* out) {
    uint32_t flags, reserved;
    if (in == NULL || out == NULL) return PL_CSTATUS_INVALID_ARG;
    if (len < PL_DEVICE_REMOVE_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    flags = pl_le32_read(in + 8);
    reserved = pl_le32_read(in + 12);
    if (reserved != 0u || (flags & ~PL_DEVICE_REMOVE_FLAG_SURPRISE) != 0u) return PL_CSTATUS_INVALID_ARG;
    out->device_id = pl_le64_read(in + 0);
    out->flags = flags;
    out->reserved = 0u;
    return PL_CSTATUS_OK;
}

PlContractStatus pl_net_link_state_encode(const PlNetLinkStatePayload* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) return PL_CSTATUS_INVALID_ARG;
    if (in->mtu != 0u && (in->mtu < PL_NET_MTU_MIN || in->mtu > PL_NET_MTU_MAX)) return PL_CSTATUS_INVALID_ARG;
    if (cap < PL_NET_LINK_STATE_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    out[0] = in->link_up ? 1u : 0u;
    out[1] = 0u; out[2] = 0u; out[3] = 0u;
    pl_le32_write(out + 4, in->mtu);
    pl_le32_write(out + 8, in->speed_mbps);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_net_link_state_decode(const uint8_t* in, size_t len, PlNetLinkStatePayload* out) {
    uint32_t mtu;
    if (in == NULL || out == NULL) return PL_CSTATUS_INVALID_ARG;
    if (len < PL_NET_LINK_STATE_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    if (in[0] > 1u || in[1] != 0u || in[2] != 0u || in[3] != 0u) return PL_CSTATUS_INVALID_ARG;
    mtu = pl_le32_read(in + 4);
    if (mtu != 0u && (mtu < PL_NET_MTU_MIN || mtu > PL_NET_MTU_MAX)) return PL_CSTATUS_INVALID_ARG;
    out->link_up = in[0];
    out->reserved[0] = 0u; out->reserved[1] = 0u; out->reserved[2] = 0u;
    out->mtu = mtu;
    out->speed_mbps = pl_le32_read(in + 8);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_usb_detach_encode(const PlUsbDetachPayload* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL) return PL_CSTATUS_INVALID_ARG;
    if ((in->flags & ~PL_USB_DETACH_FLAG_SURPRISE) != 0u) return PL_CSTATUS_INVALID_ARG;
    if (cap < PL_USB_DETACH_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    out[0] = in->port_index;
    out[1] = 0u; out[2] = 0u; out[3] = 0u;
    pl_le32_write(out + 4, in->flags);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_usb_detach_decode(const uint8_t* in, size_t len, PlUsbDetachPayload* out) {
    uint32_t flags;
    if (in == NULL || out == NULL) return PL_CSTATUS_INVALID_ARG;
    if (len < PL_USB_DETACH_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    if (in[1] != 0u || in[2] != 0u || in[3] != 0u) return PL_CSTATUS_INVALID_ARG;
    flags = pl_le32_read(in + 4);
    if ((flags & ~PL_USB_DETACH_FLAG_SURPRISE) != 0u) return PL_CSTATUS_INVALID_ARG;
    out->port_index = in[0];
    out->reserved[0] = 0u; out->reserved[1] = 0u; out->reserved[2] = 0u;
    out->flags = flags;
    return PL_CSTATUS_OK;
}

PlContractStatus pl_usb_stall_encode(const PlUsbStallPayload* in, uint8_t* out, size_t cap) {
    if (in == NULL || out == NULL || in->reserved != 0u) return PL_CSTATUS_INVALID_ARG;
    if (cap < PL_USB_STALL_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    out[0] = in->endpoint_address;
    out[1] = in->stalled ? 1u : 0u;
    pl_le16_write(out + 2, 0u);
    pl_le32_write(out + 4, in->flags);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_usb_stall_decode(const uint8_t* in, size_t len, PlUsbStallPayload* out) {
    if (in == NULL || out == NULL) return PL_CSTATUS_INVALID_ARG;
    if (len < PL_USB_STALL_SIZE) return PL_CSTATUS_BUFFER_TOO_SMALL;
    if (in[1] > 1u || pl_le16_read(in + 2) != 0u) return PL_CSTATUS_INVALID_ARG;
    out->endpoint_address = in[0];
    out->stalled = in[1];
    out->reserved = 0u;
    out->flags = pl_le32_read(in + 4);
    return PL_CSTATUS_OK;
}

PlContractStatus pl_validate_bounded_str(const uint8_t* bytes,
                                         size_t len,
                                         size_t max_len,
                                         bool allow_control_chars) {
    size_t i;
    if (bytes == NULL && len > 0u) {
        return PL_CSTATUS_INVALID_ARG;
    }
    if (len > max_len) {
        return PL_CSTATUS_OVERFLOW;
    }
    for (i = 0; i < len; ) {
        uint8_t c = bytes[i];
        if (c == 0u) {
            return PL_CSTATUS_INVALID_ARG;
        }
        if (c < 0x80u) {
            if (!allow_control_chars && (c < 0x20u || c == 0x7Fu)) {
                return PL_CSTATUS_INVALID_ARG;
            }
            ++i;
        } else if (c >= 0xC2u && c <= 0xDFu) {
            if (i + 1u >= len || (bytes[i + 1u] & 0xC0u) != 0x80u) {
                return PL_CSTATUS_INVALID_ARG;
            }
            /* Reject UTF-8 C1 control characters U+0080..U+009F (0xC2 0x80..0x9F) when disallowed */
            if (!allow_control_chars && c == 0xC2u && bytes[i + 1u] <= 0x9Fu) {
                return PL_CSTATUS_INVALID_ARG;
            }
            i += 2u;
        } else if (c >= 0xE0u && c <= 0xEFu) {
            uint8_t b1, b2;
            if (i + 2u >= len) return PL_CSTATUS_INVALID_ARG;
            b1 = bytes[i + 1u];
            b2 = bytes[i + 2u];
            if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u) return PL_CSTATUS_INVALID_ARG;
            if (c == 0xE0u && b1 < 0xA0u) return PL_CSTATUS_INVALID_ARG; /* overlong */
            if (c == 0xEDu && b1 >= 0xA0u) return PL_CSTATUS_INVALID_ARG; /* UTF-16 surrogates */
            i += 3u;
        } else if (c >= 0xF0u && c <= 0xF4u) {
            uint8_t b1, b2, b3;
            if (i + 3u >= len) return PL_CSTATUS_INVALID_ARG;
            b1 = bytes[i + 1u];
            b2 = bytes[i + 2u];
            b3 = bytes[i + 3u];
            if ((b1 & 0xC0u) != 0x80u || (b2 & 0xC0u) != 0x80u || (b3 & 0xC0u) != 0x80u) return PL_CSTATUS_INVALID_ARG;
            if (c == 0xF0u && b1 < 0x90u) return PL_CSTATUS_INVALID_ARG; /* overlong */
            if (c == 0xF4u && b1 > 0x8Fu) return PL_CSTATUS_INVALID_ARG; /* > U+10FFFF */
            i += 4u;
        } else {
            return PL_CSTATUS_INVALID_ARG;
        }
    }
    return PL_CSTATUS_OK;
}
