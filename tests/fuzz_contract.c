#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "pl_contract/pl_contract_wire.h"

static void assert_roundtrip(PlContractStatus st, const uint8_t* orig, const uint8_t* reenc, size_t n) {
    if (st != PL_CSTATUS_OK || memcmp(orig, reenc, n) != 0) {
        abort();
    }
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    PlContractHeader hdr;
    const uint8_t* payload = NULL;
    size_t payload_len = 0;

    if (pl_contract_validate_frame(data, size, &hdr, &payload, &payload_len) == PL_CSTATUS_OK) {
        static uint8_t reenc[PL_CONTRACT_HEADER_SIZE + 4096];
        size_t written = 0;
        if (payload_len <= 4096u) {
            PlContractStatus st = pl_contract_encode_frame(&hdr, payload, payload_len, reenc, sizeof(reenc), &written);
            if (st != PL_CSTATUS_OK || written != (size_t)PL_CONTRACT_HEADER_SIZE + payload_len ||
                memcmp(data, reenc, written) != 0) {
                abort();
            }
        }
    }

    PlHelloPayload h1, h2, h3;
    if (pl_hello_decode(data, size, &h1) == PL_CSTATUS_OK) {
        uint8_t enc[PL_HELLO_PAYLOAD_SIZE];
        assert_roundtrip(pl_hello_encode(&h1, enc, sizeof(enc)), data, enc, sizeof(enc));
        h2 = h1;
        (void)pl_contract_negotiate(&h1, &h2, &h3);
    }

    PlCancelPayload cancel;
    if (pl_cancel_decode(data, size, &cancel) == PL_CSTATUS_OK) {
        uint8_t enc[PL_CANCEL_PAYLOAD_SIZE];
        assert_roundtrip(pl_cancel_encode(&cancel, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlSerialLineCoding lc;
    if (pl_serial_line_coding_decode(data, size, &lc) == PL_CSTATUS_OK) {
        uint8_t enc[PL_SERIAL_LINE_CODING_SIZE];
        assert_roundtrip(pl_serial_line_coding_encode(&lc, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlSerialModemLines ml;
    if (pl_serial_modem_decode(data, size, &ml) == PL_CSTATUS_OK) {
        uint8_t enc[PL_SERIAL_MODEM_SIZE];
        assert_roundtrip(pl_serial_modem_encode(&ml, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlUsbUrbHeader urb;
    if (pl_usb_urb_header_decode(data, size, &urb) == PL_CSTATUS_OK) {
        uint8_t enc[PL_USB_URB_HEADER_SIZE];
        assert_roundtrip(pl_usb_urb_header_encode(&urb, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlFaultInjectPayload fi;
    if (pl_fault_inject_decode(data, size, &fi) == PL_CSTATUS_OK) {
        uint8_t enc[PL_FAULT_INJECT_SIZE];
        assert_roundtrip(pl_fault_inject_encode(&fi, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlNetImpairmentPayload ni;
    if (pl_net_impairment_decode(data, size, &ni) == PL_CSTATUS_OK) {
        uint8_t enc[PL_NET_IMPAIRMENT_SIZE];
        assert_roundtrip(pl_net_impairment_encode(&ni, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlPingPayload ping;
    if (pl_ping_decode(data, size, &ping) == PL_CSTATUS_OK) {
        uint8_t enc[PL_PING_PAYLOAD_SIZE];
        assert_roundtrip(pl_ping_encode(&ping, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlDeviceCreateReq dcreate;
    const uint8_t* dname = NULL;
    if (pl_device_create_decode(data, size, &dcreate, &dname) == PL_CSTATUS_OK) {
        uint8_t enc[PL_DEVICE_CREATE_FIXED_SIZE + PL_DEVICE_CREATE_MAX_NAME];
        size_t written = 0;
        PlContractStatus st = pl_device_create_encode(&dcreate, dname, enc, sizeof(enc), &written);
        if (st != PL_CSTATUS_OK || written != (size_t)PL_DEVICE_CREATE_FIXED_SIZE + (size_t)dcreate.name_len ||
            memcmp(data, enc, written) != 0) {
            abort();
        }
    }

    PlDeviceRemoveReq dremove;
    if (pl_device_remove_decode(data, size, &dremove) == PL_CSTATUS_OK) {
        uint8_t enc[PL_DEVICE_REMOVE_SIZE];
        assert_roundtrip(pl_device_remove_encode(&dremove, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlNetLinkStatePayload nls;
    if (pl_net_link_state_decode(data, size, &nls) == PL_CSTATUS_OK) {
        uint8_t enc[PL_NET_LINK_STATE_SIZE];
        assert_roundtrip(pl_net_link_state_encode(&nls, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlUsbDetachPayload udet;
    if (pl_usb_detach_decode(data, size, &udet) == PL_CSTATUS_OK) {
        uint8_t enc[PL_USB_DETACH_SIZE];
        assert_roundtrip(pl_usb_detach_encode(&udet, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    PlUsbStallPayload ust;
    if (pl_usb_stall_decode(data, size, &ust) == PL_CSTATUS_OK) {
        uint8_t enc[PL_USB_STALL_SIZE];
        assert_roundtrip(pl_usb_stall_encode(&ust, enc, sizeof(enc)), data, enc, sizeof(enc));
    }

    (void)pl_validate_bounded_str(data, size, 128u, false);
    (void)pl_validate_bounded_str(data, size, 128u, true);
    return 0;
}
