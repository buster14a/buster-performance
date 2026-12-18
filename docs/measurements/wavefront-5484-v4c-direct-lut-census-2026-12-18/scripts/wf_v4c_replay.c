// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone 9700X trace-replay microbenchmark for buster14a/buster#5484 Census V4-C:
// Arm 1 (Stock 64 KiB mops[] ring + 16-wide AVX-512 wf_encode_flush post-#5239)
// vs Arm 2 (Direct-to-x86 64-bit Template LUT: unpacked steelman, branchless-fl,
// no-trim sensitivity, fixed-floor theoretical lower bound, and out-of-line L1I-safe call).
#define _GNU_SOURCE
#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

#define BUSTER_LIKELY(x) __builtin_expect(!!(x), 1)
#define BUSTER_UNLIKELY(x) __builtin_expect(!!(x), 0)

#define WF_MOP_RING_CAP 8192u
#define WF_MOP_FLUSH_AT 6144u
#define WF_MOP_MID_FLUSH_AT (WF_MOP_RING_CAP - 256u)
#define WF_MAX_LABELS 65536u
#define WF_MAX_PATCHES 131072u
#define WF_MAX_RELOCS 524288u
#define WF_TEXT_CAP (16u << 20)

#define R_X86_64_PC32 2u
#define R_X86_64_PLT32 4u
#define WF_SH_RODATA 2u

#define WF_MOP_FLAG_RELOC 1u
#define WF_MOP_FLAG_BRANCH 2u
#define WF_MOP_FLAG_LABEL 4u
#define WF_MOP_FLAG_RAW 8u

enum WfReg
{
    WF_REG_RAX = 0, WF_REG_RCX = 1, WF_REG_RDX = 2, WF_REG_RBX = 3,
    WF_REG_RSP = 4, WF_REG_RBP = 5, WF_REG_RSI = 6, WF_REG_RDI = 7,
    WF_REG_R8 = 8,  WF_REG_R9 = 9,  WF_REG_R10 = 10, WF_REG_R11 = 11,
    WF_REG_R12 = 12, WF_REG_R13 = 13, WF_REG_R14 = 14, WF_REG_R15 = 15,
};

enum WfMopOp
{
    WF_MOP_NOP = 0, WF_MOP_LABEL = 1, WF_MOP_RET = 2, WF_MOP_LEAVE_RET = 3,
    WF_MOP_PUSH_R = 4, WF_MOP_POP_R = 5, WF_MOP_MOV_RR = 6, WF_MOP_ADD_RR = 7,
    WF_MOP_SUB_RR = 8, WF_MOP_AND_RR = 9, WF_MOP_OR_RR = 10, WF_MOP_XOR_RR = 11,
    WF_MOP_CMP_RR = 12, WF_MOP_TEST_RR = 13, WF_MOP_IMUL_RR = 14, WF_MOP_NEG_R = 15,
    WF_MOP_NOT_R = 16, WF_MOP_SHL_CL = 17, WF_MOP_SHR_CL = 18, WF_MOP_SAR_CL = 19,
    WF_MOP_SHL_RI = 20, WF_MOP_SHR_RI = 21, WF_MOP_SAR_RI = 22, WF_MOP_MOV_RI32 = 23,
    WF_MOP_ADD_RI = 24, WF_MOP_SUB_RI = 25, WF_MOP_AND_RI = 26, WF_MOP_OR_RI = 27,
    WF_MOP_XOR_RI = 28, WF_MOP_CMP_RI = 29, WF_MOP_LOAD_DISP = 30, WF_MOP_LOAD_DISP8U = 31,
    WF_MOP_LOAD_DISP8S = 32, WF_MOP_LOAD_DISP16U = 33, WF_MOP_LOAD_DISP16S = 34, WF_MOP_LOAD_DISP32S = 35,
    WF_MOP_STORE_DISP = 36, WF_MOP_STORE_DISP8 = 37, WF_MOP_STORE_DISP16 = 38, WF_MOP_LEA_DISP = 39,
    WF_MOP_LEA_RIP = 40, WF_MOP_LOAD_RIP = 41, WF_MOP_STORE_RIP = 42, WF_MOP_ADD_MEM = 43,
    WF_MOP_SUB_MEM = 44, WF_MOP_AND_MEM = 45, WF_MOP_OR_MEM = 46, WF_MOP_XOR_MEM = 47,
    WF_MOP_CMP_MEM = 48, WF_MOP_CDQ_IDIV = 49, WF_MOP_XOR_DIV = 50, WF_MOP_SETCC = 51,
    WF_MOP_JCC_REL32 = 52, WF_MOP_JMP_REL32 = 53, WF_MOP_CALL_REL32 = 54, WF_MOP_CALL_REG = 55,
    WF_MOP_MOVSXD_RR = 56, WF_MOP_LEA_SIB = 57, WF_MOP_ADD_MI8 = 58, WF_MOP_MOVZX8_RR = 59,
    WF_MOP_MOVSX8_RR = 60, WF_MOP_MOVZX16_RR = 61, WF_MOP_MOVSX16_RR = 62, WF_MOP_IMUL_RI = 63,
};

enum WfV4cEvKind
{
    WF_V4C_EV_MOP = 0,
    WF_V4C_EV_PROLOG_BEGIN = 1,
    WF_V4C_EV_PROLOG_TRIM = 2,
    WF_V4C_EV_OVERWRITE_LAST = 3,
    WF_V4C_EV_RETARGET_JCC = 4,
    WF_V4C_EV_FLUSHED_SUB_PATCH = 5,
    WF_V4C_EV_RAW_RELOC = 6,
    WF_V4C_EV_TILE_PATCH = 7,
    WF_V4C_EV_MID_FLUSH = 8,
};

typedef struct WfTraceDiskRec
{
    uint64_t a;
    uint64_t b;
} WfTraceDiskRec;

typedef struct WfRawRelocAux
{
    uint8_t bytes[16];
    uint8_t n;
    uint8_t disp_off;
    uint16_t rtype;
    uint32_t sym_idx;
    int32_t addend;
} WfRawRelocAux;

// Fair unpacked 16-byte event stream: BOTH stock_unpacked and direct_* load the exact same unpacked operand fields!
typedef struct WfUnpackedEv
{
    uint8_t kind;
    uint8_t op;
    uint8_t sz;
    uint8_t dst;
    uint8_t src;
    uint8_t aux;
    uint8_t fl;
    uint8_t pad;
    int32_t imm;
    uint32_t aux_idx;
} WfUnpackedEv;

typedef struct WfCompactTrace
{
    uint64_t* evs;
    WfUnpackedEv* uevs;
    uint64_t* aux_b;
    WfRawRelocAux* raw_relocs;
    uint32_t ev_count;
    uint32_t mop_count;
    uint32_t aux_count;
    uint32_t raw_reloc_count;
} WfCompactTrace;

typedef struct WfBranchPatch
{
    uint32_t text_off;
    uint32_t label_id;
} WfBranchPatch;

typedef struct WfObjReloc
{
    uint32_t offset;
    uint32_t sym_idx;
    int32_t addend;
    uint32_t type;
} WfObjReloc;

typedef struct WfReplayState
{
    uint64_t mops[WF_MOP_RING_CAP] __attribute__((aligned(64)));
    uint32_t label_off[WF_MAX_LABELS + 16u] __attribute__((aligned(64)));
    uint32_t* fn_labels; // WF_MAX_LABELS + 16u entries so branchless append never overflows
    uint8_t* text;
    WfBranchPatch* patches;
    WfObjReloc* relocs;
    uint32_t mop_count;
    uint32_t text_used;
    uint32_t patch_count;
    uint32_t reloc_count;
    uint32_t flush_gen;
    uint32_t fn_start_mc;
    uint32_t fn_start_text;
    uint32_t fn_start_patch;
    uint32_t fn_start_reloc;
    uint32_t fn_label_cnt;
    uint32_t fn_used_callee;
    uint32_t fn_start_lbl;
    uint32_t fn_gen;
    uint32_t last_insn_len;
    uint32_t last_was_branch;
    uint64_t rpad_wasted_bytes;
} WfReplayState;

static inline uint64_t wf_mop_pack(uint32_t op, uint32_t sz, uint32_t dst, uint32_t src, uint32_t aux, uint32_t fl, int32_t imm32)
{
    const uint32_t lo = (op & 0x3fu) | ((sz & 3u) << 6) | ((dst & 0xfu) << 8) | ((src & 0xfu) << 12) |
                        ((aux & 0xfu) << 16) | ((fl & 0xfu) << 20);
    return (uint64_t)lo | ((uint64_t)(uint32_t)imm32 << 32);
}

// =========================================================================
// ARM 1: EXACT STOCK 16-WIDE AVX-512 wf_encode_flush (POST-#5239)
// =========================================================================
enum WfEncFmt
{
    WF_FMT_RR_SD = 0, WF_FMT_IMM32 = 1, WF_FMT_MEM_DS = 2,
    WF_FMT_CTRL = 3, WF_FMT_PUSHPOP = 4, WF_FMT_0F_DS = 5, WF_FMT_RARE = 6,
};
#define BUSTER_WF_LF(len, fmt) ((uint8_t)((len) | ((fmt) << 4) | (((fmt) >= WF_FMT_RARE) ? 0x80u : 0u)))

static const uint8_t wf_enc_lwfmt[64] __attribute__((aligned(64))) = {
    [WF_MOP_NOP] = BUSTER_WF_LF(0, WF_FMT_RR_SD),          [WF_MOP_LABEL] = BUSTER_WF_LF(0, WF_FMT_RR_SD),
    [WF_MOP_RET] = BUSTER_WF_LF(1, WF_FMT_CTRL),           [WF_MOP_LEAVE_RET] = BUSTER_WF_LF(2, WF_FMT_CTRL),
    [WF_MOP_PUSH_R] = BUSTER_WF_LF(2, WF_FMT_PUSHPOP),     [WF_MOP_POP_R] = BUSTER_WF_LF(2, WF_FMT_PUSHPOP),
    [WF_MOP_MOV_RR] = BUSTER_WF_LF(3, WF_FMT_RR_SD),       [WF_MOP_ADD_RR] = BUSTER_WF_LF(3, WF_FMT_RR_SD),
    [WF_MOP_SUB_RR] = BUSTER_WF_LF(3, WF_FMT_RR_SD),       [WF_MOP_AND_RR] = BUSTER_WF_LF(3, WF_FMT_RR_SD),
    [WF_MOP_OR_RR] = BUSTER_WF_LF(3, WF_FMT_RR_SD),        [WF_MOP_XOR_RR] = BUSTER_WF_LF(3, WF_FMT_RR_SD),
    [WF_MOP_CMP_RR] = BUSTER_WF_LF(3, WF_FMT_RR_SD),       [WF_MOP_TEST_RR] = BUSTER_WF_LF(3, WF_FMT_RR_SD),
    [WF_MOP_IMUL_RR] = BUSTER_WF_LF(4, WF_FMT_0F_DS),      [WF_MOP_NEG_R] = BUSTER_WF_LF(3, WF_FMT_IMM32),
    [WF_MOP_NOT_R] = BUSTER_WF_LF(3, WF_FMT_IMM32),        [WF_MOP_SHL_CL] = BUSTER_WF_LF(3, WF_FMT_IMM32),
    [WF_MOP_SHR_CL] = BUSTER_WF_LF(3, WF_FMT_IMM32),       [WF_MOP_SAR_CL] = BUSTER_WF_LF(3, WF_FMT_IMM32),
    [WF_MOP_SHL_RI] = BUSTER_WF_LF(4, WF_FMT_IMM32),       [WF_MOP_SHR_RI] = BUSTER_WF_LF(4, WF_FMT_IMM32),
    [WF_MOP_SAR_RI] = BUSTER_WF_LF(4, WF_FMT_IMM32),       [WF_MOP_MOV_RI32] = BUSTER_WF_LF(7, WF_FMT_IMM32),
    [WF_MOP_ADD_RI] = BUSTER_WF_LF(7, WF_FMT_IMM32),       [WF_MOP_SUB_RI] = BUSTER_WF_LF(7, WF_FMT_IMM32),
    [WF_MOP_AND_RI] = BUSTER_WF_LF(7, WF_FMT_IMM32),       [WF_MOP_OR_RI] = BUSTER_WF_LF(7, WF_FMT_IMM32),
    [WF_MOP_XOR_RI] = BUSTER_WF_LF(7, WF_FMT_IMM32),       [WF_MOP_CMP_RI] = BUSTER_WF_LF(7, WF_FMT_IMM32),
    [WF_MOP_LOAD_DISP] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),   [WF_MOP_LOAD_DISP8U] = BUSTER_WF_LF(8, WF_FMT_0F_DS),
    [WF_MOP_LOAD_DISP8S] = BUSTER_WF_LF(8, WF_FMT_0F_DS),  [WF_MOP_LOAD_DISP16U] = BUSTER_WF_LF(8, WF_FMT_0F_DS),
    [WF_MOP_LOAD_DISP16S] = BUSTER_WF_LF(8, WF_FMT_0F_DS), [WF_MOP_LOAD_DISP32S] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),
    [WF_MOP_STORE_DISP] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),  [WF_MOP_STORE_DISP8] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),
    [WF_MOP_STORE_DISP16] = BUSTER_WF_LF(8, WF_FMT_RARE),  [WF_MOP_LEA_DISP] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),
    [WF_MOP_LEA_RIP] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),     [WF_MOP_LOAD_RIP] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),
    [WF_MOP_STORE_RIP] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),   [WF_MOP_ADD_MEM] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),
    [WF_MOP_SUB_MEM] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),     [WF_MOP_AND_MEM] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),
    [WF_MOP_OR_MEM] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),      [WF_MOP_XOR_MEM] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),
    [WF_MOP_CMP_MEM] = BUSTER_WF_LF(7, WF_FMT_MEM_DS),     [WF_MOP_CDQ_IDIV] = BUSTER_WF_LF(5, WF_FMT_RARE),
    [WF_MOP_XOR_DIV] = BUSTER_WF_LF(5, WF_FMT_RARE),       [WF_MOP_SETCC] = BUSTER_WF_LF(8, WF_FMT_RARE),
    [WF_MOP_JCC_REL32] = BUSTER_WF_LF(6, WF_FMT_CTRL),     [WF_MOP_JMP_REL32] = BUSTER_WF_LF(5, WF_FMT_CTRL),
    [WF_MOP_CALL_REL32] = BUSTER_WF_LF(5, WF_FMT_CTRL),    [WF_MOP_CALL_REG] = BUSTER_WF_LF(3, WF_FMT_IMM32),
    [WF_MOP_MOVSXD_RR] = BUSTER_WF_LF(3, WF_FMT_MEM_DS),   [WF_MOP_LEA_SIB] = BUSTER_WF_LF(5, WF_FMT_RARE),
    [WF_MOP_ADD_MI8] = BUSTER_WF_LF(8, WF_FMT_RARE),       [WF_MOP_MOVZX8_RR] = BUSTER_WF_LF(4, WF_FMT_0F_DS),
    [WF_MOP_MOVSX8_RR] = BUSTER_WF_LF(4, WF_FMT_0F_DS),    [WF_MOP_MOVZX16_RR] = BUSTER_WF_LF(4, WF_FMT_0F_DS),
    [WF_MOP_MOVSX16_RR] = BUSTER_WF_LF(4, WF_FMT_0F_DS),   [WF_MOP_IMUL_RI] = BUSTER_WF_LF(7, WF_FMT_IMM32),
};

static const uint8_t wf_enc_len_mask16[16] __attribute__((aligned(16))) = {
    0x00, 0x01, 0x03, 0x07, 0x0f, 0x1f, 0x3f, 0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
};
static const uint32_t wf_enc_interleave_lo[16] __attribute__((aligned(64))) = { 0,16,1,17,2,18,3,19,4,20,5,21,6,22,7,23 };
static const uint32_t wf_enc_interleave_hi[16] __attribute__((aligned(64))) = { 8,24,9,25,10,26,11,27,12,28,13,29,14,30,15,31 };
static const uint32_t wf_enc_deint_lo[16] __attribute__((aligned(64))) = { 0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30 };
static const uint32_t wf_enc_deint_hi[16] __attribute__((aligned(64))) = { 1,3,5,7,9,11,13,15,17,19,21,23,25,27,29,31 };

static const uint8_t wf_enc_op0[64] __attribute__((aligned(64))) = {
    [WF_MOP_RET] = 0xC3, [WF_MOP_LEAVE_RET] = 0xC9,
    [WF_MOP_PUSH_R] = 0x50, [WF_MOP_POP_R] = 0x58, [WF_MOP_MOV_RR] = 0x89, [WF_MOP_ADD_RR] = 0x01,
    [WF_MOP_SUB_RR] = 0x29, [WF_MOP_AND_RR] = 0x21, [WF_MOP_OR_RR] = 0x09, [WF_MOP_XOR_RR] = 0x31,
    [WF_MOP_CMP_RR] = 0x39, [WF_MOP_TEST_RR] = 0x85, [WF_MOP_IMUL_RR] = 0xAF, [WF_MOP_NEG_R] = 0xF7,
    [WF_MOP_NOT_R] = 0xF7, [WF_MOP_SHL_CL] = 0xD3, [WF_MOP_SHR_CL] = 0xD3, [WF_MOP_SAR_CL] = 0xD3,
    [WF_MOP_SHL_RI] = 0xC1, [WF_MOP_SHR_RI] = 0xC1, [WF_MOP_SAR_RI] = 0xC1, [WF_MOP_MOV_RI32] = 0xC7,
    [WF_MOP_ADD_RI] = 0x81, [WF_MOP_SUB_RI] = 0x81, [WF_MOP_AND_RI] = 0x81, [WF_MOP_OR_RI] = 0x81,
    [WF_MOP_XOR_RI] = 0x81, [WF_MOP_CMP_RI] = 0x81, [WF_MOP_LOAD_DISP] = 0x8B, [WF_MOP_LOAD_DISP8U] = 0xB6,
    [WF_MOP_LOAD_DISP8S] = 0xBE, [WF_MOP_LOAD_DISP16U] = 0xB7, [WF_MOP_LOAD_DISP16S] = 0xBF, [WF_MOP_LOAD_DISP32S] = 0x63,
    [WF_MOP_STORE_DISP] = 0x89, [WF_MOP_STORE_DISP8] = 0x88, [WF_MOP_STORE_DISP16] = 0x89, [WF_MOP_LEA_DISP] = 0x8D,
    [WF_MOP_LEA_RIP] = 0x8D, [WF_MOP_LOAD_RIP] = 0x8B, [WF_MOP_STORE_RIP] = 0x89, [WF_MOP_ADD_MEM] = 0x03,
    [WF_MOP_SUB_MEM] = 0x2B, [WF_MOP_AND_MEM] = 0x23, [WF_MOP_OR_MEM] = 0x0B, [WF_MOP_XOR_MEM] = 0x33,
    [WF_MOP_CMP_MEM] = 0x3B, [WF_MOP_JCC_REL32] = 0x0F, [WF_MOP_JMP_REL32] = 0xE9, [WF_MOP_CALL_REL32] = 0xE8,
    [WF_MOP_CALL_REG] = 0xFF, [WF_MOP_MOVSXD_RR] = 0x63, [WF_MOP_LEA_SIB] = 0x8D, [WF_MOP_ADD_MI8] = 0x83,
    [WF_MOP_MOVZX8_RR] = 0xB6, [WF_MOP_MOVSX8_RR] = 0xBE, [WF_MOP_MOVZX16_RR] = 0xB7, [WF_MOP_MOVSX16_RR] = 0xBF,
    [WF_MOP_IMUL_RI] = 0x69,
};

static const uint8_t wf_enc_op1[64] __attribute__((aligned(64))) = {
    [WF_MOP_LEAVE_RET] = 0xC3, [WF_MOP_MOV_RR] = 0xC0, [WF_MOP_ADD_RR] = 0xC0, [WF_MOP_SUB_RR] = 0xC0,
    [WF_MOP_AND_RR] = 0xC0, [WF_MOP_OR_RR] = 0xC0, [WF_MOP_XOR_RR] = 0xC0, [WF_MOP_CMP_RR] = 0xC0,
    [WF_MOP_TEST_RR] = 0xC0, [WF_MOP_IMUL_RR] = 0xC0, [WF_MOP_NEG_R] = 0xD8, [WF_MOP_NOT_R] = 0xD0,
    [WF_MOP_SHL_CL] = 0xE0, [WF_MOP_SHR_CL] = 0xE8, [WF_MOP_SAR_CL] = 0xF8, [WF_MOP_SHL_RI] = 0xE0,
    [WF_MOP_SHR_RI] = 0xE8, [WF_MOP_SAR_RI] = 0xF8, [WF_MOP_MOV_RI32] = 0xC0, [WF_MOP_ADD_RI] = 0xC0,
    [WF_MOP_SUB_RI] = 0xE8, [WF_MOP_AND_RI] = 0xE0, [WF_MOP_OR_RI] = 0xC8, [WF_MOP_XOR_RI] = 0xF0,
    [WF_MOP_CMP_RI] = 0xF8, [WF_MOP_LOAD_DISP] = 0x80, [WF_MOP_LOAD_DISP8U] = 0x80, [WF_MOP_LOAD_DISP8S] = 0x80,
    [WF_MOP_LOAD_DISP16U] = 0x80, [WF_MOP_LOAD_DISP16S] = 0x80, [WF_MOP_LOAD_DISP32S] = 0x80, [WF_MOP_STORE_DISP] = 0x80,
    [WF_MOP_STORE_DISP8] = 0x80, [WF_MOP_STORE_DISP16] = 0x80, [WF_MOP_LEA_DISP] = 0x80, [WF_MOP_LEA_RIP] = 0x05,
    [WF_MOP_LOAD_RIP] = 0x05, [WF_MOP_STORE_RIP] = 0x05, [WF_MOP_ADD_MEM] = 0x80, [WF_MOP_SUB_MEM] = 0x80,
    [WF_MOP_AND_MEM] = 0x80, [WF_MOP_OR_MEM] = 0x80, [WF_MOP_XOR_MEM] = 0x80, [WF_MOP_CMP_MEM] = 0x80,
    [WF_MOP_JCC_REL32] = 0x80, [WF_MOP_CALL_REG] = 0xD0, [WF_MOP_MOVSXD_RR] = 0xC0, [WF_MOP_LEA_SIB] = 0x44,
    [WF_MOP_ADD_MI8] = 0x80, [WF_MOP_MOVZX8_RR] = 0xC0, [WF_MOP_MOVSX8_RR] = 0xC0, [WF_MOP_MOVZX16_RR] = 0xC0,
    [WF_MOP_MOVSX16_RR] = 0xC0, [WF_MOP_IMUL_RI] = 0xC0,
};

enum WfEncFlag
{
    WF_EF_MEM_DISP = 0x01u, WF_EF_SIB_OP = 0x02u, WF_EF_BYTE_DST = 0x04u, WF_EF_IMM8_ALU = 0x08u,
    WF_EF_MOV_RI = 0x10u, WF_EF_NO_DROP_REX = 0x20u, WF_EF_BYTE_SRC = 0x40u, WF_EF_IMUL_RI = 0x80u,
};

static const uint8_t wf_enc_flags[64] __attribute__((aligned(64))) = {
    [WF_MOP_NOP] = WF_EF_NO_DROP_REX, [WF_MOP_LABEL] = WF_EF_NO_DROP_REX,
    [WF_MOP_PUSH_R] = WF_EF_NO_DROP_REX, [WF_MOP_POP_R] = WF_EF_NO_DROP_REX,
    [WF_MOP_MOV_RI32] = WF_EF_MOV_RI,
    [WF_MOP_ADD_RI] = WF_EF_IMM8_ALU, [WF_MOP_SUB_RI] = WF_EF_IMM8_ALU, [WF_MOP_AND_RI] = WF_EF_IMM8_ALU,
    [WF_MOP_OR_RI] = WF_EF_IMM8_ALU, [WF_MOP_XOR_RI] = WF_EF_IMM8_ALU, [WF_MOP_CMP_RI] = WF_EF_IMM8_ALU,
    [WF_MOP_LOAD_DISP] = WF_EF_MEM_DISP | WF_EF_SIB_OP, [WF_MOP_LOAD_DISP8U] = WF_EF_MEM_DISP | WF_EF_SIB_OP,
    [WF_MOP_LOAD_DISP8S] = WF_EF_MEM_DISP | WF_EF_SIB_OP, [WF_MOP_LOAD_DISP16U] = WF_EF_MEM_DISP | WF_EF_SIB_OP,
    [WF_MOP_LOAD_DISP16S] = WF_EF_MEM_DISP | WF_EF_SIB_OP, [WF_MOP_LOAD_DISP32S] = WF_EF_MEM_DISP | WF_EF_SIB_OP,
    [WF_MOP_STORE_DISP] = WF_EF_MEM_DISP | WF_EF_SIB_OP,
    [WF_MOP_STORE_DISP8] = WF_EF_MEM_DISP | WF_EF_SIB_OP | WF_EF_BYTE_DST,
    [WF_MOP_STORE_DISP16] = WF_EF_MEM_DISP | WF_EF_SIB_OP | WF_EF_NO_DROP_REX,
    [WF_MOP_LEA_DISP] = WF_EF_MEM_DISP | WF_EF_SIB_OP,
    [WF_MOP_ADD_MEM] = WF_EF_MEM_DISP | WF_EF_SIB_OP, [WF_MOP_SUB_MEM] = WF_EF_MEM_DISP | WF_EF_SIB_OP,
    [WF_MOP_AND_MEM] = WF_EF_MEM_DISP | WF_EF_SIB_OP, [WF_MOP_OR_MEM] = WF_EF_MEM_DISP | WF_EF_SIB_OP,
    [WF_MOP_XOR_MEM] = WF_EF_MEM_DISP | WF_EF_SIB_OP, [WF_MOP_CMP_MEM] = WF_EF_MEM_DISP | WF_EF_SIB_OP,
    [WF_MOP_CDQ_IDIV] = WF_EF_NO_DROP_REX, [WF_MOP_XOR_DIV] = WF_EF_NO_DROP_REX,
    [WF_MOP_SETCC] = WF_EF_NO_DROP_REX, [WF_MOP_LEA_SIB] = WF_EF_NO_DROP_REX,
    [WF_MOP_ADD_MI8] = WF_EF_SIB_OP | WF_EF_NO_DROP_REX,
    [WF_MOP_MOVZX8_RR] = WF_EF_BYTE_SRC, [WF_MOP_MOVSX8_RR] = WF_EF_BYTE_SRC,
    [WF_MOP_IMUL_RI] = WF_EF_IMM8_ALU | WF_EF_IMUL_RI,
};

__attribute__((noinline, cold))
static uint32_t arm1_encode_flush_sib_cold(
    WfReplayState* st, uint32_t b, uint32_t text_pos, __mmask16 km_sib, __mmask16 km_drop_rex,
    __m512i out_lo, __m512i out_hi, __m128i len_b16, uint32_t* pc_io, uint32_t* rc_io)
{
    uint8_t* const text_base = st->text;
    WfBranchPatch* const patches = st->patches;
    WfObjReloc* const relocs = st->relocs;
    uint32_t pc = *pc_io;
    uint32_t rc = *rc_io;
    uint32_t slo_arr[16] __attribute__((aligned(64)));
    uint32_t shi_arr[16] __attribute__((aligned(64)));
    uint8_t slen_arr[16] __attribute__((aligned(16)));
    _mm512_store_si512((void*)slo_arr, out_lo);
    _mm512_store_si512((void*)shi_arr, out_hi);
    _mm_store_si128((__m128i*)slen_arr, len_b16);
    for (uint32_t lane = 0u; lane < 16u; lane += 1u)
    {
        const uint64_t mop = st->mops[b + lane];
        const uint32_t lo = (uint32_t)mop;
        const uint32_t imm = (uint32_t)(mop >> 32);
        const uint32_t op = lo & 0x3fu;
        const uint32_t fl = (lo >> 20) & 0xfu;
        const uint32_t insn_off = text_pos;
        uint8_t raw[8];
        memcpy(raw, &slo_arr[lane], 4u);
        memcpy(raw + 4u, &shi_arr[lane], 4u);
        const uint32_t drop_rex = (uint32_t)((km_drop_rex >> lane) & 1u);
        const uint8_t* const insn = raw + drop_rex;
        const uint32_t ilen = slen_arr[lane];
        uint32_t emit_len = ilen;
        if (((km_sib >> lane) & 1u) != 0u)
        {
            const uint32_t mpos = ((op == WF_MOP_LOAD_DISP8U || op == WF_MOP_LOAD_DISP8S ||
                                    op == WF_MOP_LOAD_DISP16U || op == WF_MOP_LOAD_DISP16S ||
                                    op == WF_MOP_STORE_DISP16) ? 3u : 2u) - drop_rex;
            const uint32_t pre = mpos + 1u;
            memcpy(text_base + text_pos, insn, pre);
            text_base[text_pos + pre] = 0x24u;
            if (ilen > pre) memcpy(text_base + text_pos + pre + 1u, insn + pre, ilen - pre);
            emit_len = ilen + 1u;
            text_pos += emit_len;
        }
        else if (ilen != 0u)
        {
            memcpy(text_base + text_pos, insn, ilen);
            text_pos += ilen;
        }
        if ((fl & 7u) != 0u)
        {
            if ((fl & WF_MOP_FLAG_LABEL) != 0u) st->label_off[imm] = insn_off;
            else if ((fl & WF_MOP_FLAG_BRANCH) != 0u) patches[pc++] = (WfBranchPatch){ insn_off + emit_len - 4u, imm };
            else
            {
                const uint32_t rtype = op == WF_MOP_CALL_REL32 ? R_X86_64_PLT32 : R_X86_64_PC32;
                const bool is_rodata = (op == WF_MOP_LEA_RIP && ((lo >> 16) & 15u) != 0u);
                relocs[rc++] = (WfObjReloc){
                    insn_off + emit_len - 4u,
                    is_rodata ? (UINT32_C(0x80000000) | WF_SH_RODATA) : imm,
                    is_rodata ? ((int32_t)imm - 4) : -4,
                    rtype,
                };
            }
        }
    }
    *pc_io = pc;
    *rc_io = rc;
    return text_pos;
}

__attribute__((noinline, aligned(64)))
static void arm1_encode_flush(WfReplayState* st)
{
    const uint32_t total = st->mop_count;
    if (total == 0u) return;
    st->flush_gen += 1u;
    const uint32_t padded = (total + 15u) & ~15u;
    const uint32_t tail_rem = padded - total;
    if (tail_rem != 0u)
    {
        const __m512i vz = _mm512_setzero_si512();
        const __mmask8 km0 = (__mmask8)(tail_rem >= 8u ? 0xffu : ((1u << tail_rem) - 1u));
        _mm512_mask_storeu_epi64((void*)(st->mops + total), km0, vz);
        if (tail_rem > 8u)
        {
            const __mmask8 km1 = (__mmask8)((1u << (tail_rem - 8u)) - 1u);
            _mm512_mask_storeu_epi64((void*)(st->mops + total + 8u), km1, vz);
        }
    }

    const __m512i lut_lwfmt = _mm512_load_si512((const void*)wf_enc_lwfmt);
    const __m512i lut_op0 = _mm512_load_si512((const void*)wf_enc_op0);
    const __m512i lut_op1 = _mm512_load_si512((const void*)wf_enc_op1);
    const __m512i lut_flags = _mm512_load_si512((const void*)wf_enc_flags);
    const __m512i v_ilo = _mm512_load_si512((const void*)wf_enc_interleave_lo);
    const __m512i v_ihi = _mm512_load_si512((const void*)wf_enc_interleave_hi);
    const __m512i v_dlo_idx = _mm512_load_si512((const void*)wf_enc_deint_lo);
    const __m512i v_dhi_idx = _mm512_load_si512((const void*)wf_enc_deint_hi);
    const __m128i lut_lmask = _mm_load_si128((const __m128i*)wf_enc_len_mask16);
    const __m512i v_rex_base = _mm512_set1_epi32(0x40);
    const __m512i v_dummy_lbl = _mm512_set1_epi32(WF_MAX_LABELS);

    uint8_t* const text_base = st->text;
    uint32_t text_pos = st->text_used;
    WfBranchPatch* const patches = st->patches;
    WfObjReloc* const relocs = st->relocs;
    uint32_t pc = st->patch_count;
    uint32_t rc = st->reloc_count;
    uint32_t* const restrict label_off = st->label_off;

    for (uint32_t b = 0u; b < padded; b += 16u)
    {
        const __m512i m0 = _mm512_load_si512((const void*)(st->mops + b));
        const __m512i m1 = _mm512_load_si512((const void*)(st->mops + b + 8u));
        const __m512i v_lo = _mm512_permutex2var_epi32(m0, v_dlo_idx, m1);
        const __m512i v_imm_raw = _mm512_permutex2var_epi32(m0, v_dhi_idx, m1);

        const __m128i raw_b16 = _mm512_cvtepi32_epi8(v_lo);
        const __m512i op_z = _mm512_zextsi128_si512(raw_b16);
        const __m128i lwfmt_b16 = _mm512_castsi512_si128(_mm512_permutexvar_epi8(op_z, lut_lwfmt));
        __m128i op0_b16 = _mm512_castsi512_si128(_mm512_permutexvar_epi8(op_z, lut_op0));
        __m128i op1_b16 = _mm512_castsi512_si128(_mm512_permutexvar_epi8(op_z, lut_op1));
        const __m128i flags_b16 = _mm512_castsi512_si128(_mm512_permutexvar_epi8(op_z, lut_flags));

        const __m128i fmt_b16 = _mm_and_si128(lwfmt_b16, _mm_set1_epi8(0x70));
        const __mmask16 km_raw = _mm512_test_epi32_mask(v_lo, _mm512_set1_epi32(WF_MOP_FLAG_RAW << 20));
        const __m128i raw_len16 = _mm512_cvtepi32_epi8(_mm512_and_si512(_mm512_srli_epi32(v_lo, 16), _mm512_set1_epi32(7)));
        __m128i len_b16 = _mm_mask_mov_epi8(_mm_and_si128(lwfmt_b16, _mm_set1_epi8(0x0f)), km_raw, raw_len16);

        const __m512i v_dlo_sh8 = _mm512_and_si512(v_lo, _mm512_set1_epi32(7 << 8));
        const __m512i v_dlo_sh16 = _mm512_slli_epi32(v_dlo_sh8, 8);
        const __m512i v_dlo_sh19 = _mm512_slli_epi32(v_dlo_sh8, 11);
        const __m512i v_slo_sh16 = _mm512_and_si512(_mm512_slli_epi32(v_lo, 4), _mm512_set1_epi32(7 << 16));
        const __m512i v_slo_sh19 = _mm512_slli_epi32(v_slo_sh16, 3);
        const __m512i v_dhi = _mm512_and_si512(_mm512_srli_epi32(v_lo, 11), _mm512_set1_epi32(1));
        const __m512i v_shi = _mm512_and_si512(_mm512_srli_epi32(v_lo, 15), _mm512_set1_epi32(1));
        const __m512i v_dhi_sh2 = _mm512_slli_epi32(v_dhi, 2);
        const __m512i v_shi_sh2 = _mm512_slli_epi32(v_shi, 2);

        const __m512i v_rex_w = _mm512_ternarylogic_epi32(v_rex_base, _mm512_srli_epi32(v_lo, 3), _mm512_set1_epi32(8), 0xF8);
        const __mmask16 km_zero_imm = _mm512_test_epi32_mask(v_lo, _mm512_set1_epi32((WF_MOP_FLAG_RELOC | WF_MOP_FLAG_BRANCH) << 20));
        const __m512i v_imm = _mm512_maskz_mov_epi32(_knot_mask16(km_zero_imm), v_imm_raw);
        const __m512i v_imm_sh24 = _mm512_slli_epi32(v_imm, 24);

        const __m128i v_40_b16 = _mm_set1_epi8(0x40);
        const __m128i reg_b16 = _mm512_cvtepi32_epi8(_mm512_srli_epi32(v_lo, 8));
        const __mmask16 km_imm8 = _mm512_cmpeq_epi32_mask(_mm512_srai_epi32(v_imm_sh24, 24), v_imm);
        const __mmask16 km_zero = _mm512_testn_epi32_mask(v_imm, v_imm);
        const __mmask16 km_mem_disp = _mm_test_epi8_mask(flags_b16, _mm_set1_epi8((char)WF_EF_MEM_DISP));
        const __mmask16 km_rm5 = _mm_mask_cmpeq_epi8_mask(km_mem_disp, _mm_and_si128(reg_b16, _mm_set1_epi8(0x70)), _mm_set1_epi8(0x50));
        const __mmask16 km_d0 = _kandn_mask16(km_rm5, _kand_mask16(km_mem_disp, km_zero));
        const __mmask16 km_d8 = _kandn_mask16(km_d0, _kand_mask16(km_mem_disp, km_imm8));
        const __mmask16 km_alu8 = _mm_mask_test_epi8_mask(km_imm8, flags_b16, _mm_set1_epi8((char)WF_EF_IMM8_ALU));
        const __mmask16 km_mov0 = _mm_mask_test_epi8_mask(km_zero, flags_b16, _mm_set1_epi8((char)WF_EF_MOV_RI));

        op0_b16 = _mm_mask_add_epi8(op0_b16, km_alu8, op0_b16, _mm_set1_epi8(2));
        op0_b16 = _mm_mask_mov_epi8(op0_b16, km_mov0, _mm_set1_epi8(0x31));
        op1_b16 = _mm_maskz_mov_epi8(_knot_mask16(km_d0), op1_b16);
        op1_b16 = _mm_mask_mov_epi8(op1_b16, km_d8, v_40_b16);
        len_b16 = _mm_mask_sub_epi8(len_b16, _kor_mask16(km_d8, km_alu8), len_b16, _mm_set1_epi8(3));
        len_b16 = _mm_mask_sub_epi8(len_b16, _kor_mask16(km_d0, km_mov0), len_b16, _mm_set1_epi8(4));

        const __m512i v_op0 = _mm512_cvtepu8_epi32(op0_b16);
        const __m512i v_op1 = _mm512_cvtepu8_epi32(op1_b16);
        const __m512i v_op0_sh8 = _mm512_slli_epi32(v_op0, 8);
        const __m512i v_op1_sh16 = _mm512_slli_epi32(v_op1, 16);

        const __m512i v_rex_sd = _mm512_ternarylogic_epi32(v_rex_w, v_shi_sh2, v_dhi, 0xFE);
        const __m512i v_rex_ds = _mm512_ternarylogic_epi32(v_rex_w, v_dhi_sh2, v_shi, 0xFE);
        __m512i out_hi = _mm512_srli_epi32(v_imm, 8);

        const __m512i modrm_sd_sh16 = _mm512_ternarylogic_epi32(v_op1_sh16, v_slo_sh19, v_dlo_sh16, 0xFE);
        __m512i out_lo = _mm512_ternarylogic_epi32(v_rex_sd, v_op0_sh8, modrm_sd_sh16, 0xFE);

        {
            const __m512i v_rex_d = _mm512_or_si512(_mm512_mask_mov_epi32(v_rex_w, km_mov0, v_rex_base), v_dhi);
            const __mmask16 km_f1 = _mm_cmpeq_epi8_mask(fmt_b16, _mm_set1_epi8((char)(WF_FMT_IMM32 << 4)));
            const __m512i f1_a = _mm512_ternarylogic_epi32(v_rex_d, v_op0_sh8, v_op1_sh16, 0xFE);
            const __m512i f1_b = _mm512_or_si512(v_dlo_sh16, v_imm_sh24);
            out_lo = _mm512_mask_or_epi32(out_lo, km_f1, f1_a, f1_b);
            const __mmask16 km_dup_d = _kor_mask16(_mm_movepi8_mask(flags_b16), km_mov0);
            out_lo = _mm512_mask_or_epi32(out_lo, km_dup_d, out_lo, _mm512_or_si512(v_dhi_sh2, v_dlo_sh19));
        }

        const __mmask16 km_f3 = _mm_cmpeq_epi8_mask(fmt_b16, _mm_set1_epi8((char)(WF_FMT_MEM_DS << 4)));
        const __m512i modrm_ds_sh16 = _mm512_ternarylogic_epi32(v_op1_sh16, v_dlo_sh19, v_slo_sh16, 0xFE);
        const __m512i f3_a = _mm512_ternarylogic_epi32(v_rex_ds, v_op0_sh8, modrm_ds_sh16, 0xFE);
        out_lo = _mm512_mask_or_epi32(out_lo, km_f3, f3_a, v_imm_sh24);

        const __mmask16 km_ctrl = _mm_cmpeq_epi8_mask(fmt_b16, _mm_set1_epi8((char)(WF_FMT_CTRL << 4)));
        const __m512i f_ctrl_hi = _mm512_slli_epi32(
            _mm512_ternarylogic_epi32(v_op1, _mm512_srli_epi32(v_lo, 16), _mm512_set1_epi32(15), 0xF8), 8);
        out_lo = _mm512_mask_or_epi32(out_lo, km_ctrl, v_op0, f_ctrl_hi);

        const __mmask16 km_pp = _mm_cmpeq_epi8_mask(fmt_b16, _mm_set1_epi8((char)(WF_FMT_PUSHPOP << 4)));
        const __m512i pp_a = _mm512_ternarylogic_epi32(v_rex_base, v_dhi, v_dlo_sh8, 0xFE);
        out_lo = _mm512_mask_or_epi32(out_lo, km_pp, v_op0_sh8, pp_a);

        const __mmask16 km_f4 = _mm_cmpeq_epi8_mask(fmt_b16, _mm_set1_epi8((char)(WF_FMT_0F_DS << 4)));
        const __m512i f4_lo = _mm512_ternarylogic_epi32(
            _mm512_or_si512(v_rex_ds, _mm512_set1_epi32(0x0F << 8)),
            _mm512_slli_epi32(v_op0, 16),
            _mm512_slli_epi32(modrm_ds_sh16, 8), 0xFE);
        out_lo = _mm512_mask_mov_epi32(out_lo, km_f4, f4_lo);
        out_hi = _mm512_mask_mov_epi32(out_hi, km_f4, v_imm);

        const uint32_t rare_bits = (uint32_t)_mm_movemask_epi8(lwfmt_b16);
        const __mmask16 km_is_40 = _mm_cmpeq_epi8_mask(_mm512_cvtepi32_epi8(out_lo), v_40_b16);
        const __m128i keep_mask_b16 = _mm_or_si128(_mm_and_si128(reg_b16, _mm_set1_epi8(0x44)), _mm_set1_epi8((char)WF_EF_NO_DROP_REX));
        const __mmask16 km_drop_rex = _kandn_mask16(
            _kor_mask16(km_raw, _mm_mask_test_epi8_mask(km_is_40, flags_b16, keep_mask_b16)), km_is_40);
        const __m128i v_one_b16 = _mm_set1_epi8(1);
        const __m128i mask16_full = _mm_shuffle_epi8(lut_lmask, len_b16);
        const __m128i mask16 = _mm_mask_subs_epu8(mask16_full, km_drop_rex, mask16_full, v_one_b16);
        len_b16 = _mm_mask_subs_epu8(len_b16, km_drop_rex, len_b16, v_one_b16);
        const uint64_t km0 = (uint64_t)_mm_cvtsi128_si64(mask16);
        const uint64_t km1 = (uint64_t)_mm_extract_epi64(mask16, 1);

        if (BUSTER_UNLIKELY(rare_bits != 0u))
        {
            const __m128i op_b16 = _mm_and_si128(_mm512_cvtepi32_epi8(v_lo), _mm_set1_epi8(0x3f));
            const __m512i v_slo = _mm512_srli_epi32(v_slo_sh16, 16);
            const __m512i v_aux = _mm512_and_si512(_mm512_srli_epi32(v_lo, 16), _mm512_set1_epi32(15));
            const __mmask16 km_lea = _mm_cmpeq_epi8_mask(op_b16, _mm_set1_epi8(WF_MOP_LEA_SIB));
            {
                const __m512i v_sz_sh6 = _mm512_and_si512(v_lo, _mm512_set1_epi32(0xc0));
                const __m512i v_ilo = _mm512_and_si512(v_aux, _mm512_set1_epi32(7));
                const __m512i v_ihi = _mm512_srli_epi32(v_aux, 3);
                const __m512i l_rex = _mm512_or_si512(
                    _mm512_set1_epi32(0x48),
                    _mm512_ternarylogic_epi32(v_dhi_sh2, _mm512_slli_epi32(v_ihi, 1), v_shi, 0xFE));
                const __m512i l_mrm_sh16 = _mm512_or_si512(_mm512_set1_epi32(0x44 << 16), v_dlo_sh19);
                const __m512i l_sib = _mm512_ternarylogic_epi32(v_sz_sh6, _mm512_slli_epi32(v_ilo, 3), v_slo, 0xFE);
                const __m512i l_lo = _mm512_ternarylogic_epi32(
                    _mm512_or_si512(l_rex, _mm512_set1_epi32(0x8D << 8)), l_mrm_sh16, _mm512_slli_epi32(l_sib, 24), 0xFE);
                out_lo = _mm512_mask_mov_epi32(out_lo, km_lea, l_lo);
                out_hi = _mm512_mask_mov_epi32(out_hi, km_lea, _mm512_setzero_si512());
            }
            const __mmask16 km_rare = (__mmask16)rare_bits & ~km_lea;
            if (BUSTER_UNLIKELY(km_rare != 0))
            {
                const __mmask16 km_s16 = _mm_cmpeq_epi8_mask(op_b16, _mm_set1_epi8(WF_MOP_STORE_DISP16));
                const __m512i f5_lo = _mm512_ternarylogic_epi32(
                    _mm512_set1_epi32(0x66 | (0x89 << 16)),
                    _mm512_slli_epi32(v_rex_ds, 8), _mm512_slli_epi32(modrm_ds_sh16, 8), 0xFE);
                out_lo = _mm512_mask_mov_epi32(out_lo, km_s16, f5_lo);
                out_hi = _mm512_mask_mov_epi32(out_hi, km_s16, v_imm);

                const __mmask16 km_ami8 = _mm_cmpeq_epi8_mask(op_b16, _mm_set1_epi8(WF_MOP_ADD_MI8));
                const __m512i a_rex = _mm512_or_si512(v_rex_w, v_shi);
                const __m512i a_mrm = _mm512_or_si512(_mm512_set1_epi32(0x80), v_slo);
                const __m512i a_imm8 = _mm512_and_si512(
                    _mm512_sub_epi32(_mm512_xor_si512(v_aux, _mm512_set1_epi32(8)), _mm512_set1_epi32(8)),
                    _mm512_set1_epi32(0xff));
                const __m512i a_lo = _mm512_ternarylogic_epi32(
                    _mm512_or_si512(a_rex, _mm512_set1_epi32(0x83 << 8)),
                    _mm512_slli_epi32(a_mrm, 16), v_imm_sh24, 0xFE);
                const __m512i a_hi = _mm512_or_si512(out_hi, _mm512_slli_epi32(a_imm8, 24));
                out_lo = _mm512_mask_mov_epi32(out_lo, km_ami8, a_lo);
                out_hi = _mm512_mask_mov_epi32(out_hi, km_ami8, a_hi);

                const __mmask16 km_setcc = _mm_cmpeq_epi8_mask(op_b16, _mm_set1_epi8(WF_MOP_SETCC));
                const __m512i v_dlo = _mm512_srli_epi32(v_dlo_sh8, 8);
                const __m512i v_0f = _mm512_set1_epi32(0x0F << 8);
                const __m512i s_lo = _mm512_ternarylogic_epi32(
                    _mm512_ternarylogic_epi32(v_rex_base, v_dhi, v_0f, 0xFE),
                    _mm512_slli_epi32(_mm512_or_si512(_mm512_set1_epi32(0x90), v_aux), 16),
                    _mm512_slli_epi32(_mm512_or_si512(_mm512_set1_epi32(0xC0), v_dlo), 24), 0xFE);
                const __m512i rex_dd = _mm512_ternarylogic_epi32(v_rex_base, v_dhi_sh2, v_dhi, 0xFE);
                const __m512i mrm_dd_sh24 = _mm512_slli_epi32(_mm512_ternarylogic_epi32(_mm512_set1_epi32(0xC0 << 16), v_dlo_sh19, v_dlo_sh16, 0xFE), 8);
                const __m512i s_hi = _mm512_or_si512(
                    _mm512_or_si512(rex_dd, _mm512_set1_epi32((0x0F << 8) | (0xB6 << 16))), mrm_dd_sh24);
                out_lo = _mm512_mask_mov_epi32(out_lo, km_setcc, s_lo);
                out_hi = _mm512_mask_mov_epi32(out_hi, km_setcc, s_hi);

                const __mmask16 km_div = km_rare & ~(km_s16 | km_ami8 | km_setcc);
                if (BUSTER_UNLIKELY(km_div != 0))
                {
                    const __mmask16 km_idiv = _mm_cmpeq_epi8_mask(op_b16, _mm_set1_epi8(WF_MOP_CDQ_IDIV));
                    const __m512i d_lo = _mm512_or_si512(
                        v_rex_w,
                        _mm512_or_si512(_mm512_set1_epi32(0x99 << 8),
                                        _mm512_or_si512(_mm512_slli_epi32(_mm512_or_si512(v_rex_w, v_shi), 16), _mm512_set1_epi32((int)(0xF7u << 24)))));
                    const __m512i d_hi = _mm512_or_si512(_mm512_set1_epi32(0xF8), v_slo);
                    out_lo = _mm512_mask_mov_epi32(out_lo, km_idiv, d_lo);
                    out_hi = _mm512_mask_mov_epi32(out_hi, km_idiv, d_hi);

                    const __mmask16 km_udiv = _mm_cmpeq_epi8_mask(op_b16, _mm_set1_epi8(WF_MOP_XOR_DIV));
                    const __m512i u_lo = _mm512_or_si512(
                        _mm512_set1_epi32(0xD231),
                        _mm512_or_si512(_mm512_slli_epi32(_mm512_or_si512(v_rex_w, v_shi), 16), _mm512_set1_epi32((int)(0xF7u << 24))));
                    const __m512i u_hi = _mm512_or_si512(_mm512_set1_epi32(0xF0), v_slo);
                    out_lo = _mm512_mask_mov_epi32(out_lo, km_udiv, u_lo);
                    out_hi = _mm512_mask_mov_epi32(out_hi, km_udiv, u_hi);
                }
            }
        }

        out_lo = _mm512_mask_mov_epi32(out_lo, km_raw, v_imm_raw);

        const __mmask16 km_sib_op = _mm_test_epi8_mask(flags_b16, _mm_set1_epi8((char)WF_EF_SIB_OP));
        const __mmask16 km_sib = _mm_mask_cmpeq_epi8_mask(km_sib_op, _mm_and_si128(reg_b16, _mm_set1_epi8(0x70)), v_40_b16);
        if (BUSTER_UNLIKELY(km_sib != 0))
        {
            text_pos = arm1_encode_flush_sib_cold(st, b, text_pos, km_sib, km_drop_rex, out_lo, out_hi, len_b16, &pc, &rc);
            continue;
        }

        const __m512i w0 = _mm512_permutex2var_epi32(out_lo, v_ilo, out_hi);
        const __m512i w1 = _mm512_permutex2var_epi32(out_lo, v_ihi, out_hi);
        const __m512i p0 = _mm512_maskz_compress_epi8((__mmask64)km0, w0);
        const __m512i p1 = _mm512_maskz_compress_epi8((__mmask64)km1, w1);
        const uint32_t n0 = (uint32_t)__builtin_popcountll(km0);
        const uint32_t n1 = (uint32_t)__builtin_popcountll(km1);

        uint8_t* const dst = text_base + text_pos;
        _mm512_storeu_si512((void*)dst, p0);
        _mm512_storeu_si512((void*)(dst + n0), p1);

        const __m128i ps1 = _mm_add_epi8(len_b16, _mm_slli_si128(len_b16, 1));
        const __m128i ps2 = _mm_add_epi8(ps1, _mm_slli_si128(ps1, 2));
        const __m128i ps3 = _mm_add_epi8(ps2, _mm_slli_si128(ps2, 4));
        const __m128i inc_b16 = _mm_add_epi8(ps3, _mm_slli_si128(ps3, 8));
        const __m128i exc_b16 = _mm_slli_si128(inc_b16, 1);
        const __m512i v_off = _mm512_add_epi32(_mm512_set1_epi32((int)text_pos), _mm512_cvtepu8_epi32(exc_b16));

        const __mmask16 km_lbl = _mm512_test_epi32_mask(v_lo, _mm512_set1_epi32(WF_MOP_FLAG_LABEL << 20));
        const __m512i c_lid = _mm512_mask_compress_epi32(v_dummy_lbl, km_lbl, v_imm_raw);
        const __m512i c_loff = _mm512_maskz_compress_epi32(km_lbl, v_off);
        const __m128i lid_x = _mm512_castsi512_si128(c_lid);
        const __m128i loff_x = _mm512_castsi512_si128(c_loff);
        const uint64_t lid01 = (uint64_t)_mm_cvtsi128_si64(lid_x);
        const uint64_t loff01 = (uint64_t)_mm_cvtsi128_si64(loff_x);
        const uint64_t lid23 = (uint64_t)_mm_extract_epi64(lid_x, 1);
        const uint64_t loff23 = (uint64_t)_mm_extract_epi64(loff_x, 1);
        label_off[(uint32_t)lid01] = (uint32_t)loff01;
        label_off[(uint32_t)(lid01 >> 32)] = (uint32_t)(loff01 >> 32);
        label_off[(uint32_t)lid23] = (uint32_t)loff23;
        label_off[(uint32_t)(lid23 >> 32)] = (uint32_t)(loff23 >> 32);
        const uint32_t n_lbl = (uint32_t)__builtin_popcount((uint32_t)km_lbl);
        if (BUSTER_UNLIKELY(n_lbl > 4u))
        {
            uint32_t lids[16] __attribute__((aligned(64)));
            uint32_t loffs[16] __attribute__((aligned(64)));
            _mm512_store_si512((void*)lids, c_lid);
            _mm512_store_si512((void*)loffs, c_loff);
            for (uint32_t li = 4u; li < n_lbl; li += 1u) label_off[lids[li]] = loffs[li];
        }

        const __mmask16 km_br = _mm512_test_epi32_mask(v_lo, _mm512_set1_epi32(WF_MOP_FLAG_BRANCH << 20));
        const __m512i v_br_off = _mm512_add_epi32(_mm512_set1_epi32((int)text_pos - 4), _mm512_cvtepu8_epi32(inc_b16));
        const __m512i bp0 = _mm512_permutex2var_epi32(v_br_off, v_ilo, v_imm_raw);
        const __m512i bp1 = _mm512_permutex2var_epi32(v_br_off, v_ihi, v_imm_raw);
        const uint32_t n_br0 = (uint32_t)__builtin_popcount((uint32_t)km_br & 0xffu);
        const uint32_t n_br = (uint32_t)__builtin_popcount((uint32_t)km_br);
        _mm512_storeu_si512((void*)(patches + pc), _mm512_maskz_compress_epi64((__mmask8)km_br, bp0));
        _mm512_storeu_si512((void*)(patches + pc + n_br0), _mm512_maskz_compress_epi64((__mmask8)(km_br >> 8), bp1));
        pc += n_br;

        uint32_t sp_rel = (uint32_t)_mm512_test_epi32_mask(v_lo, _mm512_set1_epi32(WF_MOP_FLAG_RELOC << 20));
        {
            const uint32_t lane0 = (uint32_t)__builtin_ctz(sp_rel | (1u << 16)) & 15u;
            const uint64_t mop0 = st->mops[b + lane0];
            const uint32_t lo0 = (uint32_t)mop0;
            const uint32_t imm0 = (uint32_t)(mop0 >> 32);
            const uint32_t op0 = lo0 & 0x3fu;
            const uint32_t end0 = text_pos + (uint32_t)(uint8_t)_mm_cvtsi128_si32(_mm_shuffle_epi8(inc_b16, _mm_cvtsi32_si128((int)lane0)));
            const bool c0 = (op0 == WF_MOP_CALL_REL32);
            const bool r0 = (op0 == WF_MOP_LEA_RIP && ((lo0 >> 16) & 15u) != 0u);
            relocs[rc] = (WfObjReloc){
                end0 - 4u,
                r0 ? (UINT32_C(0x80000000) | WF_SH_RODATA) : imm0,
                r0 ? ((int32_t)imm0 - 4) : -4,
                c0 ? R_X86_64_PLT32 : R_X86_64_PC32,
            };
            rc += (uint32_t)(sp_rel != 0u);
            uint32_t sp1 = sp_rel & (sp_rel - 1u);
            if (BUSTER_UNLIKELY(sp1 != 0u))
            {
                while (sp1 != 0u)
                {
                    const uint32_t l2 = (uint32_t)__builtin_ctz(sp1);
                    sp1 &= sp1 - 1u;
                    const uint64_t mop2 = st->mops[b + l2];
                    const uint32_t lo2 = (uint32_t)mop2;
                    const uint32_t imm2 = (uint32_t)(mop2 >> 32);
                    const uint32_t op2 = lo2 & 0x3fu;
                    const uint32_t end2 = text_pos + (uint32_t)(uint8_t)_mm_cvtsi128_si32(_mm_shuffle_epi8(inc_b16, _mm_cvtsi32_si128((int)l2)));
                    const bool c2 = (op2 == WF_MOP_CALL_REL32);
                    const bool r2 = (op2 == WF_MOP_LEA_RIP && ((lo2 >> 16) & 15u) != 0u);
                    relocs[rc++] = (WfObjReloc){
                        end2 - 4u,
                        r2 ? (UINT32_C(0x80000000) | WF_SH_RODATA) : imm2,
                        r2 ? ((int32_t)imm2 - 4) : -4,
                        c2 ? R_X86_64_PLT32 : R_X86_64_PC32,
                    };
                }
            }
        }
        text_pos += n0 + n1;
    }
    st->patch_count = pc;
    st->reloc_count = rc;
    st->text_used = text_pos;
    st->mop_count = 0u;
}

__attribute__((noinline))
static void wf_patch_tile_branches(WfReplayState* st)
{
    uint8_t* const text = st->text;
    const uint32_t* const labels = st->label_off;
    const uint32_t n = st->patch_count;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t off = st->patches[i].text_off;
        const uint32_t target = labels[st->patches[i].label_id];
        const int32_t rel = (int32_t)target - (int32_t)(off + 4u);
        memcpy(text + off, &rel, 4u);
    }
    st->patch_count = 0u;
}

__attribute__((noinline, aligned(64)))
static void replay_arm1_stock_packed(WfReplayState* st, const WfCompactTrace* tr)
{
    st->mop_count = 0u;
    st->text_used = 0u;
    st->patch_count = 0u;
    st->reloc_count = 0u;
    st->flush_gen = 0u;

    const uint64_t* const evs = tr->evs;
    const uint64_t* const aux_b = tr->aux_b;
    const WfRawRelocAux* const rrels = tr->raw_relocs;
    uint64_t* const mops = st->mops;
    const uint32_t n = tr->ev_count;
    uint32_t mc = 0u;
    uint32_t ai = 0u;
    uint32_t rri = 0u;

    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint64_t ev = evs[i];
        const uint32_t kind = (uint32_t)(ev >> 24) & 0xffu;
        if (BUSTER_LIKELY(kind == WF_V4C_EV_MOP))
        {
            mops[mc++] = ev;
            if (BUSTER_UNLIKELY(mc >= WF_MOP_RING_CAP - 16u))
            {
                st->mop_count = mc;
                arm1_encode_flush(st);
                mc = 0u;
            }
        }
        else if (kind == WF_V4C_EV_PROLOG_BEGIN)
        {
            ai += 1u;
            if (BUSTER_UNLIKELY(mc >= WF_MOP_FLUSH_AT))
            {
                st->mop_count = mc;
                arm1_encode_flush(st);
                mc = 0u;
            }
            st->fn_start_mc = mc;
            st->fn_gen = st->flush_gen;
        }
        else if (kind == WF_V4C_EV_PROLOG_TRIM)
        {
            ai += 1u;
            const uint32_t used_callee = (uint32_t)(ev & 0xffu);
            const uint32_t assigned = (uint32_t)((ev >> 8) & 0xffu);
            const int32_t patched_sub = (int32_t)(uint32_t)(ev >> 32);
            const uint32_t sub_rsp_idx = st->fn_start_mc + 3u + used_callee;
            const __mmask8 drop_mask = (__mmask8)((1u << used_callee) - (1u << assigned));
            mops[sub_rsp_idx] = wf_mop_pack(WF_MOP_SUB_RI, 3u, WF_REG_RSP, 0u, 0u, 0u, patched_sub);
            _mm512_mask_storeu_epi64((void*)(mops + (sub_rsp_idx - used_callee)), drop_mask, _mm512_setzero_si512());
        }
        else if (kind == WF_V4C_EV_OVERWRITE_LAST)
        {
            mops[mc - 1u] = ev & ~UINT64_C(0xff000000);
        }
        else if (kind == WF_V4C_EV_RETARGET_JCC)
        {
            const uint64_t b = aux_b[ai++];
            const uint32_t back = (uint32_t)(ev >> 32);
            const uint32_t old_lbl = (uint32_t)b;
            const uint32_t new_lbl = (uint32_t)(b >> 32);
            const uint32_t kstart = mc >= back ? (mc - back) : 0u;
            for (uint32_t k = kstart; k < mc; k += 1u)
            {
                if ((mops[k] & 0x3fu) == WF_MOP_JCC_REL32 && (uint32_t)(mops[k] >> 32) == old_lbl)
                {
                    mops[k] = (mops[k] & UINT64_C(0xffffffff)) | ((uint64_t)new_lbl << 32);
                }
            }
        }
        else if (kind == WF_V4C_EV_FLUSHED_SUB_PATCH)
        {
            const uint64_t b = aux_b[ai++];
            const uint32_t used_callee = (uint32_t)(ev & 0xffu);
            const uint32_t needed = (uint32_t)(ev >> 32);
            const uint32_t fn_start_lbl = (uint32_t)b;
            const uint32_t patch_off = st->label_off[fn_start_lbl] + 8u + 2u * used_callee;
            memcpy(st->text + patch_off, &needed, 4u);
        }
        else if (kind == WF_V4C_EV_RAW_RELOC)
        {
            st->mop_count = mc;
            arm1_encode_flush(st);
            mc = 0u;
            const WfRawRelocAux* rr = &rrels[rri++];
            const uint32_t base_off = st->text_used;
            memcpy(st->text + base_off, rr->bytes, rr->n);
            st->text_used = base_off + rr->n;
            st->relocs[st->reloc_count++] = (WfObjReloc){ base_off + rr->disp_off, rr->sym_idx, rr->addend, rr->rtype };
        }
        else if (kind == WF_V4C_EV_TILE_PATCH)
        {
            ai += 1u;
            st->mop_count = mc;
            arm1_encode_flush(st);
            mc = 0u;
            wf_patch_tile_branches(st);
        }
        else if (kind == WF_V4C_EV_MID_FLUSH)
        {
            ai += 1u;
            st->mop_count = mc;
            arm1_encode_flush(st);
            mc = 0u;
        }
    }
    st->mop_count = mc;
}

// Fair unpacked-operand Arm 1: ACTUALLY packs separate (op, sz, dst, src, aux, fl, imm) fields into WfMop!
__attribute__((noinline, aligned(64)))
static void replay_arm1_stock_unpacked(WfReplayState* st, const WfCompactTrace* tr)
{
    st->mop_count = 0u;
    st->text_used = 0u;
    st->patch_count = 0u;
    st->reloc_count = 0u;
    st->flush_gen = 0u;

    const WfUnpackedEv* const uevs = tr->uevs;
    const uint64_t* const aux_b = tr->aux_b;
    const WfRawRelocAux* const rrels = tr->raw_relocs;
    uint64_t* const mops = st->mops;
    const uint32_t n = tr->ev_count;
    uint32_t mc = 0u;

    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const WfUnpackedEv* const e = &uevs[i];
        const uint32_t kind = e->kind;
        if (BUSTER_LIKELY(kind == WF_V4C_EV_MOP))
        {
            const uint64_t mop = wf_mop_pack(e->op, e->sz, e->dst, e->src, e->aux, e->fl, e->imm);
            mops[mc++] = mop;
            if (BUSTER_UNLIKELY(mc >= WF_MOP_RING_CAP - 16u))
            {
                st->mop_count = mc;
                arm1_encode_flush(st);
                mc = 0u;
            }
        }
        else if (kind == WF_V4C_EV_PROLOG_BEGIN)
        {
            if (BUSTER_UNLIKELY(mc >= WF_MOP_FLUSH_AT))
            {
                st->mop_count = mc;
                arm1_encode_flush(st);
                mc = 0u;
            }
            st->fn_start_mc = mc;
            st->fn_gen = st->flush_gen;
        }
        else if (kind == WF_V4C_EV_PROLOG_TRIM)
        {
            const uint32_t used_callee = e->dst;
            const uint32_t assigned = e->src;
            const int32_t patched_sub = e->imm;
            const uint32_t sub_rsp_idx = st->fn_start_mc + 3u + used_callee;
            const __mmask8 drop_mask = (__mmask8)((1u << used_callee) - (1u << assigned));
            mops[sub_rsp_idx] = wf_mop_pack(WF_MOP_SUB_RI, 3u, WF_REG_RSP, 0u, 0u, 0u, patched_sub);
            _mm512_mask_storeu_epi64((void*)(mops + (sub_rsp_idx - used_callee)), drop_mask, _mm512_setzero_si512());
        }
        else if (kind == WF_V4C_EV_OVERWRITE_LAST)
        {
            mops[mc - 1u] = wf_mop_pack(e->op, e->sz, e->dst, e->src, e->aux, e->fl, e->imm);
        }
        else if (kind == WF_V4C_EV_RETARGET_JCC)
        {
            const uint64_t b = aux_b[e->aux_idx];
            const uint32_t back = (uint32_t)e->imm;
            const uint32_t old_lbl = (uint32_t)b;
            const uint32_t new_lbl = (uint32_t)(b >> 32);
            const uint32_t kstart = mc >= back ? (mc - back) : 0u;
            for (uint32_t k = kstart; k < mc; k += 1u)
            {
                if ((mops[k] & 0x3fu) == WF_MOP_JCC_REL32 && (uint32_t)(mops[k] >> 32) == old_lbl)
                {
                    mops[k] = (mops[k] & UINT64_C(0xffffffff)) | ((uint64_t)new_lbl << 32);
                }
            }
        }
        else if (kind == WF_V4C_EV_FLUSHED_SUB_PATCH)
        {
            const uint64_t b = aux_b[e->aux_idx];
            const uint32_t used_callee = e->dst;
            const uint32_t needed = (uint32_t)e->imm;
            const uint32_t fn_start_lbl = (uint32_t)b;
            const uint32_t patch_off = st->label_off[fn_start_lbl] + 8u + 2u * used_callee;
            memcpy(st->text + patch_off, &needed, 4u);
        }
        else if (kind == WF_V4C_EV_RAW_RELOC)
        {
            st->mop_count = mc;
            arm1_encode_flush(st);
            mc = 0u;
            const WfRawRelocAux* rr = &rrels[e->aux_idx];
            const uint32_t base_off = st->text_used;
            memcpy(st->text + base_off, rr->bytes, rr->n);
            st->text_used = base_off + rr->n;
            st->relocs[st->reloc_count++] = (WfObjReloc){ base_off + rr->disp_off, rr->sym_idx, rr->addend, rr->rtype };
        }
        else if (kind == WF_V4C_EV_TILE_PATCH)
        {
            st->mop_count = mc;
            arm1_encode_flush(st);
            mc = 0u;
            wf_patch_tile_branches(st);
        }
        else if (kind == WF_V4C_EV_MID_FLUSH)
        {
            st->mop_count = mc;
            arm1_encode_flush(st);
            mc = 0u;
        }
    }
    st->mop_count = mc;
}

// =========================================================================
// ARM 2: STEELMAN BRANCHLESS 64-BIT DIRECT-TO-X86 TEMPLATE LUT
// Split 2-load SoA LUT (2 KiB tmpl + 1 KiB packed meta): zero NO_REX branch,
// zero register spills, branchless rex_and_mask, single slow-path check!
// meta bit layout (uint32_t):
//   [0..3]   len (0..8)
//   [4]      0x10 = SLOW (RARE or RIP ops)
//   [5]      0x20 = SIB_OP (slow iff (src & 7) == 4)
//   [6]      0x40 = REG_DS (reg=dst, rm=src)
//   [7]      0x80 = REG_DD (reg=dst, rm=dst)
//   [8..11]  rex_and_mask (0x0 = NO_REX, 0x7 = NO_W, 0xF = normal)
//   [16..23] keep_flags (0x04 = BYTE_DST, 0x20 = NO_DROP_REX, 0x40 = BYTE_SRC)
//   [24..31] mrm_sh (8, 16, or 24)
// =========================================================================
static uint64_t wf_lut_tmpl[256] __attribute__((aligned(64)));
static uint32_t wf_lut_meta[256] __attribute__((aligned(64)));
static uint64_t wf_lut_fixed_tmpl[64] __attribute__((aligned(64)));
static uint32_t wf_lut_fixed_meta[64] __attribute__((aligned(64)));

static void wf_direct_lut_init(void)
{
    memset(wf_lut_tmpl, 0, sizeof(wf_lut_tmpl));
    memset(wf_lut_meta, 0, sizeof(wf_lut_meta));
    for (uint32_t op = 0u; op < 64u; op += 1u)
    {
        const uint8_t lwfmt = wf_enc_lwfmt[op];
        const uint8_t ef = wf_enc_flags[op];
        const uint32_t fmt = (lwfmt >> 4) & 7u;
        const bool is_rare = (lwfmt & 0x80u) != 0u;
        const bool is_rip = (op == WF_MOP_LEA_RIP || op == WF_MOP_LOAD_RIP || op == WF_MOP_STORE_RIP);
        const uint32_t base_len = lwfmt & 0x0fu;
        const uint8_t op0 = wf_enc_op0[op];
        const uint8_t op1 = wf_enc_op1[op];

        for (uint32_t cls = 0u; cls < 4u; cls += 1u)
        {
            uint32_t len = base_len;
            uint8_t o0 = op0;
            uint8_t o1 = op1;
            bool mov0 = false;

            if ((ef & WF_EF_MEM_DISP) != 0u)
            {
                if (cls == 2u) { o1 = 0x00u; len -= 4u; }
                else if (cls == 1u) { o1 = 0x40u; len -= 3u; }
            }
            if ((ef & WF_EF_IMM8_ALU) != 0u && (cls == 1u || cls == 2u))
            {
                o0 = (uint8_t)(o0 + 2u);
                len -= 3u;
            }
            if ((ef & WF_EF_MOV_RI) != 0u && cls == 2u)
            {
                o0 = 0x31u;
                len -= 4u;
                mov0 = true;
            }

            uint64_t tmpl = 0u;
            uint32_t mrm_sh = 16u;
            uint32_t reg_flags = 0u;
            uint32_t rex_mask = 0x0Fu;
            uint32_t keep = 0u;
            if ((ef & WF_EF_BYTE_DST) != 0u) keep |= 0x04u;
            if ((ef & WF_EF_NO_DROP_REX) != 0u) keep |= 0x20u;
            if ((ef & WF_EF_BYTE_SRC) != 0u) keep |= 0x40u;
            uint32_t slow_flags = 0u;
            if (is_rare || is_rip) slow_flags |= 0x10u;
            if ((ef & WF_EF_SIB_OP) != 0u) slow_flags |= 0x20u;

            if (op == WF_MOP_NOP || op == WF_MOP_LABEL)
            {
                tmpl = 0u;
                len = 0u;
                rex_mask = 0x00u;
                keep |= 0x20u;
                mrm_sh = 8u;
            }
            else if (is_rare)
            {
                tmpl = 0u;
                rex_mask = 0x00u;
                keep |= 0x20u;
            }
            else if (fmt == WF_FMT_RR_SD)
            {
                tmpl = 0x40ULL | ((uint64_t)o0 << 8) | ((uint64_t)o1 << 16);
            }
            else if (fmt == WF_FMT_IMM32)
            {
                tmpl = 0x40ULL | ((uint64_t)o0 << 8) | ((uint64_t)o1 << 16);
                if (mov0) rex_mask = 0x07u;
                if (mov0 || (ef & WF_EF_IMUL_RI) != 0u) reg_flags = 0x80u;
            }
            else if (fmt == WF_FMT_MEM_DS)
            {
                tmpl = 0x40ULL | ((uint64_t)o0 << 8) | ((uint64_t)o1 << 16);
                reg_flags = 0x40u;
            }
            else if (fmt == WF_FMT_0F_DS)
            {
                tmpl = 0x40ULL | (0x0FULL << 8) | ((uint64_t)o0 << 16) | ((uint64_t)o1 << 24);
                mrm_sh = 24u;
                reg_flags = 0x40u;
            }
            else if (fmt == WF_FMT_PUSHPOP)
            {
                tmpl = 0x40ULL | ((uint64_t)o0 << 8);
                len = 2u;
                rex_mask = 0x07u;
                mrm_sh = 8u;
            }
            else if (fmt == WF_FMT_CTRL)
            {
                tmpl = (uint64_t)o0 | ((uint64_t)o1 << 8);
                rex_mask = 0x00u;
                keep |= 0x20u;
                mrm_sh = 8u; // For JCC: aux << 8 ORs cc into byte 1 (0x80|cc); for JMP/CALL/RET: aux==0!
            }

            const uint32_t meta = (len & 0x0Fu) | slow_flags | reg_flags |
                                  (rex_mask << 8) | (keep << 16) | (mrm_sh << 24);
            wf_lut_tmpl[(op << 2) | cls] = tmpl;
            wf_lut_meta[(op << 2) | cls] = meta;
            if (cls == 0u)
            {
                wf_lut_fixed_tmpl[op] = tmpl;
                wf_lut_fixed_meta[op] = meta;
            }
        }
    }
}

// Slow fallback ONLY for RARE / SIB / RAW / RIP-reloc (and RIP-branch)
__attribute__((noinline, cold))
static uint32_t arm2_emit_slow_u(WfReplayState* st, const WfUnpackedEv* e, uint32_t text_pos, bool track_fn_labels)
{
    const uint32_t op = e->op;
    const uint32_t sz = e->sz;
    const uint32_t dst = e->dst;
    const uint32_t src = e->src;
    const uint32_t aux = e->aux;
    const uint32_t fl = e->fl;
    const int32_t imm_raw = e->imm;
    const uint32_t imm_u = (uint32_t)imm_raw;
    uint8_t* const out = st->text + text_pos;

    if ((fl & WF_MOP_FLAG_RAW) != 0u)
    {
        const uint32_t rlen = aux & 7u;
        memcpy(out, &imm_u, 4u);
        st->last_insn_len = rlen;
        st->last_was_branch = 0u;
        return text_pos + rlen;
    }
    if ((fl & WF_MOP_FLAG_LABEL) != 0u)
    {
        st->label_off[imm_u] = text_pos;
        if (track_fn_labels) st->fn_labels[st->fn_label_cnt++] = imm_u;
        st->last_insn_len = 0u;
        st->last_was_branch = 0u;
        return text_pos;
    }

    const uint32_t dlo = dst & 7u, dhi = dst >> 3;
    const uint32_t slo = src & 7u, shi = src >> 3;
    const uint32_t rex_w = 0x40u | ((sz == 3u) ? 8u : 0u);
    uint8_t buf[10];
    uint32_t len = 0u;

    if (op == WF_MOP_SETCC)
    {
        buf[0] = (uint8_t)(0x40u | dhi); buf[1] = 0x0Fu; buf[2] = (uint8_t)(0x90u | aux); buf[3] = (uint8_t)(0xC0u | dlo);
        buf[4] = (uint8_t)(0x40u | (dhi << 2) | dhi); buf[5] = 0x0Fu; buf[6] = 0xB6u; buf[7] = (uint8_t)(0xC0u | (dlo << 3) | dlo);
        len = 8u;
    }
    else if (op == WF_MOP_LEA_SIB)
    {
        const uint32_t ilo = aux & 7u, ihi = aux >> 3;
        buf[0] = (uint8_t)(0x48u | (dhi << 2) | (ihi << 1) | shi);
        buf[1] = 0x8Du;
        buf[2] = (uint8_t)(0x44u | (dlo << 3));
        buf[3] = (uint8_t)((sz << 6) | (ilo << 3) | slo);
        buf[4] = 0u;
        len = 5u;
    }
    else if (op == WF_MOP_CDQ_IDIV)
    {
        buf[0] = (uint8_t)rex_w; buf[1] = 0x99u; buf[2] = (uint8_t)(rex_w | shi); buf[3] = 0xF7u; buf[4] = (uint8_t)(0xF8u | slo);
        len = 5u;
    }
    else if (op == WF_MOP_XOR_DIV)
    {
        buf[0] = 0x31u; buf[1] = 0xD2u; buf[2] = (uint8_t)(rex_w | shi); buf[3] = 0xF7u; buf[4] = (uint8_t)(0xF0u | slo);
        len = 5u;
    }
    else if (op == WF_MOP_STORE_DISP16)
    {
        const uint32_t rex = rex_w | (dhi << 2) | shi;
        const bool is_sib = (slo == 4u);
        uint32_t p = 0u;
        buf[p++] = 0x66u;
        buf[p++] = (uint8_t)rex;
        buf[p++] = 0x89u;
        if (imm_raw == 0 && slo != 5u)
        {
            buf[p++] = (uint8_t)((dlo << 3) | slo);
            if (is_sib) buf[p++] = 0x24u;
        }
        else if ((int32_t)(int8_t)imm_raw == imm_raw)
        {
            buf[p++] = (uint8_t)(0x40u | (dlo << 3) | slo);
            if (is_sib) buf[p++] = 0x24u;
            buf[p++] = (uint8_t)imm_raw;
        }
        else
        {
            buf[p++] = (uint8_t)(0x80u | (dlo << 3) | slo);
            if (is_sib) buf[p++] = 0x24u;
            memcpy(buf + p, &imm_raw, 4u);
            p += 4u;
        }
        len = p;
    }
    else if (op == WF_MOP_ADD_MI8)
    {
        uint32_t p = 0u;
        buf[p++] = (uint8_t)(rex_w | shi);
        buf[p++] = 0x83u;
        buf[p++] = (uint8_t)(0x80u | slo);
        if (slo == 4u) buf[p++] = 0x24u;
        memcpy(buf + p, &imm_raw, 4u);
        p += 4u;
        buf[p++] = (uint8_t)(((aux ^ 8u) - 8u) & 0xffu);
        len = p;
    }
    else
    {
        // Generic SIB or RIP-reloc/branch op (MEM_DS / 0F_DS)
        const int32_t imm = (fl & (WF_MOP_FLAG_RELOC | WF_MOP_FLAG_BRANCH)) != 0u ? 0 : imm_raw;
        const uint32_t cls = (uint32_t)((int32_t)(int8_t)imm == imm) + (uint32_t)(imm == 0 && slo != 5u);
        const uint32_t idx = (op << 2) | cls;
        const uint64_t tmpl = wf_lut_tmpl[idx];
        const uint32_t meta = wf_lut_meta[idx];
        const uint32_t rex_add = ((dhi << 2) | shi | ((sz == 3u) ? 8u : 0u)) & ((meta >> 8) & 0x0Fu);
        const uint32_t mrm_add = (dlo << 3) | slo;
        const uint32_t sh = meta >> 24;
        uint64_t bytes = tmpl | (uint64_t)rex_add | (((uint64_t)mrm_add | ((uint64_t)(uint32_t)imm << 8)) << sh);
        uint32_t elen = meta & 0x0Fu;
        const uint32_t reg_b = (src << 4) | dst;
        const uint32_t keep = ((meta >> 16) & 0xFFu) & ((reg_b & 0x44u) | 0x20u);
        const uint32_t drop = ((uint8_t)bytes == 0x40u) && (keep == 0u);
        bytes >>= (drop << 3);
        elen -= drop;
        if ((meta & 0x20u) != 0u && slo == 4u)
        {
            uint8_t raw8[8];
            memcpy(raw8, &bytes, 8u);
            const uint32_t mpos = (sh >> 3) - drop;
            const uint32_t pre = mpos + 1u;
            memcpy(buf, raw8, pre);
            buf[pre] = 0x24u;
            if (elen > pre) memcpy(buf + pre + 1u, raw8 + pre, elen - pre);
            len = elen + 1u;
        }
        else
        {
            memcpy(buf, &bytes, 8u);
            len = elen;
        }
    }

    memcpy(out, buf, len);
    const uint32_t new_pos = text_pos + len;
    st->last_insn_len = len;
    st->last_was_branch = 0u;

    if ((fl & WF_MOP_FLAG_BRANCH) != 0u)
    {
        st->patches[st->patch_count++] = (WfBranchPatch){ new_pos - 4u, imm_u };
        st->last_was_branch = 1u;
    }
    else if ((fl & WF_MOP_FLAG_RELOC) != 0u)
    {
        const bool is_call = (op == WF_MOP_CALL_REL32);
        const bool is_rodata = (op == WF_MOP_LEA_RIP && aux != 0u);
        st->relocs[st->reloc_count++] = (WfObjReloc){
            new_pos - 4u,
            is_rodata ? (UINT32_C(0x80000000) | WF_SH_RODATA) : imm_u,
            is_rodata ? ((int32_t)imm_raw - 4) : -4,
            is_call ? R_X86_64_PLT32 : R_X86_64_PC32,
        };
    }
    return new_pos;
}

// Cold handler for non-EV_MOP events (keeps hot direct loop register-pressure-free!)
__attribute__((noinline, cold))
static uint32_t arm2_handle_non_mop_cold(
    WfReplayState* st, const WfUnpackedEv* e, const uint64_t* aux_b, const WfRawRelocAux* rrels,
    uint32_t text_pos, const int trim_mode)
{
    const uint32_t kind = e->kind;
    if (kind == WF_V4C_EV_PROLOG_BEGIN)
    {
        const uint64_t b = aux_b[e->aux_idx];
        st->fn_start_text = text_pos;
        st->fn_start_patch = st->patch_count;
        st->fn_start_reloc = st->reloc_count;
        st->fn_label_cnt = 0u;
        st->fn_used_callee = e->dst;
        st->fn_start_lbl = (uint32_t)b;
        return text_pos;
    }
    if (kind == WF_V4C_EV_PROLOG_TRIM)
    {
        const uint32_t used_callee = e->dst;
        const uint32_t assigned = e->src;
        const uint32_t patched_sub = (uint32_t)e->imm;
        const uint32_t dropped = used_callee - assigned;
        const uint32_t sub_imm_off = st->fn_start_text + 8u + 2u * used_callee;
        memcpy(st->text + sub_imm_off, &patched_sub, 4u);
        if (trim_mode == 0 && dropped != 0u)
        {
            const uint32_t shift = 2u * dropped;
            const uint32_t src_off = st->fn_start_text + 5u + 2u * used_callee;
            const uint32_t dst_off = st->fn_start_text + 5u + 2u * assigned;
            memmove(st->text + dst_off, st->text + src_off, (size_t)(text_pos - src_off));
            text_pos -= shift;
            const uint32_t lcnt = st->fn_label_cnt;
            for (uint32_t li = 0u; li < lcnt; li += 1u)
            {
                const uint32_t lid = st->fn_labels[li];
                if (st->label_off[lid] >= src_off) st->label_off[lid] -= shift;
            }
            const uint32_t pc = st->patch_count;
            for (uint32_t pi = st->fn_start_patch; pi < pc; pi += 1u) st->patches[pi].text_off -= shift;
            const uint32_t rc = st->reloc_count;
            for (uint32_t ri = st->fn_start_reloc; ri < rc; ri += 1u) st->relocs[ri].offset -= shift;
        }
        return text_pos;
    }
    if (kind == WF_V4C_EV_OVERWRITE_LAST)
    {
        text_pos -= st->last_insn_len;
        if (st->last_was_branch != 0u) st->patch_count -= 1u;
        if (e->op == WF_MOP_JCC_REL32 && e->fl == WF_MOP_FLAG_BRANCH)
        {
            const uint64_t bytes = 0x800fULL | ((uint64_t)e->aux << 8);
            memcpy(st->text + text_pos, &bytes, 8u);
            st->patches[st->patch_count++] = (WfBranchPatch){ text_pos + 2u, (uint32_t)e->imm };
            st->last_insn_len = 6u;
            st->last_was_branch = 1u;
            return text_pos + 6u;
        }
        return arm2_emit_slow_u(st, e, text_pos, trim_mode == 0);
    }
    if (kind == WF_V4C_EV_RETARGET_JCC)
    {
        const uint64_t b = aux_b[e->aux_idx];
        const uint32_t old_lbl = (uint32_t)b;
        const uint32_t new_lbl = (uint32_t)(b >> 32);
        const uint32_t pc = st->patch_count;
        for (uint32_t pi = st->fn_start_patch; pi < pc; pi += 1u)
        {
            if (st->patches[pi].label_id == old_lbl) st->patches[pi].label_id = new_lbl;
        }
        return text_pos;
    }
    if (kind == WF_V4C_EV_FLUSHED_SUB_PATCH)
    {
        const uint64_t b = aux_b[e->aux_idx];
        const uint32_t used_callee = e->dst;
        const uint32_t needed = (uint32_t)e->imm;
        const uint32_t fn_start_lbl = (uint32_t)b;
        const uint32_t patch_off = st->label_off[fn_start_lbl] + 8u + 2u * used_callee;
        memcpy(st->text + patch_off, &needed, 4u);
        return text_pos;
    }
    if (kind == WF_V4C_EV_RAW_RELOC)
    {
        const WfRawRelocAux* rr = &rrels[e->aux_idx];
        memcpy(st->text + text_pos, rr->bytes, rr->n);
        st->relocs[st->reloc_count++] = (WfObjReloc){ text_pos + rr->disp_off, rr->sym_idx, rr->addend, rr->rtype };
        return text_pos + rr->n;
    }
    if (kind == WF_V4C_EV_TILE_PATCH)
    {
        st->text_used = text_pos;
        wf_patch_tile_branches(st);
        return text_pos;
    }
    return text_pos;
}

// =========================================================================
// ARM 2a: direct_opt — Clean unpacked LUT, zero NO_REX/reg_mode branches,
// separate fl==0 / LABEL / BRANCH / CALL fast paths (bit-identical)
// =========================================================================
__attribute__((noinline, aligned(64)))
static void replay_arm2_opt(WfReplayState* st, const WfCompactTrace* tr)
{
    st->mop_count = 0u;
    st->text_used = 0u;
    st->patch_count = 0u;
    st->reloc_count = 0u;
    st->fn_label_cnt = 0u;
    st->rpad_wasted_bytes = 0u;

    const WfUnpackedEv* const restrict uevs = tr->uevs;
    const uint64_t* const restrict aux_b = tr->aux_b;
    const WfRawRelocAux* const restrict rrels = tr->raw_relocs;
    uint8_t* const restrict text_base = st->text;
    uint32_t* const restrict label_off = st->label_off;
    uint32_t* const restrict fn_labels = st->fn_labels;
    WfBranchPatch* const restrict patches = st->patches;
    WfObjReloc* const restrict relocs = st->relocs;
    const uint32_t n = tr->ev_count;

    uint32_t text_pos = 0u;
    uint32_t pc = 0u;
    uint32_t rc = 0u;
    uint32_t lbl_cnt = 0u;
    uint32_t last_len = 0u;
    uint32_t last_br = 0u;

    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const WfUnpackedEv* const e = &uevs[i];
        if (BUSTER_LIKELY(e->kind == WF_V4C_EV_MOP))
        {
            const uint32_t fl = e->fl;
            const uint32_t op = e->op;
            const uint32_t imm_u = (uint32_t)e->imm;
            if (BUSTER_LIKELY(fl == 0u))
            {
                const int32_t imm = e->imm;
                const uint32_t dst = e->dst;
                const uint32_t src = e->src;
                const uint32_t sz = e->sz;
                const uint32_t slo = src & 7u;
                const uint32_t cls = (uint32_t)((int32_t)(int8_t)imm == imm) + (uint32_t)(imm == 0 && slo != 5u);
                const uint32_t idx = (op << 2) | cls;
                const uint32_t meta = wf_lut_meta[idx];
                const uint32_t slow = (meta & 0x10u) | ((meta & 0x20u) & ((slo == 4u) ? 0x20u : 0u));
                if (BUSTER_UNLIKELY(slow != 0u))
                {
                    st->patch_count = pc; st->reloc_count = rc; st->fn_label_cnt = lbl_cnt;
                    text_pos = arm2_emit_slow_u(st, e, text_pos, true);
                    pc = st->patch_count; rc = st->reloc_count; lbl_cnt = st->fn_label_cnt;
                    last_len = st->last_insn_len; last_br = st->last_was_branch;
                    continue;
                }
                const uint64_t tmpl = wf_lut_tmpl[idx];
                const uint32_t r_reg = __builtin_unpredictable((meta & 0xC0u) != 0u) ? dst : src;
                const uint32_t r_rm = __builtin_unpredictable((meta & 0x40u) != 0u) ? src : dst;
                const uint32_t raw_rex = (((sz == 3u) ? 8u : 0u) | ((r_reg >> 3) << 2) | (r_rm >> 3));
                const uint32_t rex_add = raw_rex & ((meta >> 8) & 0x0Fu);
                const uint32_t mrm_bits = ((r_reg & 7u) << 3) | (r_rm & 7u);
                uint64_t bytes = tmpl | (uint64_t)rex_add | (((uint64_t)mrm_bits | ((uint64_t)imm_u << 8)) << (meta >> 24));
                const uint32_t keep = ((meta >> 16) & 0xFFu) & ((((src << 4) | dst) & 0x44u) | 0x20u);
                const uint32_t drop = (uint32_t)((uint8_t)bytes == 0x40u && keep == 0u);
                bytes >>= (drop << 3);
                const uint32_t len = (meta & 0x0Fu) - drop;
                memcpy(text_base + text_pos, &bytes, 8u);
                text_pos += len;
                last_len = len;
                last_br = 0u;
            }
            else if (fl == WF_MOP_FLAG_LABEL)
            {
                label_off[imm_u] = text_pos;
                fn_labels[lbl_cnt++] = imm_u;
                last_len = 0u;
                last_br = 0u;
            }
            else if (fl == WF_MOP_FLAG_BRANCH && op != WF_MOP_LEA_RIP)
            {
                const bool is_jcc = (op == WF_MOP_JCC_REL32);
                const uint64_t bytes = __builtin_unpredictable(is_jcc) ? (0x800fULL | ((uint64_t)e->aux << 8)) : 0xe9ULL;
                const uint32_t len = __builtin_unpredictable(is_jcc) ? 6u : 5u;
                memcpy(text_base + text_pos, &bytes, 8u);
                patches[pc++] = (WfBranchPatch){ text_pos + len - 4u, imm_u };
                text_pos += len;
                last_len = len;
                last_br = 1u;
            }
            else if (fl == WF_MOP_FLAG_RELOC && op == WF_MOP_CALL_REL32)
            {
                const uint64_t bytes = 0xe8ULL;
                memcpy(text_base + text_pos, &bytes, 8u);
                relocs[rc++] = (WfObjReloc){ text_pos + 1u, imm_u, -4, R_X86_64_PLT32 };
                text_pos += 5u;
                last_len = 5u;
                last_br = 0u;
            }
            else
            {
                st->patch_count = pc; st->reloc_count = rc; st->fn_label_cnt = lbl_cnt;
                text_pos = arm2_emit_slow_u(st, e, text_pos, true);
                pc = st->patch_count; rc = st->reloc_count; lbl_cnt = st->fn_label_cnt;
                last_len = st->last_insn_len; last_br = st->last_was_branch;
            }
        }
        else
        {
            st->patch_count = pc; st->reloc_count = rc; st->fn_label_cnt = lbl_cnt;
            st->last_insn_len = last_len; st->last_was_branch = last_br;
            text_pos = arm2_handle_non_mop_cold(st, e, aux_b, rrels, text_pos, 0);
            pc = st->patch_count; rc = st->reloc_count; lbl_cnt = st->fn_label_cnt;
            last_len = st->last_insn_len; last_br = st->last_was_branch;
        }
    }
    st->text_used = text_pos;
    st->patch_count = pc;
    st->reloc_count = rc;
    st->fn_label_cnt = lbl_cnt;
}

// =========================================================================
// ARM 2b / 2c: direct_branchless & direct_notrim — 100% BRANCHLESS across
// fl==0, LABEL, JCC/JMP, AND CALL! Zero ternary branches (cmov/bitmasks)!
// =========================================================================
static inline __attribute__((always_inline)) void replay_arm2_branchless_impl(
    WfReplayState* st, const WfCompactTrace* tr, const int trim_mode)
{
    st->mop_count = 0u;
    st->text_used = 0u;
    st->patch_count = 0u;
    st->reloc_count = 0u;
    st->fn_label_cnt = 0u;
    st->rpad_wasted_bytes = 0u;

    const WfUnpackedEv* const restrict uevs = tr->uevs;
    const uint64_t* const restrict aux_b = tr->aux_b;
    const WfRawRelocAux* const restrict rrels = tr->raw_relocs;
    uint8_t* const restrict text_base = st->text;
    uint32_t* const restrict label_off = st->label_off;
    uint32_t* const restrict fn_labels = st->fn_labels;
    WfBranchPatch* const restrict patches = st->patches;
    WfObjReloc* const restrict relocs = st->relocs;
    const uint32_t n = tr->ev_count;

    uint32_t text_pos = 0u;
    uint32_t pc = 0u;
    uint32_t rc = 0u;
    uint32_t lbl_cnt = 0u;
    uint32_t last_len = 0u;
    uint32_t last_br = 0u;

    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const WfUnpackedEv* const e = &uevs[i];
        if (BUSTER_LIKELY(e->kind == WF_V4C_EV_MOP))
        {
            const uint32_t op = e->op;
            const uint32_t fl = e->fl;
            const uint32_t dst = e->dst;
            const uint32_t src = e->src;
            const int32_t imm = e->imm;
            const uint32_t imm_u = (uint32_t)imm;
            const uint32_t slo = src & 7u;
            const uint32_t cls = (uint32_t)((int32_t)(int8_t)imm == imm) + (uint32_t)(imm == 0 && slo != 5u);
            const uint32_t idx = (op << 2) | cls;
            const uint32_t meta = wf_lut_meta[idx];
            const uint32_t slow = (fl & WF_MOP_FLAG_RAW) | (meta & 0x10u) |
                                  ((meta & 0x20u) & ((slo == 4u) ? 0x20u : 0u));
            if (BUSTER_UNLIKELY(slow != 0u))
            {
                st->patch_count = pc; st->reloc_count = rc; st->fn_label_cnt = lbl_cnt;
                text_pos = arm2_emit_slow_u(st, e, text_pos, trim_mode == 0);
                pc = st->patch_count; rc = st->reloc_count; lbl_cnt = st->fn_label_cnt;
                last_len = st->last_insn_len; last_br = st->last_was_branch;
                continue;
            }
            const uint64_t tmpl = wf_lut_tmpl[idx];
            const uint32_t sz = e->sz;
            const uint32_t r_reg = __builtin_unpredictable((meta & 0xC0u) != 0u) ? dst : src;
            const uint32_t r_rm = __builtin_unpredictable((meta & 0x40u) != 0u) ? src : dst;
            const uint32_t raw_rex = (((sz == 3u) ? 8u : 0u) | ((r_reg >> 3) << 2) | (r_rm >> 3));
            const uint32_t rex_add = raw_rex & ((meta >> 8) & 0x0Fu);
            const uint32_t mrm_std = ((r_reg & 7u) << 3) | (r_rm & 7u);
            const uint32_t fl0_mask = 0u - (uint32_t)(fl == 0u);
            const uint32_t mrm_bits = (mrm_std & fl0_mask) | ((uint32_t)e->aux & ~fl0_mask);
            const uint32_t imm_b = imm_u & fl0_mask;
            uint64_t bytes = tmpl | (uint64_t)rex_add | (((uint64_t)mrm_bits | ((uint64_t)imm_b << 8)) << (meta >> 24));
            const uint32_t keep = ((meta >> 16) & 0xFFu) & ((((src << 4) | dst) & 0x44u) | 0x20u);
            const uint32_t drop = (uint32_t)((uint8_t)bytes == 0x40u && keep == 0u);
            bytes >>= (drop << 3);
            const uint32_t len = (meta & 0x0Fu) - drop;
            memcpy(text_base + text_pos, &bytes, 8u);
            const uint32_t new_pos = text_pos + len;

            const uint32_t is_lbl = (fl == WF_MOP_FLAG_LABEL);
            const uint32_t is_br = (fl == WF_MOP_FLAG_BRANCH);
            const uint32_t is_rel = (fl == WF_MOP_FLAG_RELOC);
            label_off[__builtin_unpredictable(is_lbl != 0u) ? imm_u : WF_MAX_LABELS] = text_pos;
            if (trim_mode == 0)
            {
                fn_labels[lbl_cnt] = imm_u;
                lbl_cnt += is_lbl;
            }
            patches[pc] = (WfBranchPatch){ new_pos - 4u, imm_u };
            pc += is_br;
            relocs[rc] = (WfObjReloc){ text_pos + 1u, imm_u, -4, R_X86_64_PLT32 };
            rc += is_rel;

            text_pos = new_pos;
            last_len = len;
            last_br = is_br;
        }
        else
        {
            st->patch_count = pc; st->reloc_count = rc; st->fn_label_cnt = lbl_cnt;
            st->last_insn_len = last_len; st->last_was_branch = last_br;
            text_pos = arm2_handle_non_mop_cold(st, e, aux_b, rrels, text_pos, trim_mode);
            pc = st->patch_count; rc = st->reloc_count; lbl_cnt = st->fn_label_cnt;
            last_len = st->last_insn_len; last_br = st->last_was_branch;
        }
    }
    st->text_used = text_pos;
    st->patch_count = pc;
    st->reloc_count = rc;
    st->fn_label_cnt = lbl_cnt;
}

__attribute__((noinline, aligned(64)))
static void replay_arm2_branchless(WfReplayState* st, const WfCompactTrace* tr)
{
    replay_arm2_branchless_impl(st, tr, 0);
}

__attribute__((noinline, aligned(64)))
static void replay_arm2_notrim(WfReplayState* st, const WfCompactTrace* tr)
{
    replay_arm2_branchless_impl(st, tr, 2);
}

// =========================================================================
// ARM 2d: direct_fixed_floor — THEORETICAL PHYSICAL FLOOR!
// Drops #5239 compact narrowing, drops bare-REX omission, drops #5302 trim!
// Zero ternary branches!
// =========================================================================
__attribute__((noinline, aligned(64)))
static void replay_arm2_fixed_floor(WfReplayState* st, const WfCompactTrace* tr)
{
    st->mop_count = 0u;
    st->text_used = 0u;
    st->patch_count = 0u;
    st->reloc_count = 0u;
    st->fn_label_cnt = 0u;
    st->rpad_wasted_bytes = 0u;

    const WfUnpackedEv* const restrict uevs = tr->uevs;
    const uint64_t* const restrict aux_b = tr->aux_b;
    const WfRawRelocAux* const restrict rrels = tr->raw_relocs;
    uint8_t* const restrict text_base = st->text;
    uint32_t* const restrict label_off = st->label_off;
    WfBranchPatch* const restrict patches = st->patches;
    WfObjReloc* const restrict relocs = st->relocs;
    const uint32_t n = tr->ev_count;

    uint32_t text_pos = 0u;
    uint32_t pc = 0u;
    uint32_t rc = 0u;
    uint32_t last_len = 0u;
    uint32_t last_br = 0u;

    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const WfUnpackedEv* const e = &uevs[i];
        if (BUSTER_LIKELY(e->kind == WF_V4C_EV_MOP))
        {
            const uint32_t op = e->op;
            const uint32_t fl = e->fl;
            const uint32_t dst = e->dst;
            const uint32_t src = e->src;
            const uint32_t imm_u = (uint32_t)e->imm;
            const uint32_t meta = wf_lut_fixed_meta[op];
            const uint32_t slow = (fl & WF_MOP_FLAG_RAW) | (meta & 0x10u) |
                                  ((meta & 0x20u) & (((src & 7u) == 4u) ? 0x20u : 0u));
            if (BUSTER_UNLIKELY(slow != 0u))
            {
                st->patch_count = pc; st->reloc_count = rc;
                text_pos = arm2_emit_slow_u(st, e, text_pos, false);
                pc = st->patch_count; rc = st->reloc_count;
                last_len = st->last_insn_len; last_br = st->last_was_branch;
                continue;
            }
            const uint64_t tmpl = wf_lut_fixed_tmpl[op];
            const uint32_t sz = e->sz;
            const uint32_t r_reg = __builtin_unpredictable((meta & 0xC0u) != 0u) ? dst : src;
            const uint32_t r_rm = __builtin_unpredictable((meta & 0x40u) != 0u) ? src : dst;
            const uint32_t raw_rex = (((sz == 3u) ? 8u : 0u) | ((r_reg >> 3) << 2) | (r_rm >> 3));
            const uint32_t rex_add = raw_rex & ((meta >> 8) & 0x0Fu);
            const uint32_t mrm_std = ((r_reg & 7u) << 3) | (r_rm & 7u);
            const uint32_t fl0_mask = 0u - (uint32_t)(fl == 0u);
            const uint32_t mrm_bits = (mrm_std & fl0_mask) | ((uint32_t)e->aux & ~fl0_mask);
            const uint32_t imm_b = imm_u & fl0_mask;
            const uint64_t bytes = tmpl | (uint64_t)rex_add | (((uint64_t)mrm_bits | ((uint64_t)imm_b << 8)) << (meta >> 24));
            const uint32_t len = meta & 0x0Fu;
            memcpy(text_base + text_pos, &bytes, 8u);
            const uint32_t new_pos = text_pos + len;

            const uint32_t is_lbl = (fl == WF_MOP_FLAG_LABEL);
            const uint32_t is_br = (fl == WF_MOP_FLAG_BRANCH);
            const uint32_t is_rel = (fl == WF_MOP_FLAG_RELOC);
            label_off[__builtin_unpredictable(is_lbl != 0u) ? imm_u : WF_MAX_LABELS] = text_pos;
            patches[pc] = (WfBranchPatch){ new_pos - 4u, imm_u };
            pc += is_br;
            relocs[rc] = (WfObjReloc){ text_pos + 1u, imm_u, -4, R_X86_64_PLT32 };
            rc += is_rel;

            text_pos = new_pos;
            last_len = len;
            last_br = is_br;
        }
        else
        {
            st->patch_count = pc; st->reloc_count = rc;
            st->last_insn_len = last_len; st->last_was_branch = last_br;
            text_pos = arm2_handle_non_mop_cold(st, e, aux_b, rrels, text_pos, 2);
            pc = st->patch_count; rc = st->reloc_count;
            last_len = st->last_insn_len; last_br = st->last_was_branch;
        }
    }
    st->text_used = text_pos;
    st->patch_count = pc;
    st->reloc_count = rc;
}

// =========================================================================
// ARM 2e: direct_call — Out-of-line noinline optimized helper (ONLY Arm 2
// variant that fits <= 12 KB .text.wf_hot_be L1I budget, bit-identical!)
// =========================================================================
__attribute__((noinline, aligned(64)))
static uint32_t arm2_emit_opt_noinline(WfReplayState* st, const WfUnpackedEv* e, uint32_t text_pos)
{
    const uint32_t op = e->op;
    const uint32_t fl = e->fl;
    const uint32_t dst = e->dst;
    const uint32_t src = e->src;
    const int32_t imm = e->imm;
    const uint32_t imm_u = (uint32_t)imm;
    const uint32_t slo = src & 7u;
    const uint32_t cls = (uint32_t)((int32_t)(int8_t)imm == imm) + (uint32_t)(imm == 0 && slo != 5u);
    const uint32_t idx = (op << 2) | cls;
    const uint32_t meta = wf_lut_meta[idx];
    const uint32_t slow = (fl & WF_MOP_FLAG_RAW) | (meta & 0x10u) |
                          ((meta & 0x20u) & ((slo == 4u) ? 0x20u : 0u));
    if (BUSTER_UNLIKELY(slow != 0u))
    {
        return arm2_emit_slow_u(st, e, text_pos, true);
    }
    const uint64_t tmpl = wf_lut_tmpl[idx];
    const uint32_t sz = e->sz;
    const uint32_t r_reg = __builtin_unpredictable((meta & 0xC0u) != 0u) ? dst : src;
    const uint32_t r_rm = __builtin_unpredictable((meta & 0x40u) != 0u) ? src : dst;
    const uint32_t raw_rex = (((sz == 3u) ? 8u : 0u) | ((r_reg >> 3) << 2) | (r_rm >> 3));
    const uint32_t rex_add = raw_rex & ((meta >> 8) & 0x0Fu);
    const uint32_t mrm_std = ((r_reg & 7u) << 3) | (r_rm & 7u);
    const uint32_t fl0_mask = 0u - (uint32_t)(fl == 0u);
    const uint32_t mrm_bits = (mrm_std & fl0_mask) | ((uint32_t)e->aux & ~fl0_mask);
    const uint32_t imm_b = imm_u & fl0_mask;
    uint64_t bytes = tmpl | (uint64_t)rex_add | (((uint64_t)mrm_bits | ((uint64_t)imm_b << 8)) << (meta >> 24));
    const uint32_t keep = ((meta >> 16) & 0xFFu) & ((((src << 4) | dst) & 0x44u) | 0x20u);
    const uint32_t drop = (uint32_t)((uint8_t)bytes == 0x40u && keep == 0u);
    bytes >>= (drop << 3);
    const uint32_t len = (meta & 0x0Fu) - drop;
    memcpy(st->text + text_pos, &bytes, 8u);
    const uint32_t new_pos = text_pos + len;

    const uint32_t is_lbl = (fl == WF_MOP_FLAG_LABEL);
    const uint32_t is_br = (fl == WF_MOP_FLAG_BRANCH);
    const uint32_t is_rel = (fl == WF_MOP_FLAG_RELOC);
    st->label_off[__builtin_unpredictable(is_lbl != 0u) ? imm_u : WF_MAX_LABELS] = text_pos;
    const uint32_t lc = st->fn_label_cnt;
    st->fn_labels[lc] = imm_u;
    st->fn_label_cnt = lc + is_lbl;
    const uint32_t pc = st->patch_count;
    st->patches[pc] = (WfBranchPatch){ new_pos - 4u, imm_u };
    st->patch_count = pc + is_br;
    const uint32_t rc = st->reloc_count;
    st->relocs[rc] = (WfObjReloc){ text_pos + 1u, imm_u, -4, R_X86_64_PLT32 };
    st->reloc_count = rc + is_rel;

    st->last_insn_len = len;
    st->last_was_branch = is_br;
    return new_pos;
}

__attribute__((noinline, aligned(64)))
static void replay_arm2_call(WfReplayState* st, const WfCompactTrace* tr)
{
    st->mop_count = 0u;
    st->text_used = 0u;
    st->patch_count = 0u;
    st->reloc_count = 0u;
    st->fn_label_cnt = 0u;
    st->rpad_wasted_bytes = 0u;

    const WfUnpackedEv* const restrict uevs = tr->uevs;
    const uint64_t* const restrict aux_b = tr->aux_b;
    const WfRawRelocAux* const restrict rrels = tr->raw_relocs;
    const uint32_t n = tr->ev_count;
    uint32_t text_pos = 0u;

    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const WfUnpackedEv* const e = &uevs[i];
        if (BUSTER_LIKELY(e->kind == WF_V4C_EV_MOP))
        {
            text_pos = arm2_emit_opt_noinline(st, e, text_pos);
        }
        else
        {
            text_pos = arm2_handle_non_mop_cold(st, e, aux_b, rrels, text_pos, 0);
        }
    }
    st->text_used = text_pos;
}

static bool load_trace(const char* path, WfCompactTrace* out)
{
    FILE* fp = fopen(path, "rb");
    if (!fp) { perror(path); return false; }
    fseek(fp, 0, SEEK_END);
    const long fsz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    const uint32_t nrec = (uint32_t)((size_t)fsz / sizeof(WfTraceDiskRec));
    WfTraceDiskRec* raw = (WfTraceDiskRec*)malloc((size_t)nrec * sizeof(WfTraceDiskRec));
    if (fread(raw, sizeof(WfTraceDiskRec), nrec, fp) != nrec) { fclose(fp); free(raw); return false; }
    fclose(fp);

    out->evs = (uint64_t*)aligned_alloc(64, ((size_t)nrec + 16u) * sizeof(uint64_t));
    out->uevs = (WfUnpackedEv*)aligned_alloc(64, ((size_t)nrec + 16u) * sizeof(WfUnpackedEv));
    out->aux_b = (uint64_t*)aligned_alloc(64, ((size_t)nrec + 16u) * sizeof(uint64_t));
    out->raw_relocs = (WfRawRelocAux*)calloc(4096u, sizeof(WfRawRelocAux));
    uint32_t ec = 0u, mc = 0u, ac = 0u, rrc = 0u;
    for (uint32_t i = 0u; i < nrec; i += 1u)
    {
        const uint64_t a = raw[i].a;
        const uint32_t kind = (uint32_t)(a >> 24) & 0xffu;
        out->evs[ec] = a;
        WfUnpackedEv u;
        memset(&u, 0, sizeof(u));
        u.kind = (uint8_t)kind;
        u.imm = (int32_t)(uint32_t)(a >> 32);
        if (kind == WF_V4C_EV_MOP || kind == WF_V4C_EV_OVERWRITE_LAST)
        {
            const uint32_t lo = (uint32_t)a;
            u.op = (uint8_t)(lo & 0x3fu);
            u.sz = (uint8_t)((lo >> 6) & 3u);
            u.dst = (uint8_t)((lo >> 8) & 15u);
            u.src = (uint8_t)((lo >> 12) & 15u);
            u.aux = (uint8_t)((lo >> 16) & 15u);
            u.fl = (uint8_t)((lo >> 20) & 15u);
            if (kind == WF_V4C_EV_MOP) mc += 1u;
        }
        else if (kind == WF_V4C_EV_RAW_RELOC)
        {
            WfRawRelocAux rr;
            memset(&rr, 0, sizeof(rr));
            rr.n = (uint8_t)(a & 0xffu);
            rr.disp_off = (uint8_t)((a >> 8) & 0xffu);
            rr.rtype = (uint16_t)((a >> 16) & 0xffu);
            rr.sym_idx = (uint32_t)(a >> 32);
            rr.addend = (int32_t)(uint32_t)raw[i].b;
            if (i + 1u < nrec)
            {
                i += 1u;
                memcpy(rr.bytes, &raw[i].a, 8u);
                memcpy(rr.bytes + 8u, &raw[i].b, 8u);
            }
            u.aux_idx = rrc;
            out->raw_relocs[rrc++] = rr;
        }
        else
        {
            u.dst = (uint8_t)(a & 0xffu);
            u.src = (uint8_t)((a >> 8) & 0xffu);
            u.aux_idx = ac;
            out->aux_b[ac++] = raw[i].b;
        }
        out->uevs[ec++] = u;
    }
    free(raw);
    out->ev_count = ec;
    out->mop_count = mc;
    out->aux_count = ac;
    out->raw_reloc_count = rrc;
    return true;
}

static bool verify_gold(const char* arm_name, const WfReplayState* st, const char* gold_prefix)
{
    char ptext[1024], preloc[1024];
    snprintf(ptext, sizeof(ptext), "%s.gold.text", gold_prefix);
    snprintf(preloc, sizeof(preloc), "%s.gold.relocs", gold_prefix);
    FILE* ft = fopen(ptext, "rb");
    FILE* fr = fopen(preloc, "rb");
    if (!ft || !fr) { fprintf(stderr, "Missing gold files for %s\n", gold_prefix); return false; }
    fseek(ft, 0, SEEK_END); const size_t gtsz = (size_t)ftell(ft); fseek(ft, 0, SEEK_SET);
    fseek(fr, 0, SEEK_END); const size_t grsz = (size_t)ftell(fr); fseek(fr, 0, SEEK_SET);
    uint8_t* gt = (uint8_t*)malloc(gtsz + 1u);
    uint8_t* gr = (uint8_t*)malloc(grsz + 1u);
    if (fread(gt, 1, gtsz, ft) != gtsz || fread(gr, 1, grsz, fr) != grsz) { fclose(ft); fclose(fr); return false; }
    fclose(ft); fclose(fr);

    bool ok = true;
    if (st->text_used != gtsz || memcmp(st->text, gt, gtsz) != 0)
    {
        size_t diff_at = 0;
        const size_t lim = st->text_used < gtsz ? st->text_used : gtsz;
        while (diff_at < lim && st->text[diff_at] == gt[diff_at]) diff_at++;
        fprintf(stderr, "VERIFY FAIL [%s] .text: got=%u gold=%zu first_diff=%zu (got=0x%02x gold=0x%02x)\n",
                arm_name, st->text_used, gtsz, diff_at,
                diff_at < st->text_used ? st->text[diff_at] : 0,
                diff_at < gtsz ? gt[diff_at] : 0);
        ok = false;
    }
    const size_t rbytes = (size_t)st->reloc_count * sizeof(WfObjReloc);
    if (rbytes != grsz || memcmp(st->relocs, gr, grsz) != 0)
    {
        fprintf(stderr, "VERIFY FAIL [%s] relocs: got=%zu B (%u) gold=%zu B (%zu)\n",
                arm_name, rbytes, st->reloc_count, grsz, grsz / sizeof(WfObjReloc));
        ok = false;
    }
    if (ok)
    {
        printf("VERIFY PASS [%s]: .text=%u B BIT-IDENTICAL, relocs=%u BIT-IDENTICAL\n",
               arm_name, st->text_used, st->reloc_count);
    }
    free(gt); free(gr);
    return ok;
}

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

int main(int argc, char** argv)
{
    const char* trace_path = NULL;
    const char* arm = "stock";
    const char* gold_prefix = NULL;
    uint32_t reps = 100u;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--trace") == 0 && i + 1 < argc) trace_path = argv[++i];
        else if (strcmp(argv[i], "--arm") == 0 && i + 1 < argc) arm = argv[++i];
        else if (strcmp(argv[i], "--verify") == 0 && i + 1 < argc) gold_prefix = argv[++i];
        else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc) reps = (uint32_t)strtoul(argv[++i], NULL, 10);
    }
    if (!trace_path)
    {
        fprintf(stderr, "usage: wf_v4c_replay --trace FILE [--arm stock|stock_unpacked|direct_opt|direct_branchless|direct_notrim|direct_fixed_floor|direct_call] [--reps N] [--verify GOLD_PREFIX]\n");
        return 2;
    }

    wf_direct_lut_init();
    WfCompactTrace tr;
    if (!load_trace(trace_path, &tr)) return 1;

    WfReplayState* st = (WfReplayState*)aligned_alloc(64, (sizeof(WfReplayState) + 63u) & ~63u);
    memset(st, 0, sizeof(*st));
    st->fn_labels = (uint32_t*)aligned_alloc(64, (WF_MAX_LABELS + 16u) * sizeof(uint32_t));
    st->text = (uint8_t*)mmap(NULL, WF_TEXT_CAP, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    (void)madvise(st->text, WF_TEXT_CAP, MADV_HUGEPAGE);
    st->patches = (WfBranchPatch*)aligned_alloc(64, (WF_MAX_PATCHES + 16u) * sizeof(WfBranchPatch));
    st->relocs = (WfObjReloc*)aligned_alloc(64, (WF_MAX_RELOCS + 16u) * sizeof(WfObjReloc));
    memset(st->text, 0, 1u << 20);

    if (gold_prefix != NULL)
    {
        bool all_ok = true;
        replay_arm1_stock_packed(st, &tr);
        all_ok &= verify_gold("stock", st, gold_prefix);
        replay_arm1_stock_unpacked(st, &tr);
        all_ok &= verify_gold("stock_unpacked", st, gold_prefix);
        replay_arm2_opt(st, &tr);
        all_ok &= verify_gold("direct_opt", st, gold_prefix);
        replay_arm2_branchless(st, &tr);
        all_ok &= verify_gold("direct_branchless", st, gold_prefix);
        replay_arm2_call(st, &tr);
        all_ok &= verify_gold("direct_call", st, gold_prefix);
        replay_arm2_notrim(st, &tr);
        printf("INFO [direct_notrim]: .text=%u B, relocs=%u\n", st->text_used, st->reloc_count);
        replay_arm2_fixed_floor(st, &tr);
        printf("INFO [direct_fixed_floor]: .text=%u B (+%d B bloat vs post-#5239), relocs=%u\n",
               st->text_used, (int)st->text_used, st->reloc_count);
        return all_ok ? 0 : 1;
    }

    int mode = -1;
    if (strcmp(arm, "stock") == 0) mode = 0;
    else if (strcmp(arm, "stock_unpacked") == 0) mode = 1;
    else if (strcmp(arm, "direct_opt") == 0) mode = 2;
    else if (strcmp(arm, "direct_branchless") == 0) mode = 3;
    else if (strcmp(arm, "direct_notrim") == 0) mode = 4;
    else if (strcmp(arm, "direct_fixed_floor") == 0) mode = 5;
    else if (strcmp(arm, "direct_call") == 0) mode = 6;
    else { fprintf(stderr, "Unknown arm: %s\n", arm); return 2; }

    // Warmup
    if (mode == 0) replay_arm1_stock_packed(st, &tr);
    else if (mode == 1) replay_arm1_stock_unpacked(st, &tr);
    else if (mode == 2) replay_arm2_opt(st, &tr);
    else if (mode == 3) replay_arm2_branchless(st, &tr);
    else if (mode == 4) replay_arm2_notrim(st, &tr);
    else if (mode == 5) replay_arm2_fixed_floor(st, &tr);
    else replay_arm2_call(st, &tr);

    const uint64_t t0 = now_ns();
    uint64_t sink = 0u;
    for (uint32_t r = 0u; r < reps; r += 1u)
    {
        if (mode == 0) replay_arm1_stock_packed(st, &tr);
        else if (mode == 1) replay_arm1_stock_unpacked(st, &tr);
        else if (mode == 2) replay_arm2_opt(st, &tr);
        else if (mode == 3) replay_arm2_branchless(st, &tr);
        else if (mode == 4) replay_arm2_notrim(st, &tr);
        else if (mode == 5) replay_arm2_fixed_floor(st, &tr);
        else replay_arm2_call(st, &tr);
        sink += st->text_used + st->text[st->text_used > 0 ? st->text_used - 1u : 0u];
    }
    const uint64_t t1 = now_ns();
    const double ms_per_iter = reps != 0u ? ((double)(t1 - t0) / (double)reps / 1e6) : 0.0;
    printf("REPLAY arm=%s reps=%u evs=%u mops=%u text=%u ms_per_iter=%.4f sink=%llu\n",
           arm, reps, tr.ev_count, tr.mop_count, st->text_used, ms_per_iter, (unsigned long long)sink);
    return 0;
}
