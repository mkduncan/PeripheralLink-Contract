#include <stdint.h>
#include <stddef.h>
#include "pl_contract/pl_contract_wire.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    PlContractHeader hdr;
    const uint8_t* payload = NULL;
    size_t payload_len = 0;

    if (pl_contract_validate_frame(data, size, &hdr, &payload, &payload_len) == PL_CSTATUS_OK) {
        uint8_t reenc[PL_CONTRACT_HEADER_SIZE + 512];
        size_t written = 0;
        if (payload_len <= 512u) {
            (void)pl_contract_encode_frame(&hdr, payload, payload_len, reenc, sizeof(reenc), &written);
        }
    }

    PlHelloPayload h1, h2, h3;
    if (pl_hello_decode(data, size, &h1) == PL_CSTATUS_OK) {
        h2 = h1;
        (void)pl_contract_negotiate(&h1, &h2, &h3);
    }

    PlCancelPayload cancel;
    (void)pl_cancel_decode(data, size, &cancel);

    PlSerialLineCoding lc;
    (void)pl_serial_line_coding_decode(data, size, &lc);

    PlSerialModemLines ml;
    (void)pl_serial_modem_decode(data, size, &ml);

    PlUsbUrbHeader urb;
    (void)pl_usb_urb_header_decode(data, size, &urb);

    PlFaultInjectPayload fi;
    (void)pl_fault_inject_decode(data, size, &fi);

    PlNetImpairmentPayload ni;
    (void)pl_net_impairment_decode(data, size, &ni);

    (void)pl_validate_bounded_str(data, size, 128u, false);
    return 0;
}
