#ifndef WF_CENSUS_WIRE_H
#define WF_CENSUS_WIRE_H

#include <stdint.h>

#define WF_WIRE_MAGIC 0x31534657u /* "WFS1" */
#define WF_WIRE_MAX_PAYLOAD (4u << 20)
#define WF_WIRE_MAX_ARGC 4096u

#define WF_REQ_COMPILE 0u
#define WF_REQ_PING    1u
#define WF_REQ_STOP    2u

#define WF_FLAG_KEEPALIVE (1u << 0)
#define WF_FLAG_HAS_MEMFD (1u << 1)
#define WF_FLAG_STATX_VAL (1u << 2)
#define WF_FLAG_NO_WRITE  (1u << 3)

typedef struct WfWireReq
{
    uint32_t magic;
    uint32_t kind;
    uint32_t flags;
    uint32_t argc;
    uint32_t payload_bytes;
    uint32_t reserved;
} WfWireReq;

typedef struct WfWireResp
{
    uint32_t magic;
    int32_t exit_code;
    uint32_t stderr_bytes;
    uint32_t elf_bytes;
    uint64_t compile_ns;
    uint64_t write_ns;
    uint64_t reset_ns;
    uint64_t statx_ns;
} WfWireResp;

#endif
