#ifndef PL_CONTRACT_IOCTL_H
#define PL_CONTRACT_IOCTL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Platform IOCTL & Generic Netlink bindings carrying serialized PLK1 frames.
 * All Windows IOCTLs use METHOD_BUFFERED to prevent TOCTOU shared-memory attacks.
 */

#define PL_WIN_DEVICE_TYPE       0x00008022u
#define PL_WIN_FUNC_TRANSACT     0x800u
#define PL_WIN_FUNC_POLL_EVENT   0x801u
#define PL_WIN_FUNC_CANCEL_ALL   0x802u

#if defined(_WIN32) && defined(CTL_CODE)
#define IOCTL_PL_TRANSACT   CTL_CODE(PL_WIN_DEVICE_TYPE, PL_WIN_FUNC_TRANSACT,   METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)
#define IOCTL_PL_POLL_EVENT CTL_CODE(PL_WIN_DEVICE_TYPE, PL_WIN_FUNC_POLL_EVENT, METHOD_BUFFERED, FILE_READ_DATA)
#define IOCTL_PL_CANCEL_ALL CTL_CODE(PL_WIN_DEVICE_TYPE, PL_WIN_FUNC_CANCEL_ALL, METHOD_BUFFERED, FILE_WRITE_DATA)
#endif

/* Windows device interface GUIDs (fixed v4-formatted GUIDs for PeripheralLink Virtualization) */
/* {7A4E2F10-9C3B-4D8E-A512-6F8B1C4D9E01} — Control plane */
#define PL_GUID_CONTROL_STR   "{7A4E2F10-9C3B-4D8E-A512-6F8B1C4D9E01}"
/* {7A4E2F10-9C3B-4D8E-A512-6F8B1C4D9E02} — Virtual Serial hub */
#define PL_GUID_VSERIAL_STR   "{7A4E2F10-9C3B-4D8E-A512-6F8B1C4D9E02}"
/* {7A4E2F10-9C3B-4D8E-A512-6F8B1C4D9E03} — Virtual USB UdeCx controller */
#define PL_GUID_VUSB_STR      "{7A4E2F10-9C3B-4D8E-A512-6F8B1C4D9E03}"
/* {7A4E2F10-9C3B-4D8E-A512-6F8B1C4D9E04} — Virtual Network adapter */
#define PL_GUID_VNET_STR      "{7A4E2F10-9C3B-4D8E-A512-6F8B1C4D9E04}"

/* Linux Generic Netlink & char-device ioctl bindings */
#define PL_GENL_FAMILY_NAME   "peripherallink"
#define PL_GENL_VERSION       1u
#define PL_GENL_CMD_FRAME     1u
#define PL_GENL_CMD_EVENT     2u
#define PL_GENL_ATTR_FRAME    1u

#define PL_LINUX_IOCTL_MAGIC  'P'
#define PL_LINUX_IOCTL_NR_TRANSACT 0x01u

#ifdef __cplusplus
}
#endif

#endif /* PL_CONTRACT_IOCTL_H */
