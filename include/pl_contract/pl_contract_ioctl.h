#ifndef PL_CONTRACT_IOCTL_H
#define PL_CONTRACT_IOCTL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Platform IOCTL & Generic Netlink bindings carrying serialized PLK1 frames.
 * All Windows IOCTLs use METHOD_BUFFERED (0) with FILE_READ_DATA | FILE_WRITE_DATA (3)
 * per spec/contract-spec.md Section 6 to prevent TOCTOU shared-memory attacks.
 *
 * Numeric IOCTL codes are defined unconditionally using the documented Windows
 * CTL_CODE bit layout so driver translation units never depend on whether
 * <ntddk.h>/<winioctl.h> was included before or after this header.
 */

#define PL_WIN_DEVICE_TYPE         0x00008022u
#define PL_WIN_FUNC_TRANSACT       0x800u
#define PL_WIN_FUNC_POLL_EVENT     0x801u
#define PL_WIN_FUNC_CANCEL_ALL     0x802u
#define PL_WIN_METHOD_BUFFERED     0u
#define PL_WIN_ACCESS_RW           3u /* FILE_READ_DATA (1) | FILE_WRITE_DATA (2) */

#define PL_WIN_CTL_CODE(dev_type, func, method, access) \
    (((uint32_t)(dev_type) << 16) | ((uint32_t)(access) << 14) | ((uint32_t)(func) << 2) | (uint32_t)(method))

#define PL_IOCTL_TRANSACT_CODE     PL_WIN_CTL_CODE(PL_WIN_DEVICE_TYPE, PL_WIN_FUNC_TRANSACT,   PL_WIN_METHOD_BUFFERED, PL_WIN_ACCESS_RW)
#define PL_IOCTL_POLL_EVENT_CODE   PL_WIN_CTL_CODE(PL_WIN_DEVICE_TYPE, PL_WIN_FUNC_POLL_EVENT, PL_WIN_METHOD_BUFFERED, PL_WIN_ACCESS_RW)
#define PL_IOCTL_CANCEL_ALL_CODE   PL_WIN_CTL_CODE(PL_WIN_DEVICE_TYPE, PL_WIN_FUNC_CANCEL_ALL, PL_WIN_METHOD_BUFFERED, PL_WIN_ACCESS_RW)

#define IOCTL_PL_TRANSACT          PL_IOCTL_TRANSACT_CODE
#define IOCTL_PL_POLL_EVENT        PL_IOCTL_POLL_EVENT_CODE
#define IOCTL_PL_CANCEL_ALL        PL_IOCTL_CANCEL_ALL_CODE

#if defined(_WIN32) && defined(CTL_CODE) && defined(METHOD_BUFFERED) && defined(FILE_READ_DATA) && defined(FILE_WRITE_DATA)
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Static_assert(IOCTL_PL_TRANSACT == CTL_CODE(PL_WIN_DEVICE_TYPE, PL_WIN_FUNC_TRANSACT, METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA),
               "IOCTL_PL_TRANSACT must match Windows CTL_CODE layout");
_Static_assert(IOCTL_PL_POLL_EVENT == CTL_CODE(PL_WIN_DEVICE_TYPE, PL_WIN_FUNC_POLL_EVENT, METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA),
               "IOCTL_PL_POLL_EVENT must match Windows CTL_CODE layout");
_Static_assert(IOCTL_PL_CANCEL_ALL == CTL_CODE(PL_WIN_DEVICE_TYPE, PL_WIN_FUNC_CANCEL_ALL, METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA),
               "IOCTL_PL_CANCEL_ALL must match Windows CTL_CODE layout");
#endif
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

/* Linux Generic Netlink & char-device ioctl bindings (reserved; no Linux kmod implemented yet) */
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
