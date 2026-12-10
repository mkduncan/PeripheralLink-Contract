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

static void test_additional_payloads_and_utf8(void) {
    /* Encoder must reject unsupported version_major so it never emits frames decoder rejects */
    PlContractHeader bad_ver;
    uint8_t dummy_frame[PL_CONTRACT_HEADER_SIZE];
    pl_contract_header_init(&bad_ver, PL_FAMILY_CONTROL, PL_OP_PING, 1u, 1u, 0u);
    bad_ver.version_major = 99u;
    EXPECT_EQ(pl_contract_encode_frame(&bad_ver, NULL, 0u, dummy_frame, sizeof(dummy_frame), NULL),
              PL_CSTATUS_VERSION_MISMATCH);

    /* Golden header wire prefix: magic 0x504C4B31u -> LE bytes 31 4B 4C 50, v1.0, hdr_size 64 */
    PlContractHeader good_hdr;
    size_t wlen = 0u;
    pl_contract_header_init(&good_hdr, PL_FAMILY_CONTROL, PL_OP_PING, 1u, 2u, 3u);
    EXPECT_EQ(pl_contract_encode_frame(&good_hdr, NULL, 0u, dummy_frame, sizeof(dummy_frame), &wlen), PL_CSTATUS_OK);
    EXPECT_EQ(wlen, 64u);
    EXPECT_EQ(dummy_frame[0], 0x31u);
    EXPECT_EQ(dummy_frame[1], 0x4Bu);
    EXPECT_EQ(dummy_frame[2], 0x4Cu);
    EXPECT_EQ(dummy_frame[3], 0x50u);
    EXPECT_EQ(dummy_frame[4], 0x01u);
    EXPECT_EQ(dummy_frame[8], 0x40u);

    /* PING codec */
    PlPingPayload ping_in = {123456789ull, 987654321ull}, ping_out = {0, 0};
    uint8_t pbuf[PL_PING_PAYLOAD_SIZE];
    EXPECT_EQ(pl_ping_encode(&ping_in, pbuf, sizeof(pbuf)), PL_CSTATUS_OK);
    EXPECT_EQ(pl_ping_decode(pbuf, sizeof(pbuf), &ping_out), PL_CSTATUS_OK);
    EXPECT_EQ(ping_out.client_timestamp_ns, 123456789ull);
    EXPECT_EQ(ping_out.server_timestamp_ns, 987654321ull);

    /* DEVICE_CREATE codec + UTF-8 name check */
    PlDeviceCreateReq dc_in = {PL_FAMILY_SERIAL, 1u, 6u, 0u, 0u}, dc_out = {0, 0, 0, 0, 0};
    const uint8_t dc_name[] = "vcom-1";
    const uint8_t* dec_name = NULL;
    uint8_t dcbuf[PL_DEVICE_CREATE_FIXED_SIZE + 16u];
    size_t dc_written = 0u;
    EXPECT_EQ(pl_device_create_encode(&dc_in, dc_name, dcbuf, sizeof(dcbuf), &dc_written), PL_CSTATUS_OK);
    EXPECT_EQ(dc_written, PL_DEVICE_CREATE_FIXED_SIZE + 6u);
    EXPECT_EQ(pl_device_create_decode(dcbuf, dc_written, &dc_out, &dec_name), PL_CSTATUS_OK);
    EXPECT_EQ(dc_out.family_id, PL_FAMILY_SERIAL);
    EXPECT_EQ(memcmp(dec_name, dc_name, 6u), 0);

    /* DEVICE_REMOVE, NET_LINK_STATE, USB_DETACH, USB_STALL codecs */
    PlDeviceRemoveReq dr_in = {42u, PL_DEVICE_REMOVE_FLAG_SURPRISE, 0u}, dr_out = {0, 0, 0};
    uint8_t drbuf[PL_DEVICE_REMOVE_SIZE];
    EXPECT_EQ(pl_device_remove_encode(&dr_in, drbuf, sizeof(drbuf)), PL_CSTATUS_OK);
    EXPECT_EQ(pl_device_remove_decode(drbuf, sizeof(drbuf), &dr_out), PL_CSTATUS_OK);
    EXPECT_EQ(dr_out.device_id, 42u);
    EXPECT_EQ(dr_out.flags, PL_DEVICE_REMOVE_FLAG_SURPRISE);

    PlNetLinkStatePayload nl_in = {1u, {0, 0, 0}, 1500u, 1000u}, nl_out = {0, {0, 0, 0}, 0u, 0u};
    uint8_t nlbuf[PL_NET_LINK_STATE_SIZE];
    EXPECT_EQ(pl_net_link_state_encode(&nl_in, nlbuf, sizeof(nlbuf)), PL_CSTATUS_OK);
    EXPECT_EQ(pl_net_link_state_decode(nlbuf, sizeof(nlbuf), &nl_out), PL_CSTATUS_OK);
    EXPECT_EQ(nl_out.link_up, 1u);
    EXPECT_EQ(nl_out.mtu, 1500u);
    EXPECT_EQ(nl_out.speed_mbps, 1000u);
    nl_in.mtu = 40u;
    EXPECT_EQ(pl_net_link_state_encode(&nl_in, nlbuf, sizeof(nlbuf)), PL_CSTATUS_INVALID_ARG);

    PlUsbDetachPayload ud_in = {2u, {0, 0, 0}, PL_USB_DETACH_FLAG_SURPRISE}, ud_out = {0, {0, 0, 0}, 0u};
    uint8_t udbuf[PL_USB_DETACH_SIZE];
    EXPECT_EQ(pl_usb_detach_encode(&ud_in, udbuf, sizeof(udbuf)), PL_CSTATUS_OK);
    EXPECT_EQ(pl_usb_detach_decode(udbuf, sizeof(udbuf), &ud_out), PL_CSTATUS_OK);
    EXPECT_EQ(ud_out.port_index, 2u);
    EXPECT_EQ(ud_out.flags, PL_USB_DETACH_FLAG_SURPRISE);

    PlUsbStallPayload us_in = {0x81u, 1u, 0u, 0u}, us_out = {0u, 0u, 0u, 0u};
    uint8_t usbuf[PL_USB_STALL_SIZE];
    EXPECT_EQ(pl_usb_stall_encode(&us_in, usbuf, sizeof(usbuf)), PL_CSTATUS_OK);
    EXPECT_EQ(pl_usb_stall_decode(usbuf, sizeof(usbuf), &us_out), PL_CSTATUS_OK);
    EXPECT_EQ(us_out.endpoint_address, 0x81u);
    EXPECT_EQ(us_out.stalled, 1u);

    /* Non-canonical boolean/reserved wire bytes must be rejected for bijective round-trip */
    uint8_t nc_nl[PL_NET_LINK_STATE_SIZE];
    memcpy(nc_nl, nlbuf, sizeof(nc_nl));
    nc_nl[0] = 2u;
    EXPECT_EQ(pl_net_link_state_decode(nc_nl, sizeof(nc_nl), &nl_out), PL_CSTATUS_INVALID_ARG);
    memcpy(nc_nl, nlbuf, sizeof(nc_nl));
    nc_nl[2] = 0xAAu;
    EXPECT_EQ(pl_net_link_state_decode(nc_nl, sizeof(nc_nl), &nl_out), PL_CSTATUS_INVALID_ARG);

    uint8_t nc_ud[PL_USB_DETACH_SIZE];
    memcpy(nc_ud, udbuf, sizeof(nc_ud));
    nc_ud[1] = 0xFFu;
    EXPECT_EQ(pl_usb_detach_decode(nc_ud, sizeof(nc_ud), &ud_out), PL_CSTATUS_INVALID_ARG);

    uint8_t nc_us[PL_USB_STALL_SIZE];
    memcpy(nc_us, usbuf, sizeof(nc_us));
    nc_us[1] = 2u;
    EXPECT_EQ(pl_usb_stall_decode(nc_us, sizeof(nc_us), &us_out), PL_CSTATUS_INVALID_ARG);

    /* RFC 3629 Table 3-7 UTF-8 test vectors */
    const uint8_t u_valid_2[] = {0xC3u, 0xA9u};                         /* U+00E9 */
    const uint8_t u_valid_3[] = {0xE2u, 0x82u, 0xACu};                  /* U+20AC */
    const uint8_t u_valid_4[] = {0xF0u, 0x9Fu, 0x9Au, 0x80u};           /* U+1F680 */
    const uint8_t u_overlong_2[] = {0xC0u, 0x80u};                      /* overlong NUL */
    const uint8_t u_overlong_3[] = {0xE0u, 0x80u, 0xAFu};               /* overlong '/' */
    const uint8_t u_overlong_4[] = {0xF0u, 0x80u, 0x80u, 0xAFu};        /* overlong '/' */
    const uint8_t u_surrogate[]  = {0xEDu, 0xA0u, 0x80u};               /* U+D800 */
    const uint8_t u_above_max[]  = {0xF4u, 0x90u, 0x80u, 0x80u};        /* U+110000 */
    const uint8_t u_c1_ctrl[]    = {0xC2u, 0x85u};                      /* U+0085 C1 */
    const uint8_t u_trunc_3[]    = {0xE2u, 0x82u};                      /* truncated 3-byte */
    const uint8_t u_lone_cont[]  = {0x80u};                             /* stray continuation */

    EXPECT_EQ(pl_validate_bounded_str(u_valid_2, sizeof(u_valid_2), 16u, false), PL_CSTATUS_OK);
    EXPECT_EQ(pl_validate_bounded_str(u_valid_3, sizeof(u_valid_3), 16u, false), PL_CSTATUS_OK);
    EXPECT_EQ(pl_validate_bounded_str(u_valid_4, sizeof(u_valid_4), 16u, false), PL_CSTATUS_OK);
    EXPECT_EQ(pl_validate_bounded_str(u_overlong_2, sizeof(u_overlong_2), 16u, false), PL_CSTATUS_INVALID_ARG);
    EXPECT_EQ(pl_validate_bounded_str(u_overlong_3, sizeof(u_overlong_3), 16u, false), PL_CSTATUS_INVALID_ARG);
    EXPECT_EQ(pl_validate_bounded_str(u_overlong_4, sizeof(u_overlong_4), 16u, false), PL_CSTATUS_INVALID_ARG);
    EXPECT_EQ(pl_validate_bounded_str(u_surrogate, sizeof(u_surrogate), 16u, false), PL_CSTATUS_INVALID_ARG);
    EXPECT_EQ(pl_validate_bounded_str(u_above_max, sizeof(u_above_max), 16u, false), PL_CSTATUS_INVALID_ARG);
    EXPECT_EQ(pl_validate_bounded_str(u_c1_ctrl, sizeof(u_c1_ctrl), 16u, false), PL_CSTATUS_INVALID_ARG);
    EXPECT_EQ(pl_validate_bounded_str(u_trunc_3, sizeof(u_trunc_3), 16u, false), PL_CSTATUS_INVALID_ARG);
    EXPECT_EQ(pl_validate_bounded_str(u_lone_cont, sizeof(u_lone_cont), 16u, false), PL_CSTATUS_INVALID_ARG);
}

int main(void) {
    test_crc32_and_checked_math();
    test_hello_vector_and_negotiation();
    test_frame_roundtrip_and_corruption();
    test_family_payload_codecs();
    test_ioctl_codes_unconditional();
    test_additional_payloads_and_utf8();

    if (g_failures > 0) {
        fprintf(stderr, "CONTRACT CONFORMANCE FAILED: %d failures\n", g_failures);
        return 1;
    }
    printf("PeripheralLink-Contract 0.1.1 conformance passed (wire PLK1 v%u.%u, all vectors verified).\n",
           PL_CONTRACT_VERSION_MAJOR, PL_CONTRACT_VERSION_MINOR);
    return 0;
}
