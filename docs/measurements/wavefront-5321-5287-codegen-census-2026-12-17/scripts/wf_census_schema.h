// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Shared binary dump schema (WFC1) for pre-build census of buster#5321 and buster#5287.
#ifndef BUSTER_WF_CENSUS_SCHEMA_H
#define BUSTER_WF_CENSUS_SCHEMA_H

#include <stdint.h>

#define WFC_MAGIC UINT32_C(0x31434657) /* "WFC1" */
#define WFC_VERSION UINT32_C(1)

enum WfcRecType
{
    WFC_REC_UNIT_BEGIN = 1,
    WFC_REC_UNIT_END = 2,
    WFC_REC_FUNC_BEGIN = 3,
    WFC_REC_FUNC_END = 4,
    WFC_REC_LOCAL_SLOT = 5,
    WFC_REC_FLUSH = 6,
    WFC_REC_COPY_ZERO = 7,
    WFC_REC_INIT_MEM_SPAN = 8,
    WFC_REC_RAW_RELOC = 9,
    WFC_REC_TILE_PATCH = 10,
};

enum WfcLocFlags
{
    WFC_LOC_SCALAR = 1u << 0,
    WFC_LOC_NESTED_OR_PAREN = 1u << 1,
    WFC_LOC_FOR_PAREN = 1u << 2,
    WFC_LOC_ADDR_TAKEN = 1u << 3,
    WFC_LOC_IS_PTR = 1u << 4,
    WFC_LOC_PROMOTED_STOCK = 1u << 5,
    WFC_LOC_5300_FREE_AT_DECL = 1u << 6,
    WFC_LOC_IS_WARM = 1u << 7,
    WFC_LOC_IS_PARAM = 1u << 8,
};

enum WfcCzKind
{
    WFC_CZ_ZERO_DECL = 0,
    WFC_CZ_ZERO_CLIT = 1,
    WFC_CZ_COPY_REP_MOVSB = 2,
    WFC_CZ_COPY_ASSIGN_INLINE = 3,
    WFC_CZ_COPY_LOCAL_INIT_INLINE = 4,
    WFC_CZ_COPY_CALL_ARG_INLINE = 5,
    WFC_CZ_COPY_LDOUBLE = 6,
    WFC_CZ_COPY_I128 = 7,
};

enum WfcCzSubsite
{
    WFC_SUB_NONE = 0,
    WFC_SUB_VA_COPY = 1,
    WFC_SUB_VA_ARG = 2,
    WFC_SUB_VEC_TO_SLOT = 3,
    WFC_SUB_VEC_ARG = 4,
    WFC_SUB_CALL_STACK_ARG = 5,
    WFC_SUB_CALL_ARG_SLOT = 6,
    WFC_SUB_ASSIGN_AGG = 7,
    WFC_SUB_INIT_LOCAL_MEM = 8,
    WFC_SUB_LOCAL_DECL_LOOP = 9,
    WFC_SUB_LOCAL_STRUCT_INIT = 10,
    WFC_SUB_RETURN_SRET = 11,
};

typedef struct WfcFileHdr
{
    uint32_t magic;
    uint32_t version;
} WfcFileHdr;

typedef struct WfcRecHdr
{
    uint32_t type;
    uint32_t payload_bytes;
} WfcRecHdr;

typedef struct WfcUnitBegin
{
    uint32_t unit_id;
    uint32_t path_len;
} WfcUnitBegin;

typedef struct WfcUnitEnd
{
    uint32_t unit_id;
    uint32_t failed;
    uint32_t text_used;
    uint32_t reserved;
    uint64_t total_mops;
} WfcUnitEnd;

typedef struct WfcFuncBegin
{
    uint32_t fn_uid;
    uint32_t fn_start_lbl;
    uint32_t epilogue_label;
    uint32_t used_callee;
    uint32_t param_next_callee;
    uint32_t fn_gen;
    uint32_t prolog_mc;
    uint32_t name_len;
    uint64_t mop_start_global;
} WfcFuncBegin;

typedef struct WfcFuncEnd
{
    uint32_t fn_uid;
    uint32_t fn_end_lbl;
    uint32_t ep_used_callee;
    uint32_t fn_next_callee;
    uint32_t prolog_buffered;
    uint32_t total_below_rbp;
    uint64_t epilog_mop_global;
    uint64_t mop_end_global;
} WfcFuncEnd;

typedef struct WfcLocalSlot
{
    uint32_t fn_uid;
    int32_t slot_off;
    uint32_t byte_size;
    uint32_t flags;
} WfcLocalSlot;

typedef struct WfcFlush
{
    uint32_t flush_id;
    uint32_t mop_count;
    uint32_t text_start;
    uint32_t reserved;
    uint64_t global_mop_base;
} WfcFlush;

typedef struct WfcCopyZero
{
    uint32_t fn_uid;
    uint8_t kind;
    uint8_t subsite;
    uint8_t dst_base;
    uint8_t src_base;
    int32_t dst_disp;
    int32_t src_disp;
    uint32_t raw_nbytes;
    uint32_t eff_nbytes;
    uint64_t mop_start_global;
    uint64_t mop_end_global;
    uint32_t path_taken;
    uint32_t reserved;
} WfcCopyZero;

typedef struct WfcInitMemSpan
{
    uint32_t fn_uid;
    int32_t base_slot;
    uint32_t total_bytes;
    uint32_t reserved;
    uint64_t mop_start_global;
    uint64_t mop_end_global;
} WfcInitMemSpan;

typedef struct WfcRawReloc
{
    uint32_t fn_uid;
    uint32_t nbytes;
    uint32_t text_off;
    uint32_t reserved;
} WfcRawReloc;

typedef struct WfcTilePatch
{
    uint32_t label_count;
    uint32_t patch_count;
    uint32_t text_used;
    uint32_t reserved;
} WfcTilePatch;

#endif
