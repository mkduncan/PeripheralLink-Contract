#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "pl_contract/pl_contract_wire.h"
#include "pl_contract/pl_contract_ioctl.h"
#include "conformance_vectors.h"

static int g_failures = 0;

#define EXPECT_TRUE(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        g_failures++; \
    } \
} while (0)

#define EXPECT_EQ(a, b) do { \
    if ((a) != (b)) { \
        fprintf(stderr, "FAIL %s:%d: %s (%lld) != %s (%lld)\n", \
                __FILE__, __LINE__, #a, (long long)(a), #b, (long long)(b)); \
        g_failures++; \
    } \
} while (0)

static void test_crc32_and_checked_math(void) {
    size_t sz_out = 0;
    uint32_t u32_out = 0;
    EXPECT_EQ(pl_crc32_ieee(PL_VEC_CRC32_INPUT, sizeof(PL_VEC_CRC32_INPUT)), PL_VEC_CRC32_EXPECTED);
    EXPECT_TRUE(pl_checked_add_size(10, 20, &sz_out));
    EXPECT_EQ(sz_out, 30);
    EXPECT_TRUE(!pl_checked_add_size(SIZE_MAX, 1, &sz_out));
    EXPECT_TRUE(pl_checked_add_u32(100, 200, &u32_out));
    EXPECT_EQ(u32_out, 300);
    EXPECT_TRUE(!pl_checked_add_u32(UINT32_MAX, 1, &u32_out));
}

static void test_hello_vector_and_negotiation(void) {
    PlHelloPayload client = {1, 1, 0, 0, 65536u, 3u, 0x33Fu};
    PlHelloPayload server = {1, 2, 0, 0, 32768u, 4u, 0x103u};
    PlHelloPayload decoded;
    PlHelloPayload negotiated;
    uint8_t raw[PL_HELLO_PAYLOAD_SIZE];

    EXPECT_EQ(pl_hello_encode(&client, raw, sizeof(raw)), PL_CSTATUS_OK);
    EXPECT_EQ(memcmp(raw, PL_VEC_HELLO_BYTES, sizeof(raw)), 0);
    EXPECT_EQ(pl_hello_decode(raw, sizeof(raw), &decoded), PL_CSTATUS_OK);
    EXPECT_EQ(decoded.max_payload_bytes, 65536u);
    EXPECT_EQ(decoded.capability_mask, 0x33Fu);

    EXPECT_EQ(pl_contract_negotiate(&client, &server, &negotiated), PL_CSTATUS_OK);
    EXPECT_EQ(negotiated.max_major, 1u);
    EXPECT_EQ(negotiated.max_payload_bytes, 32768u);
    EXPECT_EQ(negotiated.capability_mask, 0x103u);
    EXPECT_EQ(negotiated.fidelity_level, 4u);

    /* Incompatible major version must fail cleanly */
    PlHelloPayload future_client = {2, 3, 0, 0, 4096u, 1u, 1u};
    PlHelloPayload v1_server = {1, 1, 0, 0, 4096u, 3u, 1u};
    EXPECT_EQ(pl_contract_negotiate(&future_client, &v1_server, &negotiated), PL_CSTATUS_VERSION_MISMATCH);
}

static void test_frame_roundtrip_and_corruption(void) {
    PlContractHeader hdr;
    PlContractHeader decoded_hdr;
    uint8_t frame[PL_CONTRACT_HEADER_SIZE + PL_HELLO_PAYLOAD_SIZE];
    const uint8_t* payload_ptr = NULL;
    size_t written = 0, payload_len = 0;

    pl_contract_header_init(&hdr, PL_FAMILY_CONTROL, PL_OP_HELLO, 42u, 7u, 0u);
    hdr.device_generation = 3u;
    hdr.event_seq = 9u;
    hdr.deadline_ms = 2500u;

    EXPECT_EQ(pl_contract_encode_frame(&hdr, PL_VEC_HELLO_BYTES, sizeof(PL_VEC_HELLO_BYTES),
                                       frame, sizeof(frame), &written), PL_CSTATUS_OK);
    EXPECT_EQ(written, sizeof(frame));
    EXPECT_EQ(pl_contract_validate_frame(frame, written, &decoded_hdr, &payload_ptr, &payload_len), PL_CSTATUS_OK);
    EXPECT_EQ(decoded_hdr.request_id, 42u);
    EXPECT_EQ(decoded_hdr.session_id, 7u);
    EXPECT_EQ(decoded_hdr.device_generation, 3u);
    EXPECT_EQ(decoded_hdr.event_seq, 9u);
    EXPECT_EQ(decoded_hdr.deadline_ms, 2500u);
    EXPECT_EQ(payload_len, sizeof(PL_VEC_HELLO_BYTES));
    EXPECT_EQ(memcmp(payload_ptr, PL_VEC_HELLO_BYTES, payload_len), 0);

    /* Truncated header */
    EXPECT_EQ(pl_contract_validate_frame(frame, 63u, &decoded_hdr, NULL, NULL), PL_CSTATUS_BUFFER_TOO_SMALL);
    /* Truncated payload */
    EXPECT_EQ(pl_contract_validate_frame(frame, written - 1u, &decoded_hdr, NULL, NULL), PL_CSTATUS_BUFFER_TOO_SMALL);

    /* Corrupted magic */
    uint8_t bad[sizeof(frame)];
    memcpy(bad, frame, sizeof(frame));
    bad[0] ^= 0xFFu;
    EXPECT_EQ(pl_contract_validate_frame(bad, sizeof(bad), &decoded_hdr, NULL, NULL), PL_CSTATUS_BAD_MAGIC);

    /* Corrupted header field -> bad CRC */
    memcpy(bad, frame, sizeof(frame));
    bad[16] ^= 0x01u;
    EXPECT_EQ(pl_contract_validate_frame(bad, sizeof(bad), &decoded_hdr, NULL, NULL), PL_CSTATUS_BAD_CHECKSUM);

    /* Valid CRC but bad version_major */
    memcpy(bad, frame, sizeof(frame));
    pl_le16_write(bad + 4, 99u);
    pl_le32_write(bad + 60, pl_crc32_ieee(bad, 60u));
    EXPECT_EQ(pl_contract_validate_frame(bad, sizeof(bad), &decoded_hdr, NULL, NULL), PL_CSTATUS_VERSION_MISMATCH);

    /* Valid CRC but reserved flag bit set */
    memcpy(bad, frame, sizeof(frame));
    pl_le16_write(bad + 10, 0x0100u);
    pl_le32_write(bad + 60, pl_crc32_ieee(bad, 60u));
    EXPECT_EQ(pl_contract_validate_frame(bad, sizeof(bad), &decoded_hdr, NULL, NULL), PL_CSTATUS_INVALID_ARG);

    /* Valid CRC but header_size != 64 */
    memcpy(bad, frame, sizeof(frame));
    pl_le16_write(bad + 8, 32u);
    pl_le32_write(bad + 60, pl_crc32_ieee(bad, 60u));
    EXPECT_EQ(pl_contract_validate_frame(bad, sizeof(bad), &decoded_hdr, NULL, NULL), PL_CSTATUS_INVALID_ARG);

    /* Valid CRC but payload_length > MAX_PAYLOAD (overflow guard) */
    memcpy(bad, frame, sizeof(frame));
    pl_le32_write(bad + 56, 0xFFFFFFFFu);
    pl_le32_write(bad + 60, pl_crc32_ieee(bad, 60u));
    EXPECT_EQ(pl_contract_validate_frame(bad, sizeof(bad), &decoded_hdr, NULL, NULL), PL_CSTATUS_OVERFLOW);
}

static void test_family_payload_codecs(void) {
    /* Serial line coding vector */
    PlSerialLineCoding lc = {115200u, 8u, 0u, 0u, 1u, 0u, 0u};
    PlSerialLineCoding lc_out;
    uint8_t sbuf[PL_SERIAL_LINE_CODING_SIZE];
    EXPECT_EQ(pl_serial_line_coding_encode(&lc, sbuf, sizeof(sbuf)), PL_CSTATUS_OK);
    EXPECT_EQ(memcmp(sbuf, PL_VEC_SERIAL_115200_8N1_RTSCTS, sizeof(sbuf)), 0);
    EXPECT_EQ(pl_serial_line_coding_decode(sbuf, sizeof(sbuf), &lc_out), PL_CSTATUS_OK);
    EXPECT_EQ(lc_out.baud_rate, 115200u);
    EXPECT_EQ(lc_out.flow_control, 1u);

    /* Invalid baud 0 rejected */
    lc.baud_rate = 0u;
    EXPECT_EQ(pl_serial_line_coding_encode(&lc, sbuf, sizeof(sbuf)), PL_CSTATUS_INVALID_ARG);

    /* USB URB header (GET_DEVICE_ID 0xA1 0x00) */
    PlUsbUrbHeader urb = {0x00u, (uint8_t)PL_USB_XFER_CONTROL, 0u, PL_CSTATUS_OK, 256u, 64u,
                          {0xA1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01}, 0u};
    PlUsbUrbHeader urb_out;
    uint8_t ubuf[PL_USB_URB_HEADER_SIZE];
    EXPECT_EQ(pl_usb_urb_header_encode(&urb, ubuf, sizeof(ubuf)), PL_CSTATUS_OK);
    EXPECT_EQ(pl_usb_urb_header_decode(ubuf, sizeof(ubuf), &urb_out), PL_CSTATUS_OK);
    EXPECT_EQ(urb_out.setup_packet[0], 0xA1u);
    EXPECT_EQ(urb_out.actual_length, 64u);

    /* actual_length > transfer_length rejected */
    urb.actual_length = 300u;
    EXPECT_EQ(pl_usb_urb_header_encode(&urb, ubuf, sizeof(ubuf)), PL_CSTATUS_INVALID_ARG);

    /* Fault injection & Net impairment bounds */
    PlFaultInjectPayload fi = {7u, 250000u, 1000u, 1u, 123456789ull, 5ull};
    PlFaultInjectPayload fi_out;
    uint8_t fbuf[PL_FAULT_INJECT_SIZE];
    EXPECT_EQ(pl_fault_inject_encode(&fi, fbuf, sizeof(fbuf)), PL_CSTATUS_OK);
    EXPECT_EQ(pl_fault_inject_decode(fbuf, sizeof(fbuf), &fi_out), PL_CSTATUS_OK);
    EXPECT_EQ(fi_out.seed, 123456789ull);
    fi.probability_ppm = 1000001u;
    EXPECT_EQ(pl_fault_inject_encode(&fi, fbuf, sizeof(fbuf)), PL_CSTATUS_INVALID_ARG);

    PlNetImpairmentPayload ni = {10000u, 500u, 250u, 5000u, 1000u, 10000u};
    PlNetImpairmentPayload ni_out;
    uint8_t nbuf[PL_NET_IMPAIRMENT_SIZE];
    EXPECT_EQ(pl_net_impairment_encode(&ni, nbuf, sizeof(nbuf)), PL_CSTATUS_OK);
    EXPECT_EQ(pl_net_impairment_decode(nbuf, sizeof(nbuf), &ni_out), PL_CSTATUS_OK);
    EXPECT_EQ(ni_out.delay_us, 5000u);

    /* Bounded string validation */
    const uint8_t ok_str[] = "PL-REF-LP1";
    const uint8_t bad_ctrl[] = "PL\r\nINJECT";
    EXPECT_EQ(pl_validate_bounded_str(ok_str, 10u, 32u, false), PL_CSTATUS_OK);
    EXPECT_EQ(pl_validate_bounded_str(bad_ctrl, 10u, 32u, false), PL_CSTATUS_INVALID_ARG);
    EXPECT_EQ(pl_validate_bounded_str(ok_str, 10u, 5u, false), PL_CSTATUS_OVERFLOW);
    EXPECT_TRUE(strcmp(pl_cstatus_name(PL_CSTATUS_STALLED), "STALLED") == 0);
}

static void test_ioctl_codes_unconditional(void) {
    /* Must be defined even when <windows.h>/<ntddk.h> is NOT included before pl_contract_ioctl.h */
    EXPECT_EQ(IOCTL_PL_TRANSACT,   0x8022E000u);
    EXPECT_EQ(IOCTL_PL_POLL_EVENT, 0x8022E004u);
    EXPECT_EQ(IOCTL_PL_CANCEL_ALL, 0x8022E008u);
    EXPECT_EQ(PL_IOCTL_TRANSACT_CODE,   IOCTL_PL_TRANSACT);
    EXPECT_EQ(PL_IOCTL_POLL_EVENT_CODE, IOCTL_PL_POLL_EVENT);
    EXPECT_EQ(PL_IOCTL_CANCEL_ALL_CODE, IOCTL_PL_CANCEL_ALL);
}

int main(void) {
    test_crc32_and_checked_math();
    test_hello_vector_and_negotiation();
    test_frame_roundtrip_and_corruption();
    test_family_payload_codecs();
    test_ioctl_codes_unconditional();

    if (g_failures > 0) {
        fprintf(stderr, "CONTRACT CONFORMANCE FAILED: %d failures\n", g_failures);
        return 1;
    }
    printf("PeripheralLink-Contract v%u.%u conformance passed (all vectors verified).\n",
           PL_CONTRACT_VERSION_MAJOR, PL_CONTRACT_VERSION_MINOR);
    return 0;
}
