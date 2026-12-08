#ifndef PL_CONFORMANCE_VECTORS_H
#define PL_CONFORMANCE_VECTORS_H

#include <stdint.h>
#include <stddef.h>

/*
 * Canonical binary conformance vectors for PeripheralLink-Contract (PLK1 wire major v1, package v0.1.0).
 * Any independent implementation (Windows WDF, Linux kernel, C++23 SDK)
 * MUST produce identical bytes for valid vectors and reject invalid vectors
 * with the exact expected PlContractStatus codes.
 */

/* Standard IEEE 802.3 CRC-32 check vector: "123456789" -> 0xCBF43926 */
static const uint8_t PL_VEC_CRC32_INPUT[9] = {'1','2','3','4','5','6','7','8','9'};
static const uint32_t PL_VEC_CRC32_EXPECTED = UINT32_C(0xCBF43926);

/* Golden PL_OP_HELLO payload (24 bytes):
 * min_major=1, max_major=1, preferred_minor=0, reserved=0,
 * max_payload=65536 (0x00010000), fidelity=3, caps=0x000000000000033F
 */
static const uint8_t PL_VEC_HELLO_BYTES[24] = {
    0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00,
    0x3F, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

/* Golden PL_SERIAL_OP_SET_LINE_CODING payload (16 bytes):
 * 115200 baud (0x0001C200), 8 data bits, 0 (1 stop), 0 (none), 1 (RTS/CTS), flags=0, resv=0
 */
static const uint8_t PL_VEC_SERIAL_115200_8N1_RTSCTS[16] = {
    0x00, 0xC2, 0x01, 0x00, 0x08, 0x00, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

#endif /* PL_CONFORMANCE_VECTORS_H */
