#ifndef PL_CONTRACT_DEFS_H
#define PL_CONTRACT_DEFS_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Canonical contract identity & bounds */
#define PL_CONTRACT_MAGIC            UINT32_C(0x504C4B31) /* "PLK1" */
#define PL_CONTRACT_VERSION_MAJOR    UINT16_C(1)
#define PL_CONTRACT_VERSION_MINOR    UINT16_C(0)
#define PL_CONTRACT_HEADER_SIZE      UINT16_C(64)
#define PL_CONTRACT_MAX_PAYLOAD      UINT32_C(1048576)    /* 1 MiB hard cap */
#define PL_CONTRACT_MAX_DEADLINE_MS  UINT32_C(300000)     /* 5 minute hard cap */
#define PL_CONTRACT_MAX_NAME_BYTES   UINT32_C(128)
#define PL_CONTRACT_MAX_PATH_BYTES   UINT32_C(256)
#define PL_CONTRACT_MAX_ETH_FRAME    UINT32_C(9022)

/* Frame flags */
#define PL_CFLAG_RESPONSE            UINT16_C(0x0001)
#define PL_CFLAG_EVENT               UINT16_C(0x0002)
#define PL_CFLAG_CANCEL              UINT16_C(0x0004)
#define PL_CFLAG_TRUNCATED           UINT16_C(0x0008)
#define PL_CFLAG_VALID_MASK          UINT16_C(0x000F)

/* Capability bitmask flags (negotiated during HELLO) */
#define PL_CCAP_SERIAL               UINT64_C(0x0000000000000001)
#define PL_CCAP_USB                  UINT64_C(0x0000000000000002)
#define PL_CCAP_PARALLEL             UINT64_C(0x0000000000000004)
#define PL_CCAP_BLUETOOTH            UINT64_C(0x0000000000000008)
#define PL_CCAP_NETWORK              UINT64_C(0x0000000000000010)
#define PL_CCAP_WIFI                 UINT64_C(0x0000000000000020)
#define PL_CCAP_FAULT_INJECT         UINT64_C(0x0000000000000100)
#define PL_CCAP_CANCEL               UINT64_C(0x0000000000000200)
#define PL_CCAP_EVENTS               UINT64_C(0x0000000000000400)
#define PL_CCAP_EXTENSIONS           UINT64_C(0x0000000000000800)

/* Namespaced interface family IDs */
typedef enum PlContractFamily {
    PL_FAMILY_CONTROL       = 0x0000,
    PL_FAMILY_SERIAL        = 0x0001,
    PL_FAMILY_USB           = 0x0002,
    PL_FAMILY_PARALLEL      = 0x0003,
    PL_FAMILY_BLUETOOTH     = 0x0004,
    PL_FAMILY_NETWORK       = 0x0005,
    PL_FAMILY_WIFI          = 0x0006,
    PL_FAMILY_EXTENSION_MIN = 0x8000,
    PL_FAMILY_EXTENSION_MAX = 0xFFFE
} PlContractFamily;

/* Control operations (PL_FAMILY_CONTROL) */
typedef enum PlControlOp {
    PL_OP_HELLO         = 0x0001,
    PL_OP_PING          = 0x0002,
    PL_OP_CANCEL        = 0x0003,
    PL_OP_DEVICE_CREATE = 0x0004,
    PL_OP_DEVICE_REMOVE = 0x0005,
    PL_OP_DEVICE_LIST   = 0x0006,
    PL_OP_QUERY_CAPS    = 0x0007,
    PL_OP_FAULT_INJECT  = 0x0008,
    PL_OP_SESSION_CLOSE = 0x0009
} PlControlOp;

/* Serial operations (PL_FAMILY_SERIAL) */
typedef enum PlSerialOp {
    PL_SERIAL_OP_SET_LINE_CODING = 0x0001,
    PL_SERIAL_OP_GET_LINE_CODING = 0x0002,
    PL_SERIAL_OP_SET_MODEM_LINES = 0x0003,
    PL_SERIAL_OP_GET_MODEM_LINES = 0x0004,
    PL_SERIAL_OP_TX_DATA         = 0x0005,
    PL_SERIAL_OP_RX_DATA         = 0x0006,
    PL_SERIAL_OP_INJECT_ERROR    = 0x0007,
    PL_SERIAL_OP_DRAIN           = 0x0008,
    PL_SERIAL_OP_PURGE           = 0x0009
} PlSerialOp;

/* Serial modem line bits */
#define PL_MODEM_DTR                 UINT32_C(0x0001)
#define PL_MODEM_RTS                 UINT32_C(0x0002)
#define PL_MODEM_CTS                 UINT32_C(0x0004)
#define PL_MODEM_DSR                 UINT32_C(0x0008)
#define PL_MODEM_DCD                 UINT32_C(0x0010)
#define PL_MODEM_RI                  UINT32_C(0x0020)
#define PL_MODEM_BREAK               UINT32_C(0x0040)

/* Serial line error bits */
#define PL_SERERR_FRAMING            UINT32_C(0x0001)
#define PL_SERERR_PARITY             UINT32_C(0x0002)
#define PL_SERERR_OVERRUN            UINT32_C(0x0004)
#define PL_SERERR_BREAK              UINT32_C(0x0008)

/* USB operations (PL_FAMILY_USB) */
typedef enum PlUsbOp {
    PL_USB_OP_ATTACH_DEVICE = 0x0001,
    PL_USB_OP_DETACH_DEVICE = 0x0002,
    PL_USB_OP_SUBMIT_URB    = 0x0003,
    PL_USB_OP_COMPLETE_URB  = 0x0004,
    PL_USB_OP_SET_STALL     = 0x0005,
    PL_USB_OP_CLEAR_STALL   = 0x0006,
    PL_USB_OP_BUS_RESET     = 0x0007
} PlUsbOp;

typedef enum PlUsbTransferType {
    PL_USB_XFER_CONTROL   = 0,
    PL_USB_XFER_ISOCH     = 1,
    PL_USB_XFER_BULK      = 2,
    PL_USB_XFER_INTERRUPT = 3
} PlUsbTransferType;

/* Parallel operations (PL_FAMILY_PARALLEL) */
typedef enum PlParallelOp {
    PL_PAR_OP_WRITE_FORWARD     = 0x0001,
    PL_PAR_OP_READ_REVERSE      = 0x0002,
    PL_PAR_OP_SET_STATUS_LINES  = 0x0003,
    PL_PAR_OP_GET_CONTROL_LINES = 0x0004,
    PL_PAR_OP_NEGOTIATE_MODE    = 0x0005
} PlParallelOp;

#define PL_PAR_STATUS_BUSY           UINT8_C(0x80)
#define PL_PAR_STATUS_ACK            UINT8_C(0x40)
#define PL_PAR_STATUS_PAPER_OUT      UINT8_C(0x20)
#define PL_PAR_STATUS_SELECT         UINT8_C(0x10)
#define PL_PAR_STATUS_NO_FAULT       UINT8_C(0x08)

/* Bluetooth operations (PL_FAMILY_BLUETOOTH) */
typedef enum PlBluetoothOp {
    PL_BT_OP_HCI_PACKET    = 0x0001,
    PL_BT_OP_GATT_EVENT    = 0x0002,
    PL_BT_OP_PAIRING_STATE = 0x0003,
    PL_BT_OP_RFCOMM_DATA   = 0x0004
} PlBluetoothOp;

/* Network & Wi-Fi operations */
typedef enum PlNetworkOp {
    PL_NET_OP_SET_LINK_STATE = 0x0001,
    PL_NET_OP_SET_IMPAIRMENT = 0x0002,
    PL_NET_OP_FRAME_TX       = 0x0003,
    PL_NET_OP_FRAME_RX       = 0x0004
} PlNetworkOp;

typedef enum PlWifiOp {
    PL_WIFI_OP_SET_SCAN_TABLE = 0x0001,
    PL_WIFI_OP_ASSOC_EVENT    = 0x0002,
    PL_WIFI_OP_SET_RSSI       = 0x0003
} PlWifiOp;

#ifdef __cplusplus
}
#endif

#endif /* PL_CONTRACT_DEFS_H */
