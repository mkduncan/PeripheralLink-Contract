#ifndef PL_CONTRACT_STATUS_H
#define PL_CONTRACT_STATUS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum PlContractStatus {
    PL_CSTATUS_OK                =  0,
    PL_CSTATUS_INVALID_ARG       = -1,
    PL_CSTATUS_BUFFER_TOO_SMALL  = -2,
    PL_CSTATUS_BAD_MAGIC         = -3,
    PL_CSTATUS_BAD_CHECKSUM      = -4,
    PL_CSTATUS_UNSUPPORTED_OP    = -5,
    PL_CSTATUS_NOT_FOUND         = -6,
    PL_CSTATUS_BUSY              = -7,
    PL_CSTATUS_VERSION_MISMATCH  = -8,
    PL_CSTATUS_TIMEOUT           = -9,
    PL_CSTATUS_CANCELLED         = -10,
    PL_CSTATUS_DEVICE_REMOVED    = -11,
    PL_CSTATUS_STALLED           = -12,
    PL_CSTATUS_PERMISSION_DENIED = -13,
    PL_CSTATUS_NO_MEMORY         = -14,
    PL_CSTATUS_OVERFLOW          = -15,
    PL_CSTATUS_IO_ERROR          = -16,
    PL_CSTATUS_DISCONNECTED      = -17
} PlContractStatus;

const char* pl_cstatus_name(int32_t status);

#ifdef __cplusplus
}
#endif

#endif /* PL_CONTRACT_STATUS_H */
