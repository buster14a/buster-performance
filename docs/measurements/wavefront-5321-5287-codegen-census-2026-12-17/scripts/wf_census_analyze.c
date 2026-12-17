// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exact WFC1 stream analyzer for buster#5321 (wf_encode_flush peephole/BB-cache census)
// and buster#5287 (post-#5356 struct-copy & local zero-init histogram).
#define _GNU_SOURCE
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "wf_census_schema.h"

// Exact copy of WfReg and WfMopOp enums and encoding tables from c_wavefront_base.h / c_wavefront_encode.c
enum WfReg
{
    WF_REG_RAX = 0, WF_REG_RCX = 1, WF_REG_RDX = 2, WF_REG_RBX = 3,
    WF_REG_RSP = 4, WF_REG_RBP = 5, WF_REG_RSI = 6, WF_REG_RDI = 7,
    WF_REG_R8 = 8, WF_REG_R9 = 9, WF_REG_R10 = 10, WF_REG_R11 = 11,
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
    WF_MOP_COUNT = 64,
};

#define BUSTER_WF_MOP_FLAG_RELOC 1u
#define BUSTER_WF_MOP_FLAG_BRANCH 2u
#define BUSTER_WF_MOP_FLAG_LABEL 4u
#define BUSTER_WF_MOP_FLAG_RAW 8u

static const uint8_t wf_enc_len[64] = {
    [WF_MOP_NOP] = 0, [WF_MOP_LABEL] = 0, [WF_MOP_RET] = 1, [WF_MOP_LEAVE_RET] = 2,
    [WF_MOP_PUSH_R] = 2, [WF_MOP_POP_R] = 2, [WF_MOP_MOV_RR] = 3, [WF_MOP_ADD_RR] = 3,
    [WF_MOP_SUB_RR] = 3, [WF_MOP_AND_RR] = 3, [WF_MOP_OR_RR] = 3, [WF_MOP_XOR_RR] = 3,
    [WF_MOP_CMP_RR] = 3, [WF_MOP_TEST_RR] = 3, [WF_MOP_IMUL_RR] = 4, [WF_MOP_NEG_R] = 3,
    [WF_MOP_NOT_R] = 3, [WF_MOP_SHL_CL] = 3, [WF_MOP_SHR_CL] = 3, [WF_MOP_SAR_CL] = 3,
    [WF_MOP_SHL_RI] = 4, [WF_MOP_SHR_RI] = 4, [WF_MOP_SAR_RI] = 4, [WF_MOP_MOV_RI32] = 7,
    [WF_MOP_ADD_RI] = 7, [WF_MOP_SUB_RI] = 7, [WF_MOP_AND_RI] = 7, [WF_MOP_OR_RI] = 7,
    [WF_MOP_XOR_RI] = 7, [WF_MOP_CMP_RI] = 7, [WF_MOP_LOAD_DISP] = 7, [WF_MOP_LOAD_DISP8U] = 8,
    [WF_MOP_LOAD_DISP8S] = 8, [WF_MOP_LOAD_DISP16U] = 8, [WF_MOP_LOAD_DISP16S] = 8, [WF_MOP_LOAD_DISP32S] = 7,
    [WF_MOP_STORE_DISP] = 7, [WF_MOP_STORE_DISP8] = 7, [WF_MOP_STORE_DISP16] = 8, [WF_MOP_LEA_DISP] = 7,
    [WF_MOP_LEA_RIP] = 7, [WF_MOP_LOAD_RIP] = 7, [WF_MOP_STORE_RIP] = 7, [WF_MOP_ADD_MEM] = 7,
    [WF_MOP_SUB_MEM] = 7, [WF_MOP_AND_MEM] = 7, [WF_MOP_OR_MEM] = 7, [WF_MOP_XOR_MEM] = 7,
    [WF_MOP_CMP_MEM] = 7, [WF_MOP_CDQ_IDIV] = 5, [WF_MOP_XOR_DIV] = 5, [WF_MOP_SETCC] = 8,
    [WF_MOP_JCC_REL32] = 6, [WF_MOP_JMP_REL32] = 5, [WF_MOP_CALL_REL32] = 5, [WF_MOP_CALL_REG] = 3,
    [WF_MOP_MOVSXD_RR] = 3, [WF_MOP_LEA_SIB] = 5, [WF_MOP_ADD_MI8] = 8, [WF_MOP_MOVZX8_RR] = 4,
    [WF_MOP_MOVSX8_RR] = 4, [WF_MOP_MOVZX16_RR] = 4, [WF_MOP_MOVSX16_RR] = 4, [WF_MOP_IMUL_RI] = 7,
};

static bool mop_is_disp_mem(uint32_t op)
{
    return (op >= WF_MOP_LOAD_DISP && op <= WF_MOP_LEA_DISP) ||
           (op >= WF_MOP_ADD_MEM && op <= WF_MOP_CMP_MEM) ||
           op == WF_MOP_ADD_MI8;
}

static uint32_t mop_byte_len(uint64_t mop)
{
    const uint32_t lo = (uint32_t)mop;
    const uint32_t op = lo & 0x3fu;
    const uint32_t src = (lo >> 12) & 0xfu;
    const uint32_t aux = (lo >> 16) & 0xfu;
    const uint32_t fl = (lo >> 20) & 0xfu;
    if ((fl & BUSTER_WF_MOP_FLAG_RAW) != 0u)
    {
        return aux & 7u;
    }
    uint32_t len = wf_enc_len[op];
    if (mop_is_disp_mem(op) && (src & 7u) == 4u)
    {
        len += 1u;
    }
    return len;
}

static uint32_t mop_mem_width(uint32_t op, uint32_t sz)
{
    if (op == WF_MOP_LOAD_DISP8U || op == WF_MOP_LOAD_DISP8S || op == WF_MOP_STORE_DISP8)
    {
        return 1u;
    }
    if (op == WF_MOP_LOAD_DISP16U || op == WF_MOP_LOAD_DISP16S || op == WF_MOP_STORE_DISP16)
    {
        return 2u;
    }
    if (op == WF_MOP_LOAD_DISP32S)
    {
        return 4u;
    }
    return (sz == 3u) ? 8u : 4u;
}

static uint32_t mop_read_regs(uint64_t mop)
{
    const uint32_t lo = (uint32_t)mop;
    const uint32_t op = lo & 0x3fu;
    const uint32_t dst = (lo >> 8) & 0xfu;
    const uint32_t src = (lo >> 12) & 0xfu;
    const uint32_t aux = (lo >> 16) & 0xfu;
    const uint32_t fl = (lo >> 20) & 0xfu;
    if ((fl & BUSTER_WF_MOP_FLAG_RAW) != 0u)
    {
        return 0xffffu;
    }
    switch (op)
    {
        case WF_MOP_NOP:
        case WF_MOP_LABEL:
        case WF_MOP_MOV_RI32:
        case WF_MOP_LEA_RIP:
        case WF_MOP_LOAD_RIP:
        case WF_MOP_SETCC:
        case WF_MOP_JCC_REL32:
        case WF_MOP_JMP_REL32:
            return 0u;
        case WF_MOP_RET:
            return (1u << WF_REG_RAX) | (1u << WF_REG_RDX) | (1u << WF_REG_RSP);
        case WF_MOP_LEAVE_RET:
            return (1u << WF_REG_RAX) | (1u << WF_REG_RDX) | (1u << WF_REG_RBP) | (1u << WF_REG_RSP);
        case WF_MOP_PUSH_R:
            return (1u << dst) | (1u << WF_REG_RSP);
        case WF_MOP_POP_R:
            return (1u << WF_REG_RSP);
        case WF_MOP_MOV_RR:
        case WF_MOP_MOVSXD_RR:
        case WF_MOP_MOVZX8_RR:
        case WF_MOP_MOVSX8_RR:
        case WF_MOP_MOVZX16_RR:
        case WF_MOP_MOVSX16_RR:
            return (1u << src);
        case WF_MOP_XOR_RR:
            return (dst == src) ? 0u : ((1u << dst) | (1u << src));
        case WF_MOP_ADD_RR:
        case WF_MOP_SUB_RR:
        case WF_MOP_AND_RR:
        case WF_MOP_OR_RR:
        case WF_MOP_CMP_RR:
        case WF_MOP_TEST_RR:
        case WF_MOP_IMUL_RR:
        case WF_MOP_STORE_DISP:
        case WF_MOP_STORE_DISP8:
        case WF_MOP_STORE_DISP16:
        case WF_MOP_ADD_MEM:
        case WF_MOP_SUB_MEM:
        case WF_MOP_AND_MEM:
        case WF_MOP_OR_MEM:
        case WF_MOP_XOR_MEM:
        case WF_MOP_CMP_MEM:
            return (1u << dst) | (1u << src);
        case WF_MOP_NEG_R:
        case WF_MOP_NOT_R:
        case WF_MOP_SHL_RI:
        case WF_MOP_SHR_RI:
        case WF_MOP_SAR_RI:
        case WF_MOP_ADD_RI:
        case WF_MOP_SUB_RI:
        case WF_MOP_AND_RI:
        case WF_MOP_OR_RI:
        case WF_MOP_XOR_RI:
        case WF_MOP_CMP_RI:
        case WF_MOP_IMUL_RI:
        case WF_MOP_STORE_RIP:
            return (1u << dst);
        case WF_MOP_SHL_CL:
        case WF_MOP_SHR_CL:
        case WF_MOP_SAR_CL:
            return (1u << dst) | (1u << WF_REG_RCX);
        case WF_MOP_LOAD_DISP:
        case WF_MOP_LOAD_DISP8U:
        case WF_MOP_LOAD_DISP8S:
        case WF_MOP_LOAD_DISP16U:
        case WF_MOP_LOAD_DISP16S:
        case WF_MOP_LOAD_DISP32S:
        case WF_MOP_LEA_DISP:
        case WF_MOP_ADD_MI8:
            return (1u << src);
        case WF_MOP_LEA_SIB:
            return (1u << src) | (1u << aux);
        case WF_MOP_CDQ_IDIV:
        case WF_MOP_XOR_DIV:
            return (1u << WF_REG_RAX) | (1u << src);
        case WF_MOP_CALL_REL32:
            return (1u << WF_REG_RAX) | (1u << WF_REG_RDI) | (1u << WF_REG_RSI) |
                   (1u << WF_REG_RDX) | (1u << WF_REG_RCX) | (1u << WF_REG_R8) |
                   (1u << WF_REG_R9) | (1u << WF_REG_RSP);
        case WF_MOP_CALL_REG:
            return (1u << dst) | (1u << WF_REG_RAX) | (1u << WF_REG_RDI) | (1u << WF_REG_RSI) |
                   (1u << WF_REG_RDX) | (1u << WF_REG_RCX) | (1u << WF_REG_R8) |
                   (1u << WF_REG_R9) | (1u << WF_REG_RSP);
        default:
            return 0xffffu;
    }
}

static uint32_t mop_write_regs(uint64_t mop)
{
    const uint32_t lo = (uint32_t)mop;
    const uint32_t op = lo & 0x3fu;
    const uint32_t dst = (lo >> 8) & 0xfu;
    const uint32_t fl = (lo >> 20) & 0xfu;
    if ((fl & BUSTER_WF_MOP_FLAG_RAW) != 0u)
    {
        return 0xffffu;
    }
    switch (op)
    {
        case WF_MOP_NOP:
        case WF_MOP_LABEL:
        case WF_MOP_CMP_RR:
        case WF_MOP_TEST_RR:
        case WF_MOP_CMP_RI:
        case WF_MOP_STORE_DISP:
        case WF_MOP_STORE_DISP8:
        case WF_MOP_STORE_DISP16:
        case WF_MOP_STORE_RIP:
        case WF_MOP_CMP_MEM:
        case WF_MOP_ADD_MI8:
        case WF_MOP_JCC_REL32:
        case WF_MOP_JMP_REL32:
            return 0u;
        case WF_MOP_RET:
        case WF_MOP_PUSH_R:
            return (1u << WF_REG_RSP);
        case WF_MOP_LEAVE_RET:
            return (1u << WF_REG_RSP) | (1u << WF_REG_RBP);
        case WF_MOP_POP_R:
            return (1u << dst) | (1u << WF_REG_RSP);
        case WF_MOP_CDQ_IDIV:
        case WF_MOP_XOR_DIV:
            return (1u << WF_REG_RAX) | (1u << WF_REG_RDX);
        case WF_MOP_CALL_REL32:
        case WF_MOP_CALL_REG:
            return (1u << WF_REG_RAX) | (1u << WF_REG_RCX) | (1u << WF_REG_RDX) |
                   (1u << WF_REG_RSI) | (1u << WF_REG_RDI) | (1u << WF_REG_R8) |
                   (1u << WF_REG_R9) | (1u << WF_REG_R10) | (1u << WF_REG_R11);
        default:
            return (1u << dst);
    }
}

static bool mop_writes_32_zext(uint64_t mop, uint8_t* out_reg)
{
    const uint32_t lo = (uint32_t)mop;
    const uint32_t op = lo & 0x3fu;
    const uint32_t sz = (lo >> 6) & 3u;
    const uint32_t dst = (lo >> 8) & 0xfu;
    const uint32_t fl = (lo >> 20) & 0xfu;
    if ((fl & BUSTER_WF_MOP_FLAG_RAW) != 0u)
    {
        return false;
    }
    if (op == WF_MOP_SETCC || op == WF_MOP_LOAD_DISP8U || op == WF_MOP_LOAD_DISP16U ||
        op == WF_MOP_MOVZX8_RR || op == WF_MOP_MOVZX16_RR)
    {
        *out_reg = (uint8_t)dst;
        return true;
    }
    if (sz == 2u && (op == WF_MOP_MOV_RR || op == WF_MOP_ADD_RR || op == WF_MOP_SUB_RR ||
                     op == WF_MOP_AND_RR || op == WF_MOP_OR_RR || op == WF_MOP_XOR_RR ||
                     op == WF_MOP_IMUL_RR || op == WF_MOP_NEG_R || op == WF_MOP_NOT_R ||
                     op == WF_MOP_SHL_CL || op == WF_MOP_SHR_CL || op == WF_MOP_SAR_CL ||
                     op == WF_MOP_SHL_RI || op == WF_MOP_SHR_RI || op == WF_MOP_SAR_RI ||
                     op == WF_MOP_MOV_RI32 || op == WF_MOP_ADD_RI || op == WF_MOP_SUB_RI ||
                     op == WF_MOP_AND_RI || op == WF_MOP_OR_RI || op == WF_MOP_XOR_RI ||
                     op == WF_MOP_IMUL_RI || op == WF_MOP_LOAD_DISP || op == WF_MOP_LOAD_RIP ||
                     op == WF_MOP_ADD_MEM || op == WF_MOP_SUB_MEM || op == WF_MOP_AND_MEM ||
                     op == WF_MOP_OR_MEM || op == WF_MOP_XOR_MEM ||
                     op == WF_MOP_LOAD_DISP8S || op == WF_MOP_LOAD_DISP16S ||
                     op == WF_MOP_MOVSX8_RR || op == WF_MOP_MOVSX16_RR))
    {
        *out_reg = (uint8_t)dst;
        return true;
    }
    return false;
}

static bool mop_reads_flags(uint64_t mop)
{
    const uint32_t lo = (uint32_t)mop;
    const uint32_t op = lo & 0x3fu;
    const uint32_t fl = (lo >> 20) & 0xfu;
    if ((fl & BUSTER_WF_MOP_FLAG_RAW) != 0u)
    {
        return true;
    }
    return op == WF_MOP_JCC_REL32 || op == WF_MOP_SETCC;
}

static bool mop_writes_flags(uint64_t mop)
{
    const uint32_t lo = (uint32_t)mop;
    const uint32_t op = lo & 0x3fu;
    const uint32_t fl = (lo >> 20) & 0xfu;
    if ((fl & BUSTER_WF_MOP_FLAG_RAW) != 0u)
    {
        return true;
    }
    switch (op)
    {
        case WF_MOP_ADD_RR: case WF_MOP_SUB_RR: case WF_MOP_AND_RR: case WF_MOP_OR_RR:
        case WF_MOP_XOR_RR: case WF_MOP_CMP_RR: case WF_MOP_TEST_RR: case WF_MOP_IMUL_RR:
        case WF_MOP_NEG_R: case WF_MOP_SHL_CL: case WF_MOP_SHR_CL: case WF_MOP_SAR_CL:
        case WF_MOP_SHL_RI: case WF_MOP_SHR_RI: case WF_MOP_SAR_RI: case WF_MOP_ADD_RI:
        case WF_MOP_SUB_RI: case WF_MOP_AND_RI: case WF_MOP_OR_RI: case WF_MOP_XOR_RI:
        case WF_MOP_CMP_RI: case WF_MOP_IMUL_RI: case WF_MOP_ADD_MEM: case WF_MOP_SUB_MEM:
        case WF_MOP_AND_MEM: case WF_MOP_OR_MEM: case WF_MOP_XOR_MEM: case WF_MOP_CMP_MEM:
        case WF_MOP_CDQ_IDIV: case WF_MOP_XOR_DIV: case WF_MOP_ADD_MI8:
        case WF_MOP_CALL_REL32: case WF_MOP_CALL_REG:
            return true;
        default:
            return false;
    }
}

static bool mop_is_bb_end(uint64_t mop)
{
    const uint32_t lo = (uint32_t)mop;
    const uint32_t op = lo & 0x3fu;
    const uint32_t fl = (lo >> 20) & 0xfu;
    if ((fl & BUSTER_WF_MOP_FLAG_RAW) != 0u)
    {
        return false;
    }
    return op == WF_MOP_LABEL || op == WF_MOP_JMP_REL32 || op == WF_MOP_JCC_REL32 ||
           op == WF_MOP_RET || op == WF_MOP_LEAVE_RET;
}

static bool mop_is_pure_producer(uint32_t op)
{
    switch (op)
    {
        case WF_MOP_LOAD_DISP: case WF_MOP_LOAD_DISP8U: case WF_MOP_LOAD_DISP8S:
        case WF_MOP_LOAD_DISP16U: case WF_MOP_LOAD_DISP16S: case WF_MOP_LOAD_DISP32S:
        case WF_MOP_LOAD_RIP: case WF_MOP_LEA_DISP: case WF_MOP_LEA_RIP: case WF_MOP_LEA_SIB:
        case WF_MOP_MOV_RI32: case WF_MOP_SETCC: case WF_MOP_MOVZX8_RR: case WF_MOP_MOVSX8_RR:
        case WF_MOP_MOVZX16_RR: case WF_MOP_MOVSX16_RR: case WF_MOP_MOVSXD_RR: case WF_MOP_POP_R:
            return true;
        default:
            return false;
    }
}

// Compute post-#5239 narrowed byte length of a single mop (excluding rel8 branch relaxation, tracked separately).
static uint32_t mop_len_5239(uint64_t mop, uint64_t* c_mov_zero, uint64_t* c_mov_b8, uint64_t* c_cmp_zero,
                             uint64_t* c_disp0, uint64_t* c_disp8, uint64_t* c_imm8, uint64_t* c_bare_rex)
{
    const uint32_t lo = (uint32_t)mop;
    const int32_t imm = (int32_t)(mop >> 32);
    const uint32_t op = lo & 0x3fu;
    const uint32_t sz = (lo >> 6) & 3u;
    const uint32_t dst = (lo >> 8) & 0xfu;
    const uint32_t src = (lo >> 12) & 0xfu;
    const uint32_t fl = (lo >> 20) & 0xfu;
    uint32_t len = mop_byte_len(mop);
    if ((fl & BUSTER_WF_MOP_FLAG_RAW) != 0u || len == 0u)
    {
        return len;
    }
    if (op == WF_MOP_MOV_RI32)
    {
        if (imm == 0)
        {
            if (c_mov_zero) *c_mov_zero += 1u;
            // B8+r imm32 (5B for r0..7, 6B for r8..15) is always flag-safe; xor r32,r32 is 2B/3B if flags dead.
            // Use B8+r as conservative #5239 default (exact Claude #5239 rule), plus track mov_zero count separately.
            return (dst < 8u) ? 5u : 6u;
        }
        if (sz == 2u || imm >= 0)
        {
            if (c_mov_b8) *c_mov_b8 += 1u;
            return (dst < 8u) ? 5u : 6u;
        }
        return len;
    }
    if (op == WF_MOP_CMP_RI && imm == 0)
    {
        if (c_cmp_zero) *c_cmp_zero += 1u;
        return (sz == 2u && dst < 8u) ? 2u : 3u;
    }
    if (op == WF_MOP_ADD_RI || op == WF_MOP_SUB_RI || op == WF_MOP_AND_RI ||
        op == WF_MOP_OR_RI || op == WF_MOP_XOR_RI || op == WF_MOP_CMP_RI || op == WF_MOP_IMUL_RI)
    {
        if (imm >= -128 && imm <= 127)
        {
            if (c_imm8) *c_imm8 += 1u;
            len -= 3u;
        }
        if (sz == 2u && dst < 8u)
        {
            if (c_bare_rex) *c_bare_rex += 1u;
            len -= 1u;
        }
        return len;
    }
    if (mop_is_disp_mem(op))
    {
        if (imm == 0 && (src & 7u) != 5u)
        {
            if (c_disp0) *c_disp0 += 1u;
            len -= 4u;
        }
        else if (imm >= -128 && imm <= 127)
        {
            if (c_disp8) *c_disp8 += 1u;
            len -= 3u;
        }
        if (sz == 2u && dst < 8u && src < 8u && op != WF_MOP_LOAD_DISP32S && op != WF_MOP_LEA_DISP &&
            !(op == WF_MOP_STORE_DISP8 && dst >= 4u))
        {
            if (c_bare_rex) *c_bare_rex += 1u;
            len -= 1u;
        }
        return len;
    }
    if (sz == 2u && dst < 8u && src < 8u &&
        (op == WF_MOP_MOV_RR || op == WF_MOP_ADD_RR || op == WF_MOP_SUB_RR || op == WF_MOP_AND_RR ||
         op == WF_MOP_OR_RR || op == WF_MOP_XOR_RR || op == WF_MOP_CMP_RR || op == WF_MOP_TEST_RR ||
         op == WF_MOP_IMUL_RR || op == WF_MOP_NEG_R || op == WF_MOP_NOT_R ||
         op == WF_MOP_SHL_CL || op == WF_MOP_SHR_CL || op == WF_MOP_SAR_CL ||
         op == WF_MOP_SHL_RI || op == WF_MOP_SHR_RI || op == WF_MOP_SAR_RI ||
         op == WF_MOP_MOVZX8_RR || op == WF_MOP_MOVSX8_RR || op == WF_MOP_MOVZX16_RR || op == WF_MOP_MOVSX16_RR))
    {
        if (!((op == WF_MOP_MOVZX8_RR || op == WF_MOP_MOVSX8_RR) && src >= 4u))
        {
            if (c_bare_rex) *c_bare_rex += 1u;
            len -= 1u;
        }
    }
    if ((op == WF_MOP_PUSH_R || op == WF_MOP_POP_R) && dst < 8u)
    {
        if (c_bare_rex) *c_bare_rex += 1u;
        len -= 1u;
    }
    return len;
}

// Dynamic arrays for per-unit loading
typedef struct FuncInfo
{
    uint32_t fn_uid;
    uint32_t fn_start_lbl;
    uint32_t epilogue_label;
    uint32_t fn_end_lbl;
    uint32_t used_callee;
    uint32_t param_next_callee;
    uint32_t ep_used_callee;
    uint32_t fn_next_callee;
    uint32_t prolog_buffered;
    uint32_t total_below_rbp;
    uint64_t mop_start;
    uint64_t epilog_mop;
    uint64_t mop_end;
    uint32_t text_start;
    uint32_t text_end;
    char* name;
    WfcLocalSlot* locs;
    uint32_t loc_cnt;
    uint32_t loc_cap;
    // Computed #5300 / #5302 properties
    uint32_t sim_5300_cap_nc;
    int32_t* cap5300_slots;
    uint32_t cap5300_cnt;
    int32_t* all5300_slots;
    uint32_t all5300_cnt;
    int32_t* at_slots;
    uint32_t at_cnt;
    // Per-function census tallies (for hot-function / hot-loop analysis!)
    uint64_t f_mops_total;
    uint64_t f_mops_emitted;
    uint64_t f_text_bytes;
    uint64_t f_loop_mops;
    uint64_t f_loop_bytes;
    uint64_t f_elim_win4_gross;
    uint64_t f_elim_win4_resid_cap;
    uint64_t f_elim_bb16_gross;
    uint64_t f_elim_bb16_resid_cap;
    uint64_t f_elim_bb16_chained_resid_cap;
    uint64_t f_loop_elim_win4_resid_cap;
    uint64_t f_loop_elim_bb16_resid_cap;
    uint64_t f_loop_elim_bb16_chained_resid_cap;
    uint64_t f_reload_hits_bb16;
    uint64_t f_loop_reload_hits_bb16;
    uint64_t f_5302_dead_mops;
    uint64_t f_copy_zero_mops_16_511;
    uint64_t f_copy_zero_bytes_16_511;
} FuncInfo;

typedef struct FlushInfo
{
    uint32_t flush_id;
    uint32_t mop_count;
    uint32_t text_start;
    uint32_t tile_epoch;
    uint64_t global_mop_base;
    uint64_t* mops;
} FlushInfo;

typedef struct UnitData
{
    uint32_t unit_id;
    char* path;
    uint32_t failed;
    uint32_t text_used;
    uint64_t total_mops;
    FuncInfo* funcs;
    uint32_t func_cnt;
    uint32_t func_cap;
    FlushInfo* flushes;
    uint32_t flush_cnt;
    uint32_t flush_cap;
    WfcCopyZero* czs;
    uint32_t cz_cnt;
    uint32_t cz_cap;
    WfcInitMemSpan* ims;
    uint32_t im_cnt;
    uint32_t im_cap;
    WfcRawReloc* rrs;
    uint32_t rr_cnt;
    uint32_t rr_cap;
    uint32_t tile_epoch_cnt;
} UnitData;

// Perf IP sample map for hot-loop attribution (optional --perf-ips)
typedef struct PerfIpSample
{
    char func_name[128];
    uint32_t func_off;
    uint64_t samples;
} PerfIpSample;

static PerfIpSample* g_perf_ips = NULL;
static uint32_t g_perf_ip_cnt = 0u;
static uint32_t g_perf_ip_cap = 0u;

static void load_perf_ips(const char* path)
{
    FILE* fp = fopen(path, "r");
    if (!fp)
    {
        fprintf(stderr, "error: cannot open perf ips file: %s\n", path);
        exit(1);
    }
    char line[512];
    while (fgets(line, sizeof(line), fp))
    {
        if (line[0] == '#' || line[0] == '\n')
        {
            continue;
        }
        char fn[128];
        uint32_t off = 0u;
        uint64_t cnt = 0u;
        if (sscanf(line, "%127s %x %" SCNu64, fn, &off, &cnt) == 3)
        {
            if (g_perf_ip_cnt == g_perf_ip_cap)
            {
                g_perf_ip_cap = g_perf_ip_cap ? g_perf_ip_cap * 2u : 4096u;
                g_perf_ips = realloc(g_perf_ips, g_perf_ip_cap * sizeof(*g_perf_ips));
            }
            PerfIpSample* s = &g_perf_ips[g_perf_ip_cnt++];
            snprintf(s->func_name, sizeof(s->func_name), "%s", fn);
            s->func_off = off;
            s->samples = cnt;
        }
    }
    fclose(fp);
}

static bool slot_in_list(const int32_t* list, uint32_t n, int32_t slot)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (list[i] == slot)
        {
            return true;
        }
    }
    return false;
}

static void func_finalize_slots(FuncInfo* fn)
{
    uint32_t sim_nc = fn->fn_next_callee;
    uint32_t cap_n = 0u, all_n = 0u, at_n = 0u;
    for (uint32_t i = 0u; i < fn->loc_cnt; i += 1u)
    {
        const WfcLocalSlot ls = fn->locs[i];
        if ((ls.flags & WFC_LOC_ADDR_TAKEN) != 0u && ls.slot_off < 0)
        {
            at_n += 1u;
        }
        if ((ls.flags & WFC_LOC_SCALAR) != 0u && (ls.flags & WFC_LOC_NESTED_OR_PAREN) != 0u &&
            (ls.flags & WFC_LOC_ADDR_TAKEN) == 0u && (ls.flags & WFC_LOC_PROMOTED_STOCK) == 0u && ls.slot_off < 0)
        {
            all_n += 1u;
            const bool is_ptr = (ls.flags & WFC_LOC_IS_PTR) != 0u;
            if (sim_nc < fn->ep_used_callee && (sim_nc < 4u || !is_ptr))
            {
                cap_n += 1u;
                sim_nc += 1u;
            }
        }
    }
    fn->sim_5300_cap_nc = sim_nc;
    fn->cap5300_slots = cap_n ? malloc(cap_n * sizeof(int32_t)) : NULL;
    fn->all5300_slots = all_n ? malloc(all_n * sizeof(int32_t)) : NULL;
    fn->at_slots = at_n ? malloc(at_n * sizeof(int32_t)) : NULL;
    sim_nc = fn->fn_next_callee;
    for (uint32_t i = 0u; i < fn->loc_cnt; i += 1u)
    {
        const WfcLocalSlot ls = fn->locs[i];
        if ((ls.flags & WFC_LOC_ADDR_TAKEN) != 0u && ls.slot_off < 0)
        {
            fn->at_slots[fn->at_cnt++] = ls.slot_off;
        }
        if ((ls.flags & WFC_LOC_SCALAR) != 0u && (ls.flags & WFC_LOC_NESTED_OR_PAREN) != 0u &&
            (ls.flags & WFC_LOC_ADDR_TAKEN) == 0u && (ls.flags & WFC_LOC_PROMOTED_STOCK) == 0u && ls.slot_off < 0)
        {
            fn->all5300_slots[fn->all5300_cnt++] = ls.slot_off;
            const bool is_ptr = (ls.flags & WFC_LOC_IS_PTR) != 0u;
            if (sim_nc < fn->ep_used_callee && (sim_nc < 4u || !is_ptr))
            {
                fn->cap5300_slots[fn->cap5300_cnt++] = ls.slot_off;
                sim_nc += 1u;
            }
        }
    }
}

// Per-mop classification flags for disjoint union (zero double counting)
enum ElimBits
{
    EB_RELOAD_SAME_WIN4 = 1u << 0,
    EB_RELOAD_SAME_BB16D = 1u << 1,
    EB_RELOAD_SAME_BB16L = 1u << 2,
    EB_RELOAD_SAME_BBUNL = 1u << 3,
    EB_RELOAD_CHAIN_WIN4 = 1u << 4,
    EB_RELOAD_CHAIN_BB16L = 1u << 5,
    EB_RELOAD_DIFF_WIN4 = 1u << 6,
    EB_RELOAD_DIFF_BB16L = 1u << 7,
    EB_SELFMOV64 = 1u << 8,
    EB_SELFMOV32_RED = 1u << 9,
    EB_COPY_FWD_WIN4 = 1u << 10,
    EB_COPY_FWD_BB = 1u << 11,
    EB_COPY_BWD_WIN4 = 1u << 12,
    EB_COPY_BWD_BB = 1u << 13,
    EB_LEA_FUSE = 1u << 14,
    EB_DEADSTORE_WIN4 = 1u << 15,
    EB_DEADSTORE_BB = 1u << 16,
    EB_OV_5300_CAP = 1u << 17,
    EB_OV_5300_ALL = 1u << 18,
    EB_OV_5302 = 1u << 19,
    EB_OV_5287_ZERO = 1u << 20,
    EB_OV_5287_COPY = 1u << 21,
    EB_IN_LOOP = 1u << 22,
};

// Frame-slot cache entry
typedef struct SlotEntry
{
    bool valid;
    int32_t disp;
    uint8_t width; // 4 or 8
    uint8_t reg;
    uint32_t store_lpos;
    uint32_t store_idx;
    uint32_t lru_tick;
    bool is_5300_cap;
    bool is_5300_all;
} SlotEntry;

typedef struct PendingStore
{
    bool valid;
    int32_t disp;
    uint8_t width;
    uint32_t lpos;
    uint32_t mop_idx;
    bool from_zero_init;
    bool is_5300_cap;
    bool is_5300_all;
} PendingStore;

static bool ranges_overlap(int32_t a, uint32_t wa, int32_t b, uint32_t wb)
{
    const int64_t a0 = a, a1 = (int64_t)a + (int64_t)wa;
    const int64_t b0 = b, b1 = (int64_t)b + (int64_t)wb;
    return a0 < b1 && b0 < a1;
}

static void cache_clear(SlotEntry* c, uint32_t n)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        c[i].valid = false;
    }
}

static void cache_inval_reg(SlotEntry* c, uint32_t n, uint32_t reg_mask)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (c[i].valid && ((reg_mask >> c[i].reg) & 1u) != 0u)
        {
            c[i].valid = false;
        }
    }
}

static void cache_inval_overlap(SlotEntry* c, uint32_t n, int32_t disp, uint32_t width)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (c[i].valid && ranges_overlap(c[i].disp, c[i].width, disp, width))
        {
            c[i].valid = false;
        }
    }
}

static SlotEntry* cache_find(SlotEntry* c, uint32_t n, int32_t disp)
{
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (c[i].valid && c[i].disp == disp)
        {
            return &c[i];
        }
    }
    return NULL;
}

static void cache_insert_dm16(SlotEntry* c, int32_t disp, uint8_t width, uint8_t reg,
                              uint32_t lpos, uint32_t idx, uint32_t tick, bool c5300_cap, bool c5300_all)
{
    const uint32_t slot = ((uint32_t)(-disp) >> 3) & 15u;
    c[slot] = (SlotEntry){
        .valid = true, .disp = disp, .width = width, .reg = reg,
        .store_lpos = lpos, .store_idx = idx, .lru_tick = tick,
        .is_5300_cap = c5300_cap, .is_5300_all = c5300_all,
    };
}

static void cache_insert_lru(SlotEntry* c, uint32_t n, int32_t disp, uint8_t width, uint8_t reg,
                             uint32_t lpos, uint32_t idx, uint32_t tick, bool c5300_cap, bool c5300_all)
{
    uint32_t victim = 0u;
    uint32_t oldest = UINT32_MAX;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (!c[i].valid)
        {
            victim = i;
            break;
        }
        if (c[i].lru_tick < oldest)
        {
            oldest = c[i].lru_tick;
            victim = i;
        }
    }
    c[victim] = (SlotEntry){
        .valid = true, .disp = disp, .width = width, .reg = reg,
        .store_lpos = lpos, .store_idx = idx, .lru_tick = tick,
        .is_5300_cap = c5300_cap, .is_5300_all = c5300_all,
    };
}

// Check if mop[j] can consume `src` in place of `tmp` cleanly (forward copy propagation).
static bool can_fwd_subst(uint64_t mop, uint8_t mov_sz, uint8_t tmp, uint8_t src, bool src_zext32)
{
    const uint32_t lo = (uint32_t)mop;
    const uint32_t op = lo & 0x3fu;
    const uint32_t sz = (lo >> 6) & 3u;
    const uint32_t dst = (lo >> 8) & 0xfu;
    const uint32_t msrc = (lo >> 12) & 0xfu;
    const uint32_t fl = (lo >> 20) & 0xfu;
    if ((fl & BUSTER_WF_MOP_FLAG_RAW) != 0u)
    {
        return false;
    }
    const bool width_ok_64 = (mov_sz == 3u) || src_zext32;
    switch (op)
    {
        case WF_MOP_STORE_DISP:
        case WF_MOP_STORE_DISP8:
        case WF_MOP_STORE_DISP16:
        {
            // dst is value reg, msrc is base reg
            const bool val_match = (dst == tmp);
            const bool base_match = (msrc == tmp);
            if (!val_match && !base_match) return false;
            if (base_match && (!width_ok_64 || (src & 7u) == 4u)) return false;
            if (val_match && op == WF_MOP_STORE_DISP && sz == 3u && !width_ok_64) return false;
            return true;
        }
        case WF_MOP_STORE_RIP:
            return (dst == tmp) && (sz != 3u || width_ok_64);
        case WF_MOP_ADD_RR: case WF_MOP_SUB_RR: case WF_MOP_AND_RR:
        case WF_MOP_OR_RR: case WF_MOP_XOR_RR: case WF_MOP_IMUL_RR:
            if (dst == tmp) return false; // in-place modified dst cannot be substituted
            return (msrc == tmp) && (sz != 3u || width_ok_64);
        case WF_MOP_CMP_RR: case WF_MOP_TEST_RR:
            return (dst == tmp || msrc == tmp) && (sz != 3u || width_ok_64);
        case WF_MOP_MOV_RR:
            return (msrc == tmp) && (sz != 3u || width_ok_64);
        case WF_MOP_MOVZX8_RR: case WF_MOP_MOVSX8_RR:
        case WF_MOP_MOVZX16_RR: case WF_MOP_MOVSX16_RR:
        case WF_MOP_MOVSXD_RR:
            return (msrc == tmp);
        case WF_MOP_LOAD_DISP: case WF_MOP_LOAD_DISP8U: case WF_MOP_LOAD_DISP8S:
        case WF_MOP_LOAD_DISP16U: case WF_MOP_LOAD_DISP16S: case WF_MOP_LOAD_DISP32S:
        case WF_MOP_LEA_DISP:
            return (msrc == tmp) && width_ok_64 && ((src & 7u) != 4u);
        case WF_MOP_ADD_MEM: case WF_MOP_SUB_MEM: case WF_MOP_AND_MEM:
        case WF_MOP_OR_MEM: case WF_MOP_XOR_MEM: case WF_MOP_CMP_MEM:
            if (dst == tmp && op != WF_MOP_CMP_MEM) return false;
            if (msrc == tmp && (!width_ok_64 || (src & 7u) == 4u)) return false;
            return (msrc == tmp) || (op == WF_MOP_CMP_MEM && dst == tmp && (sz != 3u || width_ok_64));
        case WF_MOP_PUSH_R:
            return (dst == tmp) && width_ok_64;
        default:
            return false;
    }
}

// Part B (#5287) histogram buckets:
// 0: 1..15, 1: 16, 2: 17..23, 3: 24, 4: 25..31, 5: 32, 6: 33..47, 7: 48,
// 8: 49..63, 9: 64, 10: 65..128, 11: 129..256, 12: 257..511, 13: >=512
#define CZ_BUCKETS 14u
static const char* const cz_bucket_names[CZ_BUCKETS] = {
    "1..15", "16", "17..23", "24", "25..31", "32", "33..47", "48",
    "49..63", "64", "65..128", "129..256", "257..511", ">=512",
};

static uint32_t cz_bucket_of(uint32_t sz)
{
    if (sz < 16u) return 0u;
    if (sz == 16u) return 1u;
    if (sz < 24u) return 2u;
    if (sz == 24u) return 3u;
    if (sz < 32u) return 4u;
    if (sz == 32u) return 5u;
    if (sz < 48u) return 6u;
    if (sz == 48u) return 7u;
    if (sz < 64u) return 8u;
    if (sz == 64u) return 9u;
    if (sz <= 128u) return 10u;
    if (sz <= 256u) return 11u;
    if (sz <= 511u) return 12u;
    return 13u;
}

typedef struct CzCost
{
    uint32_t avx_insns;
    uint32_t avx_mops_8blane; // accounting for 10B EVEX disp32 -> 3 RAW mops vs <=8B -> 1 native mop
    uint32_t avx_bytes;
    uint32_t avx_disp32_ops;  // how many EVEX mem ops overflow 8B lane (need disp32)
    uint32_t sse_mops;
    uint32_t sse_bytes_stock;
    uint32_t sse_bytes_5239;
} CzCost;

static uint32_t evex_mem_len(uint8_t base, int32_t disp, uint32_t vl, bool* out_disp32)
{
    const uint32_t sib = ((base & 7u) == 4u) ? 1u : 0u;
    if (disp == 0 && (base & 7u) != 5u)
    {
        *out_disp32 = false;
        return 6u + sib; // EVEX(4) + op(1) + ModRM(1) [+ SIB]
    }
    if ((disp % (int32_t)vl) == 0)
    {
        const int32_t q = disp / (int32_t)vl;
        if (q >= -128 && q <= 127)
        {
            *out_disp32 = false;
            return 7u + sib; // EVEX(4) + op(1) + ModRM(1) [+ SIB] + disp8(1)
        }
    }
    *out_disp32 = true;
    return 10u + sib; // EVEX(4) + op(1) + ModRM(1) [+ SIB] + disp32(4)
}

static uint32_t sse_movups_len(uint8_t base, int32_t disp, bool post_5239)
{
    const uint32_t sib = ((base & 7u) == 4u) ? 1u : 0u;
    // REX(1, xmm15 requires REX.R=1 -> 0x44/0x45) + 0F(1) + 10/11(1) + ModRM(1) [+ SIB] + disp
    if (!post_5239)
    {
        return 8u + sib;
    }
    if (disp == 0 && (base & 7u) != 5u)
    {
        return 4u + sib;
    }
    if (disp >= -128 && disp <= 127)
    {
        return 5u + sib;
    }
    return 8u + sib;
}

static CzCost model_zero_cost(uint32_t nbytes, int32_t slot_off, uint32_t today_mops, uint32_t today_bytes)
{
    CzCost r = { 0 };
    if (nbytes < 16u || nbytes >= 512u)
    {
        // Outside 16..511B target (sub-16B or already rep stosq >=512B): unchanged
        r.avx_insns = today_mops;
        r.avx_mops_8blane = today_mops;
        r.avx_bytes = today_bytes;
        r.sse_mops = today_mops;
        r.sse_bytes_stock = today_bytes;
        r.sse_bytes_5239 = today_bytes;
        return r;
    }
    // AVX-512: vpxorq xmm16, xmm16, xmm16 (6B, 1 insn; 1 native or 2 raw -> count 1 native since <=8B!)
    r.avx_insns = 1u;
    r.avx_mops_8blane = 1u;
    r.avx_bytes = 6u;
    uint32_t off = 0u;
    while (off < nbytes)
    {
        const uint32_t rem = nbytes - off;
        uint32_t vl = 16u;
        int32_t d = slot_off + (int32_t)off;
        if (rem >= 64u)
        {
            vl = 64u;
            off += 64u;
        }
        else if (rem >= 32u)
        {
            vl = 32u;
            off += 32u;
        }
        else if (rem >= 16u)
        {
            vl = 16u;
            off += 16u;
        }
        else
        {
            // Overlapping 16B tail store at nbytes - 16
            vl = 16u;
            d = slot_off + (int32_t)(nbytes - 16u);
            off = nbytes;
        }
        bool d32 = false;
        const uint32_t blen = evex_mem_len(WF_REG_RBP, d, vl, &d32);
        r.avx_insns += 1u;
        r.avx_mops_8blane += (blen <= 8u) ? 1u : 3u;
        r.avx_bytes += blen;
        if (d32) r.avx_disp32_ops += 1u;
    }
    // Baseline SSE2: xorps xmm15, xmm15 (4B, 1 mop) + overlapping 16B movups stores (WF_FMT_0F_DS, 8B, 1 mop each)
    r.sse_mops = 1u;
    r.sse_bytes_stock = 4u;
    r.sse_bytes_5239 = 4u;
    off = 0u;
    while (off < nbytes)
    {
        int32_t d = slot_off + (int32_t)off;
        if (nbytes - off >= 16u)
        {
            off += 16u;
        }
        else
        {
            d = slot_off + (int32_t)(nbytes - 16u);
            off = nbytes;
        }
        r.sse_mops += 1u;
        r.sse_bytes_stock += sse_movups_len(WF_REG_RBP, d, false);
        r.sse_bytes_5239 += sse_movups_len(WF_REG_RBP, d, true);
    }
    return r;
}

static CzCost model_copy_cost(uint32_t nbytes, uint8_t dbase, int32_t ddisp, uint8_t sbase, int32_t sdisp,
                              uint32_t today_mops, uint32_t today_bytes)
{
    CzCost r = { 0 };
    const bool partial_fwd_overlap = (dbase == sbase && ddisp > sdisp && ddisp < sdisp + (int32_t)nbytes);
    if (nbytes < 16u || nbytes >= 512u || partial_fwd_overlap)
    {
        r.avx_insns = today_mops;
        r.avx_mops_8blane = today_mops;
        r.avx_bytes = today_bytes;
        r.sse_mops = today_mops;
        r.sse_bytes_stock = today_bytes;
        r.sse_bytes_5239 = today_bytes;
        return r;
    }
    // AVX-512 vmovdqu64 load+store pairs (zmm16/ymm16/xmm16) with overlapping 16B tail
    uint32_t off = 0u;
    while (off < nbytes)
    {
        const uint32_t rem = nbytes - off;
        uint32_t vl = 16u;
        int32_t dd = ddisp + (int32_t)off;
        int32_t sd = sdisp + (int32_t)off;
        if (rem >= 64u)
        {
            vl = 64u;
            off += 64u;
        }
        else if (rem >= 32u)
        {
            vl = 32u;
            off += 32u;
        }
        else if (rem >= 16u)
        {
            vl = 16u;
            off += 16u;
        }
        else
        {
            vl = 16u;
            dd = ddisp + (int32_t)(nbytes - 16u);
            sd = sdisp + (int32_t)(nbytes - 16u);
            off = nbytes;
        }
        bool d32s = false, d32d = false;
        const uint32_t ls = evex_mem_len(sbase, sd, vl, &d32s);
        const uint32_t ld = evex_mem_len(dbase, dd, vl, &d32d);
        r.avx_insns += 2u;
        r.avx_mops_8blane += ((ls <= 8u) ? 1u : 3u) + ((ld <= 8u) ? 1u : 3u);
        r.avx_bytes += ls + ld;
        if (d32s) r.avx_disp32_ops += 1u;
        if (d32d) r.avx_disp32_ops += 1u;
    }
    // Baseline SSE2 movups xmm15 pairs (for <= 256B; for 257..511B keep rep movsb or show unrolled movups)
    // Note: show unrolled movups across all 16..511B if <=128B and rep movsb above, OR direct movups for all 16..511B;
    // Let's model movups for all 16..128B (<= 16 mops) and keep rep movsb above 128B if fewer bytes, wait:
    // Actually model movups directly for 16..511B so per-bucket table shows exact SSE2 vs AVX-512 vs today!
    off = 0u;
    while (off < nbytes)
    {
        int32_t dd = ddisp + (int32_t)off;
        int32_t sd = sdisp + (int32_t)off;
        if (nbytes - off >= 16u)
        {
            off += 16u;
        }
        else
        {
            dd = ddisp + (int32_t)(nbytes - 16u);
            sd = sdisp + (int32_t)(nbytes - 16u);
            off = nbytes;
        }
        r.sse_mops += 2u;
        r.sse_bytes_stock += sse_movups_len(sbase, sd, false) + sse_movups_len(dbase, dd, false);
        r.sse_bytes_5239 += sse_movups_len(sbase, sd, true) + sse_movups_len(dbase, dd, true);
    }
    return r;
}

typedef struct CzBucketStats
{
    uint64_t count;
    uint64_t mops_today;
    uint64_t bytes_today;
    uint64_t bytes_today_5239;
    uint64_t avx_insns;
    uint64_t avx_mops_8b;
    uint64_t avx_bytes;
    uint64_t avx_disp32_ops;
    uint64_t sse_mops;
    uint64_t sse_bytes_stock;
    uint64_t sse_bytes_5239;
} CzBucketStats;

typedef struct CorpusStats
{
    uint64_t units;
    uint64_t funcs;
    uint64_t flushes;
    uint64_t total_mops;
    uint64_t emitted_mops; // len > 0
    uint64_t label_mops;
    uint64_t nop_mops;
    uint64_t raw_mops;
    uint64_t raw_reloc_bytes;
    uint64_t text_bytes;
    uint64_t text_bytes_5239; // post-#5239 fixed-length narrowings
    uint64_t loop_mops;
    uint64_t loop_bytes;

    // Rule 1: STORE_DISP [rbp-k] -> LOAD_DISP [rbp-k]
    // Dist buckets: 0=d1, 1=d2, 2=d3, 3=d>3 (BB16 LRU), 4=d>3 (BB16 DM), 5=d>3 (BB unlim)
    uint64_t r1_same_dist[6];     // full elision (1 mop -> 0)
    uint64_t r1_diff_dist[6];     // downgrade to MOV_RR/MOVSXD (0 mops directly, 4B/1B saved)
    uint64_t r1_chain_dist[6];    // diff-reg immediately copy-propagated away (1 mop -> 0)
    uint64_t r1_same_resid_cap[6];
    uint64_t r1_same_resid_all[6];
    uint64_t r1_diff_resid_cap[6];
    uint64_t r1_chain_resid_cap[6];
    uint64_t r1_bytes_same_stock[6];
    uint64_t r1_bytes_same_5239[6];
    uint64_t r1_bytes_diff_stock[6]; // saved bytes (len - 3)
    uint64_t r1_bytes_diff_5239[6];
    uint64_t r1_alias_oracle_extra;  // extra hits if non-rbp store only invalidated addr_taken slots
    uint64_t r1_load_to_load_bb16;   // bonus: LOAD -> LOAD same [rbp-k] hits (same reg / diff reg)
    uint64_t r1_load_to_load_same_bb16;

    // Rule 2: Self-moves
    uint64_t r2_selfmov64;
    uint64_t r2_selfmov32_total;
    uint64_t r2_selfmov32_redundant;

    // Rule 3: Short-chain copy propagation
    uint64_t r3_fwd_win4;
    uint64_t r3_fwd_bb;
    uint64_t r3_fwd_unproven;
    uint64_t r3_bwd_win4;
    uint64_t r3_bwd_bb;
    uint64_t r3_bwd_unproven;
    uint64_t r3_lea_fuse;

    // Rule 4: Dead back-to-back STORE_DISP [rbp-k]
    uint64_t r4_dist1;
    uint64_t r4_dist23;
    uint64_t r4_bb_gt3;
    uint64_t r4_from_zero_init; // overlap with #5275/#5287!
    uint64_t r4_resid_cap_win4;
    uint64_t r4_resid_cap_bb;
    uint64_t r4_resid_all_bb;

    // Rule 5: Overlap targets (#5239, #5300, #5302)
    uint64_t ov5239_mov_zero;
    uint64_t ov5239_mov_b8;
    uint64_t ov5239_cmp_zero;
    uint64_t ov5239_disp0;
    uint64_t ov5239_disp8;
    uint64_t ov5239_imm8;
    uint64_t ov5239_bare_rex;
    uint64_t ov5239_rel8_jcc;
    uint64_t ov5239_rel8_jmp;
    uint64_t ov5300_scalar_locals;
    uint64_t ov5300_promoted_stock;
    uint64_t ov5300_nested_cand;
    uint64_t ov5300_for_paren;
    uint64_t ov5300_free_at_decl;
    uint64_t ov5300_end_cap;
    uint64_t ov5300_cap_slot_mops; // total LOAD/STORE mops touching #5300-cap slots
    uint64_t ov5300_all_slot_mops; // total LOAD/STORE mops touching #5300-all slots
    uint64_t ov5302_unused_slots_all;
    uint64_t ov5302_unused_slots_buf;
    uint64_t ov5302_dead_mops_buf;       // 2 * unused_buf
    uint64_t ov5302_dead_bytes_stock;    // 9 * unused_buf
    uint64_t ov5302_dead_bytes_5239;     // 6 * unused_buf
    uint64_t ov5302_post5300_dead_mops;  // 2 * remaining after #5300 end-cap

    // Disjoint union totals (each mop counted AT MOST ONCE!)
    // Direct eliminations (1 mop -> 0 mops):
    uint64_t u_win4_gross_mops;
    uint64_t u_win4_gross_bytes_stock;
    uint64_t u_win4_gross_bytes_5239;
    uint64_t u_win4_resid_cap_mops;
    uint64_t u_win4_resid_cap_bytes_stock;
    uint64_t u_win4_resid_cap_bytes_5239;
    uint64_t u_win4_resid_all_mops;

    uint64_t u_bb16_gross_mops;
    uint64_t u_bb16_gross_bytes_stock;
    uint64_t u_bb16_gross_bytes_5239;
    uint64_t u_bb16_resid_cap_mops;
    uint64_t u_bb16_resid_cap_bytes_stock;
    uint64_t u_bb16_resid_cap_bytes_5239;
    uint64_t u_bb16_resid_all_mops;

    // With chained diff-reg reload + copy-prop:
    uint64_t u_win4_chain_resid_cap_mops;
    uint64_t u_bb16_chain_gross_mops;
    uint64_t u_bb16_chain_resid_cap_mops;
    uint64_t u_bb16_chain_resid_cap_bytes_stock;
    uint64_t u_bb16_chain_resid_cap_bytes_5239;
    uint64_t u_bb16_chain_resid_all_mops;

    // Optimistic ceiling: counting ALL diff-reg reloads (even unchained) as if 1 mop eliminated:
    uint64_t u_bb16_opt_resid_cap_mops;

    // Loop-body totals (static backward-branch loops)
    uint64_t loop_win4_resid_cap_mops;
    uint64_t loop_bb16_resid_cap_mops;
    uint64_t loop_bb16_chain_resid_cap_mops;
    uint64_t loop_bb16_opt_resid_cap_mops;

    // Dynamic perf-weighted totals (if --perf-ips provided)
    uint64_t perf_matched_samples;
    uint64_t perf_win4_resid_cap_samples;
    uint64_t perf_bb16_resid_cap_samples;
    uint64_t perf_bb16_chain_resid_cap_samples;
    uint64_t perf_bb16_diff_reload_samples;
    uint64_t perf_5302_samples;

    // Part B (#5287) histograms:
    CzBucketStats copy_hist[CZ_BUCKETS]; // pure struct copies (REP_MOVSB + inline 8/16B)
    CzBucketStats zero_hist[CZ_BUCKETS]; // local zero-inits (DECL + CLIT)
    CzBucketStats ld128_hist;            // ldouble + i128 16B copies (tracked separately)
    uint64_t copy_by_subsite[12];
    uint64_t copy_by_path[4];
    uint64_t zero_decl_cnt;
    uint64_t zero_clit_cnt;
    uint64_t copy_exact_sz[513]; // exact byte-size counts for 0..512 (512 holds >=512)
    uint64_t zero_exact_sz[513];
} CorpusStats;

static CorpusStats g_st;

// Global top-functions table across all units (for per-function TSV)
typedef struct FuncSummaryRow
{
    char unit[64];
    char name[128];
    uint32_t text_bytes;
    uint64_t mops_total;
    uint64_t loop_mops;
    uint64_t elim_win4_resid_cap;
    uint64_t elim_bb16_resid_cap;
    uint64_t elim_bb16_chain_resid_cap;
    uint64_t loop_elim_bb16_resid_cap;
    uint64_t loop_elim_bb16_chain_resid_cap;
    uint64_t reload_hits_bb16;
    uint64_t cz_mops_16_511;
    uint64_t cz_bytes_16_511;
} FuncSummaryRow;

static FuncSummaryRow* g_fn_rows = NULL;
static uint32_t g_fn_row_cnt = 0u;
static uint32_t g_fn_row_cap = 0u;

static void add_fn_row(const char* unit_path, const FuncInfo* fn)
{
    if (g_fn_row_cnt == g_fn_row_cap)
    {
        g_fn_row_cap = g_fn_row_cap ? g_fn_row_cap * 2u : 1024u;
        g_fn_rows = realloc(g_fn_rows, g_fn_row_cap * sizeof(*g_fn_rows));
    }
    FuncSummaryRow* r = &g_fn_rows[g_fn_row_cnt++];
    const char* base = strrchr(unit_path, '/');
    base = base ? base + 1 : unit_path;
    snprintf(r->unit, sizeof(r->unit), "%s", base);
    snprintf(r->name, sizeof(r->name), "%s", fn->name ? fn->name : "?");
    r->text_bytes = fn->text_end > fn->text_start ? (fn->text_end - fn->text_start) : 0u;
    r->mops_total = fn->f_mops_total;
    r->loop_mops = fn->f_loop_mops;
    r->elim_win4_resid_cap = fn->f_elim_win4_resid_cap;
    r->elim_bb16_resid_cap = fn->f_elim_bb16_resid_cap;
    r->elim_bb16_chain_resid_cap = fn->f_elim_bb16_chained_resid_cap;
    r->loop_elim_bb16_resid_cap = fn->f_loop_elim_bb16_resid_cap;
    r->loop_elim_bb16_chain_resid_cap = fn->f_loop_elim_bb16_chained_resid_cap;
    r->reload_hits_bb16 = fn->f_reload_hits_bb16;
    r->cz_mops_16_511 = fn->f_copy_zero_mops_16_511;
    r->cz_bytes_16_511 = fn->f_copy_zero_bytes_16_511;
}

static int cmp_fn_row_mops(const void* a, const void* b)
{
    const FuncSummaryRow* x = (const FuncSummaryRow*)a;
    const FuncSummaryRow* y = (const FuncSummaryRow*)b;
    if (y->mops_total > x->mops_total) return 1;
    if (y->mops_total < x->mops_total) return -1;
    return 0;
}

static FuncInfo* find_func_for_mop(UnitData* u, uint64_t gidx, uint32_t* hint)
{
    if (u->func_cnt == 0u) return NULL;
    uint32_t i = *hint;
    if (i < u->func_cnt && gidx >= u->funcs[i].mop_start && gidx < u->funcs[i].mop_end)
    {
        return &u->funcs[i];
    }
    while (i + 1u < u->func_cnt && gidx >= u->funcs[i].mop_end)
    {
        i += 1u;
    }
    if (i < u->func_cnt && gidx >= u->funcs[i].mop_start && gidx < u->funcs[i].mop_end)
    {
        *hint = i;
        return &u->funcs[i];
    }
    // Binary search fallback
    uint32_t lo = 0u, hi = u->func_cnt;
    while (lo < hi)
    {
        const uint32_t mid = lo + (hi - lo) / 2u;
        if (gidx < u->funcs[mid].mop_start) hi = mid;
        else if (gidx >= u->funcs[mid].mop_end) lo = mid + 1u;
        else { *hint = mid; return &u->funcs[mid]; }
    }
    return NULL;
}

static void analyze_unit(UnitData* u)
{
    g_st.units += 1u;
    g_st.funcs += u->func_cnt;
    g_st.flushes += u->flush_cnt;

    for (uint32_t fi = 0u; fi < u->func_cnt; fi += 1u)
    {
        FuncInfo* fn = &u->funcs[fi];
        func_finalize_slots(fn);
        fn->text_start = UINT32_MAX;
        fn->text_end = 0u;
        for (uint32_t li = 0u; li < fn->loc_cnt; li += 1u)
        {
            const uint32_t fl = fn->locs[li].flags;
            if ((fl & WFC_LOC_SCALAR) != 0u)
            {
                g_st.ov5300_scalar_locals += 1u;
                if ((fl & WFC_LOC_PROMOTED_STOCK) != 0u) g_st.ov5300_promoted_stock += 1u;
                if ((fl & WFC_LOC_NESTED_OR_PAREN) != 0u && (fl & WFC_LOC_ADDR_TAKEN) == 0u)
                {
                    g_st.ov5300_nested_cand += 1u;
                    if ((fl & WFC_LOC_FOR_PAREN) != 0u) g_st.ov5300_for_paren += 1u;
                    if ((fl & WFC_LOC_5300_FREE_AT_DECL) != 0u) g_st.ov5300_free_at_decl += 1u;
                }
            }
        }
        g_st.ov5300_end_cap += fn->cap5300_cnt;
        const uint32_t unused = (fn->ep_used_callee > fn->fn_next_callee) ? (fn->ep_used_callee - fn->fn_next_callee) : 0u;
        g_st.ov5302_unused_slots_all += unused;
        if (fn->prolog_buffered)
        {
            g_st.ov5302_unused_slots_buf += unused;
            g_st.ov5302_dead_mops_buf += 2u * unused;
            g_st.ov5302_dead_bytes_stock += 9u * unused;
            g_st.ov5302_dead_bytes_5239 += 6u * unused;
            fn->f_5302_dead_mops = 2u * unused;
            const uint32_t rem_unused = (fn->ep_used_callee > fn->sim_5300_cap_nc) ? (fn->ep_used_callee - fn->sim_5300_cap_nc) : 0u;
            g_st.ov5302_post5300_dead_mops += 2u * rem_unused;
        }
    }

    // Build flat global mop arrays for the unit (for exact Part B byte lookup and label/loop resolution)
    uint64_t total_m = 0u;
    for (uint32_t fli = 0u; fli < u->flush_cnt; fli += 1u)
    {
        if (u->flushes[fli].global_mop_base != total_m)
        {
            fprintf(stderr, "ERROR: unit %s flush %u global_mop_base=%" PRIu64 " expected %" PRIu64 "\n",
                    u->path, fli, u->flushes[fli].global_mop_base, total_m);
            exit(2);
        }
        total_m += u->flushes[fli].mop_count;
    }
    if (total_m != u->total_mops)
    {
        fprintf(stderr, "ERROR: unit %s sum(flush mops)=%" PRIu64 " != unit_end.total_mops=%" PRIu64 "\n",
                u->path, total_m, u->total_mops);
        exit(2);
    }

    uint32_t* mop_text_off = total_m ? malloc(total_m * sizeof(uint32_t)) : NULL;
    uint8_t* mop_len_arr = total_m ? malloc(total_m * sizeof(uint8_t)) : NULL;
    uint8_t* mop_len5239_arr = total_m ? malloc(total_m * sizeof(uint8_t)) : NULL;
    uint32_t* mop_elim = total_m ? calloc(total_m, sizeof(uint32_t)) : NULL;
    uint32_t* mop_fn_idx = total_m ? malloc(total_m * sizeof(uint32_t)) : NULL;

    // Pass 1: compute exact text offsets, check byte reconciliation, and build per-tile label offsets
    uint32_t rr_cursor = 0u;
    uint32_t running_text = 0u;
    uint32_t fn_hint = 0u;

    // Resolve labels per tile epoch
    const uint32_t MAX_LBL = 131072u;
    uint32_t* lbl_off = malloc(MAX_LBL * sizeof(uint32_t));
    memset(lbl_off, 0xff, MAX_LBL * sizeof(uint32_t));

    for (uint32_t fli = 0u; fli < u->flush_cnt; fli += 1u)
    {
        const FlushInfo* fl = &u->flushes[fli];
        while (rr_cursor < u->rr_cnt && u->rrs[rr_cursor].text_off < fl->text_start)
        {
            running_text += u->rrs[rr_cursor].nbytes;
            g_st.raw_reloc_bytes += u->rrs[rr_cursor].nbytes;
            rr_cursor += 1u;
        }
        if (running_text != fl->text_start)
        {
            fprintf(stderr, "ERROR: unit %s flush %u text_start=%u != running_text=%u\n",
                    u->path, fli, fl->text_start, running_text);
            exit(2);
        }
        for (uint32_t i = 0u; i < fl->mop_count; i += 1u)
        {
            const uint64_t g = fl->global_mop_base + i;
            const uint64_t mop = fl->mops[i];
            const uint32_t len = mop_byte_len(mop);
            const uint32_t len5 = mop_len_5239(mop, &g_st.ov5239_mov_zero, &g_st.ov5239_mov_b8,
                                               &g_st.ov5239_cmp_zero, &g_st.ov5239_disp0,
                                               &g_st.ov5239_disp8, &g_st.ov5239_imm8, &g_st.ov5239_bare_rex);
            mop_text_off[g] = running_text;
            mop_len_arr[g] = (uint8_t)len;
            mop_len5239_arr[g] = (uint8_t)len5;
            running_text += len;
            g_st.total_mops += 1u;
            g_st.text_bytes += len;
            g_st.text_bytes_5239 += len5;

            const uint32_t lo = (uint32_t)mop;
            const uint32_t op = lo & 0x3fu;
            const uint32_t flags = (lo >> 20) & 0xfu;
            if ((flags & BUSTER_WF_MOP_FLAG_RAW) != 0u)
            {
                g_st.raw_mops += 1u;
                g_st.emitted_mops += 1u;
            }
            else if (op == WF_MOP_LABEL)
            {
                g_st.label_mops += 1u;
            }
            else if (op == WF_MOP_NOP)
            {
                g_st.nop_mops += 1u;
            }
            else
            {
                g_st.emitted_mops += 1u;
            }

            FuncInfo* fn = find_func_for_mop(u, g, &fn_hint);
            mop_fn_idx[g] = fn ? (uint32_t)(fn - u->funcs) : UINT32_MAX;
            if (fn)
            {
                fn->f_mops_total += 1u;
                if (len > 0u) fn->f_mops_emitted += 1u;
                fn->f_text_bytes += len;
                if (mop_text_off[g] < fn->text_start) fn->text_start = mop_text_off[g];
                if (mop_text_off[g] + len > fn->text_end) fn->text_end = mop_text_off[g] + len;

                // Tag #5302 dead prologue pushes and epilogue reloads
                if (fn->prolog_buffered && fn->ep_used_callee > fn->fn_next_callee)
                {
                    if (g >= fn->mop_start + 3u + fn->fn_next_callee && g < fn->mop_start + 3u + fn->used_callee)
                    {
                        mop_elim[g] |= EB_OV_5302;
                    }
                    if (g >= fn->epilog_mop + 1u + fn->fn_next_callee && g < fn->epilog_mop + 1u + fn->ep_used_callee)
                    {
                        mop_elim[g] |= EB_OV_5302;
                    }
                }
            }
        }
    }
    while (rr_cursor < u->rr_cnt)
    {
        running_text += u->rrs[rr_cursor].nbytes;
        g_st.raw_reloc_bytes += u->rrs[rr_cursor].nbytes;
        rr_cursor += 1u;
    }
    if (running_text != u->text_used)
    {
        fprintf(stderr, "ERROR: unit %s exact text bytes mismatch: computed=%u != eng.text_used=%u\n",
                u->path, running_text, u->text_used);
        exit(2);
    }

    // Pass 1b: Resolve branch targets per tile epoch -> rel8 candidates + static natural loop bodies
    uint32_t fl_start = 0u;
    while (fl_start < u->flush_cnt)
    {
        const uint32_t ep = u->flushes[fl_start].tile_epoch;
        uint32_t fl_end = fl_start;
        while (fl_end < u->flush_cnt && u->flushes[fl_end].tile_epoch == ep)
        {
            fl_end += 1u;
        }
        memset(lbl_off, 0xff, MAX_LBL * sizeof(uint32_t));
        for (uint32_t fli = fl_start; fli < fl_end; fli += 1u)
        {
            const FlushInfo* fl = &u->flushes[fli];
            for (uint32_t i = 0u; i < fl->mop_count; i += 1u)
            {
                const uint64_t mop = fl->mops[i];
                const uint32_t lo = (uint32_t)mop;
                if (((lo >> 20) & BUSTER_WF_MOP_FLAG_LABEL) != 0u)
                {
                    const uint32_t lid = (uint32_t)(mop >> 32);
                    if (lid < MAX_LBL)
                    {
                        lbl_off[lid] = mop_text_off[fl->global_mop_base + i];
                    }
                }
            }
        }
        // Check branches and mark static backward-branch loop spans
        for (uint32_t fli = fl_start; fli < fl_end; fli += 1u)
        {
            const FlushInfo* fl = &u->flushes[fli];
            for (uint32_t i = 0u; i < fl->mop_count; i += 1u)
            {
                const uint64_t g = fl->global_mop_base + i;
                const uint64_t mop = fl->mops[i];
                const uint32_t lo = (uint32_t)mop;
                const uint32_t op = lo & 0x3fu;
                if (((lo >> 20) & BUSTER_WF_MOP_FLAG_BRANCH) != 0u &&
                    (op == WF_MOP_JCC_REL32 || op == WF_MOP_JMP_REL32))
                {
                    const uint32_t lid = (uint32_t)(mop >> 32);
                    if (lid < MAX_LBL && lbl_off[lid] != UINT32_MAX)
                    {
                        const uint32_t target = lbl_off[lid];
                        const uint32_t br_end = mop_text_off[g] + mop_len_arr[g];
                        const int32_t rel = (int32_t)target - (int32_t)br_end;
                        if (rel >= -128 && rel <= 127)
                        {
                            if (op == WF_MOP_JCC_REL32) g_st.ov5239_rel8_jcc += 1u;
                            else g_st.ov5239_rel8_jmp += 1u;
                        }
                        if (target < mop_text_off[g] && mop_fn_idx[g] != UINT32_MAX)
                        {
                            const FuncInfo* fn = &u->funcs[mop_fn_idx[g]];
                            // Mark mops in [target, br_end) within this function as inside a loop body
                            uint64_t k = g;
                            while (k >= fn->mop_start)
                            {
                                if (mop_text_off[k] < target) break;
                                mop_elim[k] |= EB_IN_LOOP;
                                if (k == 0u) break;
                                k -= 1u;
                            }
                        }
                    }
                }
            }
        }
        fl_start = fl_end;
    }
    free(lbl_off);

    // Pass 2: Tag Part B (#5287) copy/zero-init spans & populate exact Part B histograms!
    for (uint32_t ci = 0u; ci < u->cz_cnt; ci += 1u)
    {
        const WfcCopyZero cz = u->czs[ci];
        uint32_t mops_n = 0u;
        uint32_t bytes_n = 0u;
        uint32_t bytes5_n = 0u;
        const bool is_zero = (cz.kind == WFC_CZ_ZERO_DECL || cz.kind == WFC_CZ_ZERO_CLIT);
        const bool is_struct_copy = (cz.kind >= WFC_CZ_COPY_REP_MOVSB && cz.kind <= WFC_CZ_COPY_CALL_ARG_INLINE);
        const bool is_ld128 = (cz.kind == WFC_CZ_COPY_LDOUBLE || cz.kind == WFC_CZ_COPY_I128);
        for (uint64_t g = cz.mop_start_global; g < cz.mop_end_global && g < total_m; g += 1u)
        {
            mops_n += 1u;
            bytes_n += mop_len_arr[g];
            bytes5_n += mop_len5239_arr[g];
            if (is_zero) mop_elim[g] |= EB_OV_5287_ZERO;
            else if (is_struct_copy) mop_elim[g] |= EB_OV_5287_COPY;
        }
        const uint32_t sz = cz.eff_nbytes;
        const uint32_t bkt = cz_bucket_of(sz);
        if (is_zero)
        {
            if (cz.kind == WFC_CZ_ZERO_DECL) g_st.zero_decl_cnt += 1u;
            else g_st.zero_clit_cnt += 1u;
            g_st.zero_exact_sz[sz < 512u ? sz : 512u] += 1u;
            const CzCost cost = model_zero_cost(sz, cz.dst_disp, mops_n, bytes_n);
            CzBucketStats* bs = &g_st.zero_hist[bkt];
            bs->count += 1u;
            bs->mops_today += mops_n;
            bs->bytes_today += bytes_n;
            bs->bytes_today_5239 += bytes5_n;
            bs->avx_insns += cost.avx_insns;
            bs->avx_mops_8b += cost.avx_mops_8blane;
            bs->avx_bytes += cost.avx_bytes;
            bs->avx_disp32_ops += cost.avx_disp32_ops;
            bs->sse_mops += cost.sse_mops;
            bs->sse_bytes_stock += cost.sse_bytes_stock;
            bs->sse_bytes_5239 += cost.sse_bytes_5239;
        }
        else if (is_struct_copy)
        {
            if (cz.subsite < 12u) g_st.copy_by_subsite[cz.subsite] += 1u;
            if (cz.path_taken < 4u) g_st.copy_by_path[cz.path_taken] += 1u;
            g_st.copy_exact_sz[sz < 512u ? sz : 512u] += 1u;
            const CzCost cost = model_copy_cost(sz, cz.dst_base, cz.dst_disp, cz.src_base, cz.src_disp, mops_n, bytes_n);
            CzBucketStats* bs = &g_st.copy_hist[bkt];
            bs->count += 1u;
            bs->mops_today += mops_n;
            bs->bytes_today += bytes_n;
            bs->bytes_today_5239 += bytes5_n;
            bs->avx_insns += cost.avx_insns;
            bs->avx_mops_8b += cost.avx_mops_8blane;
            bs->avx_bytes += cost.avx_bytes;
            bs->avx_disp32_ops += cost.avx_disp32_ops;
            bs->sse_mops += cost.sse_mops;
            bs->sse_bytes_stock += cost.sse_bytes_stock;
            bs->sse_bytes_5239 += cost.sse_bytes_5239;
        }
        else if (is_ld128)
        {
            const CzCost cost = model_copy_cost(sz, cz.dst_base, cz.dst_disp, cz.src_base, cz.src_disp, mops_n, bytes_n);
            CzBucketStats* bs = &g_st.ld128_hist;
            bs->count += 1u;
            bs->mops_today += mops_n;
            bs->bytes_today += bytes_n;
            bs->bytes_today_5239 += bytes5_n;
            bs->avx_insns += cost.avx_insns;
            bs->avx_mops_8b += cost.avx_mops_8blane;
            bs->avx_bytes += cost.avx_bytes;
            bs->avx_disp32_ops += cost.avx_disp32_ops;
            bs->sse_mops += cost.sse_mops;
            bs->sse_bytes_stock += cost.sse_bytes_stock;
            bs->sse_bytes_5239 += cost.sse_bytes_5239;
        }
        if ((is_zero || is_struct_copy) && sz >= 16u && sz <= 511u && cz.mop_start_global < total_m)
        {
            const uint32_t fidx = mop_fn_idx[cz.mop_start_global];
            if (fidx != UINT32_MAX)
            {
                u->funcs[fidx].f_copy_zero_mops_16_511 += mops_n;
                u->funcs[fidx].f_copy_zero_bytes_16_511 += bytes_n;
            }
        }
    }

    // Pass 3: Exact #5321 Mop-Stream Redundancy Census (strictly per wf_encode_flush!)
    uint32_t max_fl = 0u;
    for (uint32_t fli = 0u; fli < u->flush_cnt; fli += 1u)
    {
        if (u->flushes[fli].mop_count > max_fl) max_fl = u->flushes[fli].mop_count;
    }
    uint32_t* lpos = max_fl ? malloc(max_fl * sizeof(uint32_t)) : NULL;
    uint16_t* live_after = max_fl ? malloc(max_fl * sizeof(uint16_t)) : NULL;
    bool* flags_live_after = max_fl ? malloc(max_fl * sizeof(bool)) : NULL;

    for (uint32_t fli = 0u; fli < u->flush_cnt; fli += 1u)
    {
        const FlushInfo* fl = &u->flushes[fli];
        const uint32_t N = fl->mop_count;
        const uint64_t* mops = fl->mops;
        const uint64_t gbase = fl->global_mop_base;

        // Tag #5300 overlap on every [rbp-k] load/store mop in this flush
        for (uint32_t i = 0u; i < N; i += 1u)
        {
            const uint64_t mop = mops[i];
            const uint32_t lo = (uint32_t)mop;
            const uint32_t op = lo & 0x3fu;
            const uint32_t src = (lo >> 12) & 0xfu;
            const uint32_t flg = (lo >> 20) & 0xfu;
            const int32_t disp = (int32_t)(mop >> 32);
            if ((flg & BUSTER_WF_MOP_FLAG_RAW) == 0u && mop_is_disp_mem(op) && src == WF_REG_RBP && disp < 0)
            {
                const uint32_t fidx = mop_fn_idx[gbase + i];
                if (fidx != UINT32_MAX)
                {
                    const FuncInfo* fn = &u->funcs[fidx];
                    if (slot_in_list(fn->cap5300_slots, fn->cap5300_cnt, disp))
                    {
                        mop_elim[gbase + i] |= EB_OV_5300_CAP;
                        g_st.ov5300_cap_slot_mops += 1u;
                    }
                    if (slot_in_list(fn->all5300_slots, fn->all5300_cnt, disp))
                    {
                        mop_elim[gbase + i] |= EB_OV_5300_ALL;
                        g_st.ov5300_all_slot_mops += 1u;
                    }
                }
            }
        }

        // Split flush into basic blocks strictly bounded by LABEL, JMP, JCC, RET, LEAVE_RET
        uint32_t pos = 0u;
        while (pos < N)
        {
            if (((mops[pos] & 0x3fu) == WF_MOP_LABEL && (((mops[pos] >> 20) & BUSTER_WF_MOP_FLAG_RAW) == 0u)))
            {
                pos += 1u;
                continue;
            }
            const uint32_t bb_s = pos;
            uint32_t bb_e = bb_s;
            while (bb_e < N)
            {
                const uint64_t m = mops[bb_e];
                if (mop_is_bb_end(m))
                {
                    if (((m & 0x3fu) != WF_MOP_LABEL))
                    {
                        bb_e += 1u; // include terminator (JMP/JCC/RET/LEAVE_RET) as last mop of BB
                    }
                    break;
                }
                bb_e += 1u;
            }
            if (bb_e == bb_s)
            {
                pos = bb_e + 1u;
                continue;
            }

            // Logical non-label, non-NOP emitted mop index inside BB
            uint32_t lp = 0u;
            for (uint32_t i = bb_s; i < bb_e; i += 1u)
            {
                lpos[i] = lp;
                if (mop_len_arr[gbase + i] > 0u)
                {
                    lp += 1u;
                }
            }

            // Backward liveness pass within BB [bb_s, bb_e)
            uint16_t cur_live = 0xffffu;
            bool cur_flive = true;
            {
                const uint64_t last = mops[bb_e - 1u];
                const uint32_t lop = (uint32_t)last & 0x3fu;
                const uint32_t lfl = ((uint32_t)last >> 20) & 0xfu;
                if ((lfl & BUSTER_WF_MOP_FLAG_RAW) == 0u && (lop == WF_MOP_RET || lop == WF_MOP_LEAVE_RET))
                {
                    cur_live = (1u << WF_REG_RAX) | (1u << WF_REG_RDX) | (1u << WF_REG_RBX) |
                               (1u << WF_REG_RSP) | (1u << WF_REG_RBP) | (1u << WF_REG_R12) |
                               (1u << WF_REG_R13) | (1u << WF_REG_R14) | (1u << WF_REG_R15);
                    cur_flive = false;
                }
            }
            for (uint32_t i = bb_e; i > bb_s; i -= 1u)
            {
                const uint32_t k = i - 1u;
                live_after[k] = cur_live;
                flags_live_after[k] = cur_flive;
                const uint64_t m = mops[k];
                const uint32_t lo = (uint32_t)m;
                const uint32_t op = lo & 0x3fu;
                const uint32_t flg = (lo >> 20) & 0xfu;
                if ((flg & BUSTER_WF_MOP_FLAG_RAW) != 0u)
                {
                    cur_live = 0xffffu;
                    cur_flive = true;
                }
                else if (op == WF_MOP_CALL_REL32 || op == WF_MOP_CALL_REG)
                {
                    // R10 and R11 are ALWAYS dead entering a SysV call; call writes all caller-saved regs
                    const uint16_t rd = (uint16_t)mop_read_regs(m);
                    const uint16_t wr = (uint16_t)mop_write_regs(m);
                    cur_live = (uint16_t)((cur_live & ~wr) | rd);
                    cur_flive = false;
                }
                else
                {
                    const uint16_t rd = (uint16_t)mop_read_regs(m);
                    const uint16_t wr = (uint16_t)mop_write_regs(m);
                    cur_live = (uint16_t)((cur_live & ~wr) | rd);
                    if (mop_reads_flags(m)) cur_flive = true;
                    else if (mop_writes_flags(m)) cur_flive = false;
                }
            }

            // Forward pass: Rule 1 (caches), Rule 2 (self-moves), Rule 3 (copy-prop + LEA), Rule 4 (dead stores)
            SlotEntry c_dm16[16];
            SlotEntry c_lru16[16];
            SlotEntry c_unlim[256];
            SlotEntry c_oracle[256];
            SlotEntry c_l2l[16];
            PendingStore pstores[128];
            cache_clear(c_dm16, 16u);
            cache_clear(c_lru16, 16u);
            cache_clear(c_unlim, 256u);
            cache_clear(c_oracle, 256u);
            cache_clear(c_l2l, 16u);
            for (uint32_t k = 0u; k < 128u; k += 1u) pstores[k].valid = false;

            uint32_t zext32_mask = 0u;
            uint32_t tick = 1u;

            for (uint32_t i = bb_s; i < bb_e; i += 1u)
            {
                const uint64_t mop = mops[i];
                const uint64_t g = gbase + i;
                const uint32_t lo = (uint32_t)mop;
                const uint32_t op = lo & 0x3fu;
                const uint32_t sz = (lo >> 6) & 3u;
                const uint32_t dst = (lo >> 8) & 0xfu;
                const uint32_t src = (lo >> 12) & 0xfu;
                const uint32_t flg = (lo >> 20) & 0xfu;
                const int32_t disp = (int32_t)(mop >> 32);
                const bool is_raw = (flg & BUSTER_WF_MOP_FLAG_RAW) != 0u;

                if (mop_len_arr[g] == 0u)
                {
                    continue;
                }
                if (is_raw || op == WF_MOP_CALL_REL32 || op == WF_MOP_CALL_REG)
                {
                    cache_clear(c_dm16, 16u);
                    cache_clear(c_lru16, 16u);
                    cache_clear(c_unlim, 256u);
                    cache_clear(c_oracle, 256u);
                    cache_clear(c_l2l, 16u);
                    for (uint32_t k = 0u; k < 128u; k += 1u) pstores[k].valid = false;
                    zext32_mask = is_raw ? 0u : (zext32_mask & ~mop_write_regs(mop));
                    continue;
                }

                // --- Rule 2: Self-moves ---
                if (op == WF_MOP_MOV_RR && dst == src)
                {
                    if (sz == 3u)
                    {
                        g_st.r2_selfmov64 += 1u;
                        mop_elim[g] |= EB_SELFMOV64;
                    }
                    else if (sz == 2u)
                    {
                        g_st.r2_selfmov32_total += 1u;
                        if (((zext32_mask >> dst) & 1u) != 0u)
                        {
                            g_st.r2_selfmov32_redundant += 1u;
                            mop_elim[g] |= EB_SELFMOV32_RED;
                        }
                    }
                }

                // --- Rule 3a: Forward short-chain copy propagation (MOV_RR tmp, src -> single-use consumer) ---
                if (op == WF_MOP_MOV_RR && dst != src)
                {
                    const uint8_t tmp = (uint8_t)dst;
                    const uint8_t sreg = (uint8_t)src;
                    const bool s_z32 = ((zext32_mask >> sreg) & 1u) != 0u;
                    bool clobbered = false;
                    for (uint32_t j = i + 1u; j < bb_e && (lpos[j] - lpos[i]) <= 3u; j += 1u)
                    {
                        const uint64_t mj = mops[j];
                        if (mop_len_arr[gbase + j] == 0u) continue;
                        const uint32_t rdj = mop_read_regs(mj);
                        const uint32_t wrj = mop_write_regs(mj);
                        if (((rdj >> tmp) & 1u) != 0u)
                        {
                            if (!clobbered && can_fwd_subst(mj, (uint8_t)sz, tmp, sreg, s_z32))
                            {
                                const bool j_writes_tmp = ((wrj >> tmp) & 1u) != 0u;
                                const bool dead_bb = j_writes_tmp || (((live_after[j] >> tmp) & 1u) == 0u);
                                // Check if dead strictly inside 4-mop window [i .. i+3]
                                bool dead_win4 = j_writes_tmp;
                                if (!dead_win4)
                                {
                                    for (uint32_t k = j + 1u; k < bb_e && (lpos[k] - lpos[i]) <= 3u; k += 1u)
                                    {
                                        const uint64_t mk = mops[k];
                                        if (mop_len_arr[gbase + k] == 0u) continue;
                                        if (((mop_read_regs(mk) >> tmp) & 1u) != 0u) break;
                                        if (((mop_write_regs(mk) >> tmp) & 1u) != 0u) { dead_win4 = true; break; }
                                    }
                                }
                                if (dead_win4)
                                {
                                    g_st.r3_fwd_win4 += 1u;
                                    g_st.r3_fwd_bb += 1u;
                                    mop_elim[g] |= EB_COPY_FWD_WIN4 | EB_COPY_FWD_BB;
                                }
                                else if (dead_bb)
                                {
                                    g_st.r3_fwd_bb += 1u;
                                    mop_elim[g] |= EB_COPY_FWD_BB;
                                }
                                else
                                {
                                    g_st.r3_fwd_unproven += 1u;
                                }
                            }
                            break;
                        }
                        if (((wrj >> tmp) & 1u) != 0u || ((wrj >> sreg) & 1u) != 0u)
                        {
                            clobbered = true;
                            break;
                        }
                    }

                    // --- Rule 3c: MOV_RR(3, dst, src); ADD_RR/ADD_RI(3, dst, ...) -> LEA (flags dead) ---
                    if (sz == 3u && (sreg & 7u) != 4u && i + 1u < bb_e)
                    {
                        const uint64_t mn = mops[i + 1u];
                        const uint32_t nlo = (uint32_t)mn;
                        const uint32_t nop = nlo & 0x3fu;
                        const uint32_t nsz = (nlo >> 6) & 3u;
                        const uint32_t ndst = (nlo >> 8) & 0xfu;
                        const uint32_t nsrc = (nlo >> 12) & 0xfu;
                        const uint32_t nfl = (nlo >> 20) & 0xfu;
                        if ((nfl & BUSTER_WF_MOP_FLAG_RAW) == 0u && nsz == 3u && ndst == tmp && !flags_live_after[i + 1u])
                        {
                            if ((nop == WF_MOP_ADD_RI) || (nop == WF_MOP_ADD_RR && nsrc != tmp && nsrc != WF_REG_RSP))
                            {
                                g_st.r3_lea_fuse += 1u;
                                mop_elim[g] |= EB_LEA_FUSE;
                            }
                        }
                    }
                }

                // --- Rule 1: Frame-slot reload check (LOAD_DISP / LOAD_DISP32S [rbp-k]) ---
                // Run BEFORE Rule 3b so Rule 3b never double-eliminates a reload already elided/forwarded by Rule 1!
                if ((op == WF_MOP_LOAD_DISP || op == WF_MOP_LOAD_DISP32S) && src == WF_REG_RBP && disp < 0)
                {
                    const uint8_t lwidth = (op == WF_MOP_LOAD_DISP && sz == 3u) ? 8u : 4u;
                    const SlotEntry* e_unl = cache_find(c_unlim, 256u, disp);
                    const SlotEntry* e_lru = cache_find(c_lru16, 16u, disp);
                    const SlotEntry* e_dm = cache_find(c_dm16, 16u, disp);
                    const SlotEntry* e_ora = cache_find(c_oracle, 256u, disp);
                    const SlotEntry* e_l2l = cache_find(c_l2l, 16u, disp);

                    if (e_l2l != NULL && e_l2l->width >= lwidth)
                    {
                        g_st.r1_load_to_load_bb16 += 1u;
                        if (op == WF_MOP_LOAD_DISP && dst == e_l2l->reg && (sz == 3u || ((zext32_mask >> dst) & 1u)))
                        {
                            g_st.r1_load_to_load_same_bb16 += 1u;
                        }
                    }

                    if (e_ora != NULL && e_ora->width >= lwidth && (e_unl == NULL || e_unl->width < lwidth))
                    {
                        g_st.r1_alias_oracle_extra += 1u;
                    }

                    if (e_unl != NULL && e_unl->width >= lwidth)
                    {
                        const uint32_t dist = lpos[i] - e_unl->store_lpos;
                        const bool same_elim = (op == WF_MOP_LOAD_DISP) && (dst == e_unl->reg) &&
                                               (sz == 3u || ((zext32_mask >> dst) & 1u) != 0u);
                        const bool is_cap = e_unl->is_5300_cap;
                        const bool is_all = e_unl->is_5300_all;
                        bool chained_elim = false;
                        if (!same_elim && op == WF_MOP_LOAD_DISP)
                        {
                            const uint8_t tmp = (uint8_t)dst;
                            const uint8_t sreg = e_unl->reg;
                            const bool s_z32 = ((zext32_mask >> sreg) & 1u) != 0u;
                            bool clob = false;
                            for (uint32_t j = i + 1u; j < bb_e && (lpos[j] - lpos[i]) <= 3u; j += 1u)
                            {
                                const uint64_t mj = mops[j];
                                if (mop_len_arr[gbase + j] == 0u) continue;
                                const uint32_t rdj = mop_read_regs(mj);
                                const uint32_t wrj = mop_write_regs(mj);
                                if (((rdj >> tmp) & 1u) != 0u)
                                {
                                    if (!clob && can_fwd_subst(mj, (uint8_t)sz, tmp, sreg, s_z32) &&
                                        (((wrj >> tmp) & 1u) != 0u || ((live_after[j] >> tmp) & 1u) == 0u))
                                    {
                                        chained_elim = true;
                                    }
                                    break;
                                }
                                if (((wrj >> tmp) & 1u) != 0u || ((wrj >> sreg) & 1u) != 0u)
                                {
                                    clob = true;
                                    break;
                                }
                            }
                        }

                        const uint32_t len_s = mop_len_arr[g];
                        const uint32_t len_5 = mop_len5239_arr[g];
                        const uint32_t mov_5 = (sz == 2u && dst < 8u && e_unl->reg < 8u) ? 2u : 3u;
                        const uint32_t diff_save_s = len_s > 3u ? (len_s - 3u) : 0u;
                        const uint32_t diff_save_5 = len_5 > mov_5 ? (len_5 - mov_5) : 0u;

                        if (dist >= 1u && dist <= 3u)
                        {
                            const uint32_t b = dist - 1u;
                            if (same_elim)
                            {
                                g_st.r1_same_dist[b] += 1u;
                                if (!is_cap) g_st.r1_same_resid_cap[b] += 1u;
                                if (!is_all) g_st.r1_same_resid_all[b] += 1u;
                                g_st.r1_bytes_same_stock[b] += len_s;
                                g_st.r1_bytes_same_5239[b] += len_5;
                                mop_elim[g] |= EB_RELOAD_SAME_WIN4 | EB_RELOAD_SAME_BB16L | EB_RELOAD_SAME_BB16D | EB_RELOAD_SAME_BBUNL;
                            }
                            else
                            {
                                g_st.r1_diff_dist[b] += 1u;
                                if (!is_cap) g_st.r1_diff_resid_cap[b] += 1u;
                                g_st.r1_bytes_diff_stock[b] += diff_save_s;
                                g_st.r1_bytes_diff_5239[b] += diff_save_5;
                                mop_elim[g] |= EB_RELOAD_DIFF_WIN4 | EB_RELOAD_DIFF_BB16L;
                                if (chained_elim)
                                {
                                    g_st.r1_chain_dist[b] += 1u;
                                    if (!is_cap) g_st.r1_chain_resid_cap[b] += 1u;
                                    mop_elim[g] |= EB_RELOAD_CHAIN_WIN4 | EB_RELOAD_CHAIN_BB16L;
                                }
                            }
                        }
                        else if (dist > 3u)
                        {
                            if (same_elim)
                            {
                                g_st.r1_same_dist[5] += 1u;
                                if (!is_cap) g_st.r1_same_resid_cap[5] += 1u;
                                if (!is_all) g_st.r1_same_resid_all[5] += 1u;
                                g_st.r1_bytes_same_stock[5] += len_s;
                                g_st.r1_bytes_same_5239[5] += len_5;
                                mop_elim[g] |= EB_RELOAD_SAME_BBUNL;
                            }
                            else
                            {
                                g_st.r1_diff_dist[5] += 1u;
                                if (!is_cap) g_st.r1_diff_resid_cap[5] += 1u;
                                g_st.r1_bytes_diff_stock[5] += diff_save_s;
                                g_st.r1_bytes_diff_5239[5] += diff_save_5;
                                if (chained_elim)
                                {
                                    g_st.r1_chain_dist[5] += 1u;
                                    if (!is_cap) g_st.r1_chain_resid_cap[5] += 1u;
                                }
                            }
                            if (e_lru != NULL && e_lru->width >= lwidth)
                            {
                                if (same_elim)
                                {
                                    g_st.r1_same_dist[3] += 1u;
                                    if (!is_cap) g_st.r1_same_resid_cap[3] += 1u;
                                    if (!is_all) g_st.r1_same_resid_all[3] += 1u;
                                    g_st.r1_bytes_same_stock[3] += len_s;
                                    g_st.r1_bytes_same_5239[3] += len_5;
                                    mop_elim[g] |= EB_RELOAD_SAME_BB16L;
                                }
                                else
                                {
                                    g_st.r1_diff_dist[3] += 1u;
                                    if (!is_cap) g_st.r1_diff_resid_cap[3] += 1u;
                                    g_st.r1_bytes_diff_stock[3] += diff_save_s;
                                    g_st.r1_bytes_diff_5239[3] += diff_save_5;
                                    mop_elim[g] |= EB_RELOAD_DIFF_BB16L;
                                    if (chained_elim)
                                    {
                                        g_st.r1_chain_dist[3] += 1u;
                                        if (!is_cap) g_st.r1_chain_resid_cap[3] += 1u;
                                        mop_elim[g] |= EB_RELOAD_CHAIN_BB16L;
                                    }
                                }
                            }
                            if (e_dm != NULL && e_dm->width >= lwidth)
                            {
                                if (same_elim)
                                {
                                    g_st.r1_same_dist[4] += 1u;
                                    if (!is_cap) g_st.r1_same_resid_cap[4] += 1u;
                                    if (!is_all) g_st.r1_same_resid_all[4] += 1u;
                                    g_st.r1_bytes_same_stock[4] += len_s;
                                    g_st.r1_bytes_same_5239[4] += len_5;
                                    mop_elim[g] |= EB_RELOAD_SAME_BB16D;
                                }
                                else
                                {
                                    g_st.r1_diff_dist[4] += 1u;
                                    if (!is_cap) g_st.r1_diff_resid_cap[4] += 1u;
                                    g_st.r1_bytes_diff_stock[4] += diff_save_s;
                                    g_st.r1_bytes_diff_5239[4] += diff_save_5;
                                    if (chained_elim)
                                    {
                                        g_st.r1_chain_dist[4] += 1u;
                                        if (!is_cap) g_st.r1_chain_resid_cap[4] += 1u;
                                    }
                                }
                            }
                        }
                    }
                }

                // --- Rule 3b: Backward destination retarget (PRODUCER tmp -> MOV_RR real_dst, tmp) ---
                // Guard: skip if producer was already elided/forwarded by Rule 1 (no double elimination!)
                if (mop_is_pure_producer(op) &&
                    (mop_elim[g] & (EB_RELOAD_SAME_WIN4 | EB_RELOAD_SAME_BB16L | EB_RELOAD_CHAIN_WIN4 | EB_RELOAD_CHAIN_BB16L)) == 0u)
                {
                    const uint8_t tmp = (uint8_t)dst;
                    uint8_t dummy_r = 0u;
                    const bool prod_z32 = mop_writes_32_zext(mop, &dummy_r);
                    for (uint32_t j = i + 1u; j < bb_e && (lpos[j] - lpos[i]) <= 3u; j += 1u)
                    {
                        const uint64_t mj = mops[j];
                        if (mop_len_arr[gbase + j] == 0u) continue;
                        const uint32_t jlo = (uint32_t)mj;
                        const uint32_t jop = jlo & 0x3fu;
                        const uint32_t jsz = (jlo >> 6) & 3u;
                        const uint32_t jdst = (jlo >> 8) & 0xfu;
                        const uint32_t jsrc = (jlo >> 12) & 0xfu;
                        const uint32_t jfl = (jlo >> 20) & 0xfu;
                        if ((jfl & BUSTER_WF_MOP_FLAG_RAW) == 0u && jop == WF_MOP_MOV_RR && jsrc == tmp && jdst != tmp &&
                            jdst != WF_REG_RSP && jdst != WF_REG_RBP && (jsz == 3u || prod_z32))
                        {
                            bool rdst_conflict = false;
                            for (uint32_t k = i + 1u; k < j; k += 1u)
                            {
                                if ((((mop_read_regs(mops[k]) | mop_write_regs(mops[k])) >> jdst) & 1u) != 0u)
                                {
                                    rdst_conflict = true;
                                    break;
                                }
                            }
                            if (!rdst_conflict)
                            {
                                const bool dead_bb = (((live_after[j] >> tmp) & 1u) == 0u);
                                bool dead_win4 = false;
                                for (uint32_t k = j + 1u; k < bb_e && (lpos[k] - lpos[i]) <= 3u; k += 1u)
                                {
                                    const uint64_t mk = mops[k];
                                    if (mop_len_arr[gbase + k] == 0u) continue;
                                    if (((mop_read_regs(mk) >> tmp) & 1u) != 0u) break;
                                    if (((mop_write_regs(mk) >> tmp) & 1u) != 0u) { dead_win4 = true; break; }
                                }
                                if (dead_win4)
                                {
                                    g_st.r3_bwd_win4 += 1u;
                                    g_st.r3_bwd_bb += 1u;
                                    mop_elim[gbase + j] |= EB_COPY_BWD_WIN4 | EB_COPY_BWD_BB;
                                }
                                else if (dead_bb)
                                {
                                    g_st.r3_bwd_bb += 1u;
                                    mop_elim[gbase + j] |= EB_COPY_BWD_BB;
                                }
                                else
                                {
                                    g_st.r3_bwd_unproven += 1u;
                                }
                            }
                            break;
                        }
                        if ((((mop_read_regs(mj) | mop_write_regs(mj)) >> tmp) & 1u) != 0u)
                        {
                            break;
                        }
                    }
                }

                // --- Rule 4: Dead stores & pending-store tracking ---
                const bool is_mem_read = (op >= WF_MOP_LOAD_DISP && op <= WF_MOP_LOAD_DISP32S) ||
                                         (op >= WF_MOP_ADD_MEM && op <= WF_MOP_CMP_MEM) || op == WF_MOP_ADD_MI8;
                const bool is_mem_write = (op == WF_MOP_STORE_DISP || op == WF_MOP_STORE_DISP8 ||
                                           op == WF_MOP_STORE_DISP16 || op == WF_MOP_STORE_RIP || op == WF_MOP_ADD_MI8);
                if (is_mem_read)
                {
                    if (src != WF_REG_RBP)
                    {
                        // Indirect load could read any [rbp-k]
                        for (uint32_t k = 0u; k < 128u; k += 1u) pstores[k].valid = false;
                    }
                    else
                    {
                        const uint32_t rw = mop_mem_width(op, sz);
                        for (uint32_t k = 0u; k < 128u; k += 1u)
                        {
                            if (pstores[k].valid && ranges_overlap(pstores[k].disp, pstores[k].width, disp, rw))
                            {
                                pstores[k].valid = false;
                            }
                        }
                    }
                }
                if (is_mem_write)
                {
                    if (op == WF_MOP_STORE_RIP || src != WF_REG_RBP)
                    {
                        // Non-rbp store strictly invalidates all frame-slot caches
                        cache_clear(c_dm16, 16u);
                        cache_clear(c_lru16, 16u);
                        cache_clear(c_unlim, 256u);
                        cache_clear(c_l2l, 16u);
                        // Alias-oracle cache only invalidates addr_taken slots!
                        const uint32_t fidx = mop_fn_idx[g];
                        const FuncInfo* fn = (fidx != UINT32_MAX) ? &u->funcs[fidx] : NULL;
                        for (uint32_t k = 0u; k < 256u; k += 1u)
                        {
                            if (c_oracle[k].valid && (!fn || slot_in_list(fn->at_slots, fn->at_cnt, c_oracle[k].disp)))
                            {
                                c_oracle[k].valid = false;
                            }
                        }
                    }
                    else
                    {
                        const uint32_t ww = mop_mem_width(op, sz);
                        cache_inval_overlap(c_dm16, 16u, disp, ww);
                        cache_inval_overlap(c_lru16, 16u, disp, ww);
                        cache_inval_overlap(c_unlim, 256u, disp, ww);
                        cache_inval_overlap(c_oracle, 256u, disp, ww);
                        cache_inval_overlap(c_l2l, 16u, disp, ww);

                        if (op == WF_MOP_STORE_DISP && disp < 0)
                        {
                            // Check dead pending store at same [rbp+disp]
                            for (uint32_t k = 0u; k < 128u; k += 1u)
                            {
                                if (pstores[k].valid && pstores[k].disp == disp && ww >= pstores[k].width)
                                {
                                    const uint32_t dist = lpos[i] - pstores[k].lpos;
                                    const uint64_t old_g = gbase + pstores[k].mop_idx;
                                    if (dist == 1u) g_st.r4_dist1 += 1u;
                                    else if (dist <= 3u) g_st.r4_dist23 += 1u;
                                    else g_st.r4_bb_gt3 += 1u;
                                    if (pstores[k].from_zero_init) g_st.r4_from_zero_init += 1u;
                                    mop_elim[old_g] |= EB_DEADSTORE_BB;
                                    if (dist <= 3u) mop_elim[old_g] |= EB_DEADSTORE_WIN4;
                                    if (!pstores[k].is_5300_cap)
                                    {
                                        g_st.r4_resid_cap_bb += 1u;
                                        if (dist <= 3u) g_st.r4_resid_cap_win4 += 1u;
                                    }
                                    if (!pstores[k].is_5300_all) g_st.r4_resid_all_bb += 1u;
                                    pstores[k].valid = false;
                                }
                                else if (pstores[k].valid && ranges_overlap(pstores[k].disp, pstores[k].width, disp, ww))
                                {
                                    pstores[k].valid = false;
                                }
                            }
                            // Insert new pending store
                            int free_ps = -1;
                            for (uint32_t k = 0u; k < 128u; k += 1u)
                            {
                                if (!pstores[k].valid) { free_ps = (int)k; break; }
                            }
                            const bool is_cap = (mop_elim[g] & EB_OV_5300_CAP) != 0u;
                            const bool is_all = (mop_elim[g] & EB_OV_5300_ALL) != 0u;
                            if (free_ps >= 0)
                            {
                                pstores[free_ps] = (PendingStore){
                                    .valid = true, .disp = disp, .width = (uint8_t)ww,
                                    .lpos = lpos[i], .mop_idx = i,
                                    .from_zero_init = (mop_elim[g] & EB_OV_5287_ZERO) != 0u,
                                    .is_5300_cap = is_cap, .is_5300_all = is_all,
                                };
                            }
                            // Populate frame-slot caches
                            tick += 1u;
                            cache_insert_dm16(c_dm16, disp, (uint8_t)ww, (uint8_t)dst, lpos[i], i, tick, is_cap, is_all);
                            cache_insert_lru(c_lru16, 16u, disp, (uint8_t)ww, (uint8_t)dst, lpos[i], i, tick, is_cap, is_all);
                            cache_insert_lru(c_unlim, 256u, disp, (uint8_t)ww, (uint8_t)dst, lpos[i], i, tick, is_cap, is_all);
                            cache_insert_lru(c_oracle, 256u, disp, (uint8_t)ww, (uint8_t)dst, lpos[i], i, tick, is_cap, is_all);
                        }
                    }
                }

                // Update register clobbers on caches & zext32_mask
                const uint32_t wregs = mop_write_regs(mop);
                if (wregs != 0u)
                {
                    if ((wregs & (1u << WF_REG_RBP)) != 0u)
                    {
                        cache_clear(c_dm16, 16u);
                        cache_clear(c_lru16, 16u);
                        cache_clear(c_unlim, 256u);
                        cache_clear(c_oracle, 256u);
                        cache_clear(c_l2l, 16u);
                    }
                    else
                    {
                        cache_inval_reg(c_dm16, 16u, wregs);
                        cache_inval_reg(c_lru16, 16u, wregs);
                        cache_inval_reg(c_unlim, 256u, wregs);
                        cache_inval_reg(c_oracle, 256u, wregs);
                        cache_inval_reg(c_l2l, 16u, wregs);
                    }
                    zext32_mask &= ~wregs;
                    uint8_t zr = 0u;
                    if (mop_writes_32_zext(mop, &zr))
                    {
                        zext32_mask |= (1u << zr);
                    }
                }

                // Populate load-to-load cache on LOAD_DISP [rbp-k] (after register invalidation!)
                if (op == WF_MOP_LOAD_DISP && src == WF_REG_RBP && disp < 0 && dst != WF_REG_RBP)
                {
                    tick += 1u;
                    const uint8_t lw = (sz == 3u) ? 8u : 4u;
                    cache_insert_lru(c_l2l, 16u, disp, lw, (uint8_t)dst, lpos[i], i, tick, false, false);
                }
            }
            pos = bb_e;
        }
    }

    // Pass 4: Disjoint union aggregation & per-function / loop / perf-IP attribution
    const uint32_t M_WIN4 = EB_RELOAD_SAME_WIN4 | EB_SELFMOV64 | EB_SELFMOV32_RED |
                            EB_COPY_FWD_WIN4 | EB_COPY_BWD_WIN4 | EB_LEA_FUSE | EB_DEADSTORE_WIN4;
    const uint32_t M_BB16 = EB_RELOAD_SAME_BB16L | EB_SELFMOV64 | EB_SELFMOV32_RED |
                            EB_COPY_FWD_BB | EB_COPY_BWD_BB | EB_LEA_FUSE | EB_DEADSTORE_BB;
    const uint32_t M_WIN4_CH = M_WIN4 | EB_RELOAD_CHAIN_WIN4;
    const uint32_t M_BB16_CH = M_BB16 | EB_RELOAD_CHAIN_BB16L;
    const uint32_t M_BB16_OPT = M_BB16_CH | EB_RELOAD_DIFF_BB16L;

    for (uint64_t g = 0u; g < total_m; g += 1u)
    {
        const uint32_t e = mop_elim[g];
        const uint32_t ls = mop_len_arr[g];
        const uint32_t l5 = mop_len5239_arr[g];
        const bool ov_cap = ((e & (EB_OV_5300_CAP | EB_OV_5302)) != 0u);
        const bool ov_all = ((e & (EB_OV_5300_ALL | EB_OV_5302)) != 0u);
        const bool in_loop = ((e & EB_IN_LOOP) != 0u);
        FuncInfo* fn = (mop_fn_idx[g] != UINT32_MAX) ? &u->funcs[mop_fn_idx[g]] : NULL;

        if (in_loop)
        {
            g_st.loop_mops += 1u;
            g_st.loop_bytes += ls;
            if (fn) { fn->f_loop_mops += 1u; fn->f_loop_bytes += ls; }
        }
        if ((e & (EB_RELOAD_SAME_BB16L | EB_RELOAD_DIFF_BB16L)) != 0u && fn)
        {
            fn->f_reload_hits_bb16 += 1u;
            if (in_loop) fn->f_loop_reload_hits_bb16 += 1u;
        }

        if ((e & M_WIN4) != 0u)
        {
            g_st.u_win4_gross_mops += 1u;
            g_st.u_win4_gross_bytes_stock += ls;
            g_st.u_win4_gross_bytes_5239 += l5;
            if (fn) fn->f_elim_win4_gross += 1u;
            if (!ov_cap)
            {
                g_st.u_win4_resid_cap_mops += 1u;
                g_st.u_win4_resid_cap_bytes_stock += ls;
                g_st.u_win4_resid_cap_bytes_5239 += l5;
                if (fn) fn->f_elim_win4_resid_cap += 1u;
                if (in_loop)
                {
                    g_st.loop_win4_resid_cap_mops += 1u;
                    if (fn) fn->f_loop_elim_win4_resid_cap += 1u;
                }
            }
            if (!ov_all) g_st.u_win4_resid_all_mops += 1u;
        }
        if ((e & M_WIN4_CH) != 0u && !ov_cap)
        {
            g_st.u_win4_chain_resid_cap_mops += 1u;
        }
        if ((e & M_BB16) != 0u)
        {
            g_st.u_bb16_gross_mops += 1u;
            g_st.u_bb16_gross_bytes_stock += ls;
            g_st.u_bb16_gross_bytes_5239 += l5;
            if (fn) fn->f_elim_bb16_gross += 1u;
            if (!ov_cap)
            {
                g_st.u_bb16_resid_cap_mops += 1u;
                g_st.u_bb16_resid_cap_bytes_stock += ls;
                g_st.u_bb16_resid_cap_bytes_5239 += l5;
                if (fn) fn->f_elim_bb16_resid_cap += 1u;
                if (in_loop)
                {
                    g_st.loop_bb16_resid_cap_mops += 1u;
                    if (fn) fn->f_loop_elim_bb16_resid_cap += 1u;
                }
            }
            if (!ov_all) g_st.u_bb16_resid_all_mops += 1u;
        }
        if ((e & M_BB16_CH) != 0u)
        {
            g_st.u_bb16_chain_gross_mops += 1u;
            if (!ov_cap)
            {
                g_st.u_bb16_chain_resid_cap_mops += 1u;
                g_st.u_bb16_chain_resid_cap_bytes_stock += ls;
                g_st.u_bb16_chain_resid_cap_bytes_5239 += l5;
                if (fn) fn->f_elim_bb16_chained_resid_cap += 1u;
                if (in_loop)
                {
                    g_st.loop_bb16_chain_resid_cap_mops += 1u;
                    if (fn) fn->f_loop_elim_bb16_chained_resid_cap += 1u;
                }
            }
            if (!ov_all) g_st.u_bb16_chain_resid_all_mops += 1u;
        }
        if ((e & M_BB16_OPT) != 0u && !ov_cap)
        {
            g_st.u_bb16_opt_resid_cap_mops += 1u;
            if (in_loop) g_st.loop_bb16_opt_resid_cap_mops += 1u;
        }
    }

    // Optional Pass 5: Exact dynamic perf IP-offset join!
    if (g_perf_ip_cnt > 0u)
    {
        for (uint32_t fi = 0u; fi < u->func_cnt; fi += 1u)
        {
            const FuncInfo* fn = &u->funcs[fi];
            if (!fn->name || fn->text_start == UINT32_MAX) continue;
            for (uint32_t si = 0u; si < g_perf_ip_cnt; si += 1u)
            {
                if (strcmp(g_perf_ips[si].func_name, fn->name) != 0) continue;
                const uint32_t abs_off = fn->text_start + g_perf_ips[si].func_off;
                // Find mop containing abs_off
                uint64_t lo = fn->mop_start, hi = fn->mop_end;
                while (lo < hi)
                {
                    const uint64_t mid = lo + (hi - lo) / 2u;
                    if (mop_text_off[mid] + mop_len_arr[mid] <= abs_off) lo = mid + 1u;
                    else if (mop_text_off[mid] > abs_off) hi = mid;
                    else
                    {
                        const uint32_t e = mop_elim[mid];
                        const bool ov_cap = ((e & (EB_OV_5300_CAP | EB_OV_5302)) != 0u);
                        const uint64_t w = g_perf_ips[si].samples;
                        g_st.perf_matched_samples += w;
                        if ((e & M_WIN4) != 0u && !ov_cap) g_st.perf_win4_resid_cap_samples += w;
                        if ((e & M_BB16) != 0u && !ov_cap) g_st.perf_bb16_resid_cap_samples += w;
                        if ((e & M_BB16_CH) != 0u && !ov_cap) g_st.perf_bb16_chain_resid_cap_samples += w;
                        if ((e & EB_RELOAD_DIFF_BB16L) != 0u && !ov_cap) g_st.perf_bb16_diff_reload_samples += w;
                        if ((e & EB_OV_5302) != 0u) g_st.perf_5302_samples += w;
                        break;
                    }
                }
            }
        }
    }

    for (uint32_t fi = 0u; fi < u->func_cnt; fi += 1u)
    {
        add_fn_row(u->path, &u->funcs[fi]);
    }

    free(lpos);
    free(live_after);
    free(flags_live_after);
    free(mop_text_off);
    free(mop_len_arr);
    free(mop_len5239_arr);
    free(mop_elim);
    free(mop_fn_idx);
}

static void free_unit(UnitData* u)
{
    free(u->path);
    for (uint32_t i = 0u; i < u->func_cnt; i += 1u)
    {
        free(u->funcs[i].name);
        free(u->funcs[i].locs);
        free(u->funcs[i].cap5300_slots);
        free(u->funcs[i].all5300_slots);
        free(u->funcs[i].at_slots);
    }
    free(u->funcs);
    for (uint32_t i = 0u; i < u->flush_cnt; i += 1u)
    {
        free(u->flushes[i].mops);
    }
    free(u->flushes);
    free(u->czs);
    free(u->ims);
    free(u->rrs);
    memset(u, 0, sizeof(*u));
}

static double pct(uint64_t a, uint64_t b)
{
    return b ? (100.0 * (double)a / (double)b) : 0.0;
}

static void write_reports(const char* corpus, const char* out_dir)
{
    char pbuf[512];
    snprintf(pbuf, sizeof(pbuf), "%s/%s_summary.txt", out_dir, corpus);
    FILE* f = fopen(pbuf, "w");
    if (!f) { perror("fopen summary"); exit(1); }

    const uint64_t tm = g_st.total_mops;
    const uint64_t em = g_st.emitted_mops;
    const uint64_t tb = g_st.text_bytes;
    const uint64_t tb5 = g_st.text_bytes_5239;

    fprintf(f, "=== CORPUS: %s ===\n", corpus);
    fprintf(f, "units=%" PRIu64 " funcs=%" PRIu64 " flushes=%" PRIu64 " total_mops=%" PRIu64 " emitted_mops=%" PRIu64 " labels=%" PRIu64 " nops=%" PRIu64 " raw_mops=%" PRIu64 "\n",
            g_st.units, g_st.funcs, g_st.flushes, tm, em, g_st.label_mops, g_st.nop_mops, g_st.raw_mops);
    fprintf(f, "text_bytes=%" PRIu64 " text_bytes_post5239=%" PRIu64 " (%.2f%% saved by #5239) raw_reloc_bytes=%" PRIu64 "\n",
            tb, tb5, pct(tb - tb5, tb), g_st.raw_reloc_bytes);
    fprintf(f, "static_loop_mops=%" PRIu64 " (%.2f%%) static_loop_bytes=%" PRIu64 " (%.2f%%)\n\n",
            g_st.loop_mops, pct(g_st.loop_mops, tm), g_st.loop_bytes, pct(g_st.loop_bytes, tb));

    fprintf(f, "--- PART A (#5321): RULE 1 (STORE_DISP [rbp-k] -> LOAD_DISP [rbp-k]) ---\n");
    const char* const dnames[6] = { "dist=1", "dist=2", "dist=3", "dist>3_BB16_LRU", "dist>3_BB16_DM", "dist>3_BB_UNLIM" };
    for (int d = 0; d < 6; d += 1)
    {
        fprintf(f, "  %-16s: same_elide=%8" PRIu64 " (%5.2f%%m, resid_cap=%7" PRIu64 ", resid_all=%7" PRIu64 ", %7" PRIu64 " B / %7" PRIu64 " B5239) | diff_reg=%8" PRIu64 " (%5.2f%%m, resid_cap=%7" PRIu64 ", chain_elide=%7" PRIu64 " [resid=%7" PRIu64 "], %7" PRIu64 " B / %7" PRIu64 " B5239)\n",
                dnames[d],
                g_st.r1_same_dist[d], pct(g_st.r1_same_dist[d], tm), g_st.r1_same_resid_cap[d], g_st.r1_same_resid_all[d],
                g_st.r1_bytes_same_stock[d], g_st.r1_bytes_same_5239[d],
                g_st.r1_diff_dist[d], pct(g_st.r1_diff_dist[d], tm), g_st.r1_diff_resid_cap[d],
                g_st.r1_chain_dist[d], g_st.r1_chain_resid_cap[d],
                g_st.r1_bytes_diff_stock[d], g_st.r1_bytes_diff_5239[d]);
    }
    fprintf(f, "  alias_oracle_extra_hits=%" PRIu64 " (%.3f%%m) | bonus_load_to_load_bb16=%" PRIu64 " (same_reg=%" PRIu64 ")\n\n",
            g_st.r1_alias_oracle_extra, pct(g_st.r1_alias_oracle_extra, tm),
            g_st.r1_load_to_load_bb16, g_st.r1_load_to_load_same_bb16);

    fprintf(f, "--- PART A (#5321): RULES 2, 3, 4 ---\n");
    fprintf(f, "  Rule 2 self_mov64=%7" PRIu64 " (%.3f%%m) | self_mov32_zext=%7" PRIu64 " (redundant_after_32b=%7" PRIu64 ")\n",
            g_st.r2_selfmov64, pct(g_st.r2_selfmov64, tm), g_st.r2_selfmov32_total, g_st.r2_selfmov32_redundant);
    fprintf(f, "  Rule 3a fwd_copy_prop: win4=%7" PRIu64 " (%.2f%%m), bb=%7" PRIu64 " (%.2f%%m), unproven_liveout=%7" PRIu64 "\n",
            g_st.r3_fwd_win4, pct(g_st.r3_fwd_win4, tm), g_st.r3_fwd_bb, pct(g_st.r3_fwd_bb, tm), g_st.r3_fwd_unproven);
    fprintf(f, "  Rule 3b bwd_retarget:  win4=%7" PRIu64 " (%.2f%%m), bb=%7" PRIu64 " (%.2f%%m), unproven_liveout=%7" PRIu64 "\n",
            g_st.r3_bwd_win4, pct(g_st.r3_bwd_win4, tm), g_st.r3_bwd_bb, pct(g_st.r3_bwd_bb, tm), g_st.r3_bwd_unproven);
    fprintf(f, "  Rule 3c mov+add->lea:  win4=%7" PRIu64 " (%.3f%%m)\n", g_st.r3_lea_fuse, pct(g_st.r3_lea_fuse, tm));
    fprintf(f, "  Rule 4 dead_store_rbp: dist1=%7" PRIu64 ", dist2..3=%7" PRIu64 ", bb_gt3=%7" PRIu64 " (from_zero_init=%7" PRIu64 ", resid_cap_win4=%7" PRIu64 ", resid_cap_bb=%7" PRIu64 ", resid_all_bb=%7" PRIu64 ")\n\n",
            g_st.r4_dist1, g_st.r4_dist23, g_st.r4_bb_gt3, g_st.r4_from_zero_init,
            g_st.r4_resid_cap_win4, g_st.r4_resid_cap_bb, g_st.r4_resid_all_bb);

    fprintf(f, "--- PART A (#5321): RULE 5 OVERLAPS (#5239 / #5300 / #5302) ---\n");
    fprintf(f, "  #5239: mov_zero=%" PRIu64 " mov_b8=%" PRIu64 " cmp_zero=%" PRIu64 " disp0=%" PRIu64 " disp8=%" PRIu64 " imm8=%" PRIu64 " bare_rex=%" PRIu64 " rel8_jcc=%" PRIu64 " rel8_jmp=%" PRIu64 "\n",
            g_st.ov5239_mov_zero, g_st.ov5239_mov_b8, g_st.ov5239_cmp_zero, g_st.ov5239_disp0,
            g_st.ov5239_disp8, g_st.ov5239_imm8, g_st.ov5239_bare_rex, g_st.ov5239_rel8_jcc, g_st.ov5239_rel8_jmp);
    fprintf(f, "  #5300: scalar_locals=%" PRIu64 " promoted_stock=%" PRIu64 " nested_cand=%" PRIu64 " for_paren=%" PRIu64 " free_at_decl=%" PRIu64 " end_cap=%" PRIu64 " cap_slot_mops=%" PRIu64 " (%.2f%%m) all_slot_mops=%" PRIu64 " (%.2f%%m)\n",
            g_st.ov5300_scalar_locals, g_st.ov5300_promoted_stock, g_st.ov5300_nested_cand, g_st.ov5300_for_paren,
            g_st.ov5300_free_at_decl, g_st.ov5300_end_cap,
            g_st.ov5300_cap_slot_mops, pct(g_st.ov5300_cap_slot_mops, tm),
            g_st.ov5300_all_slot_mops, pct(g_st.ov5300_all_slot_mops, tm));
    fprintf(f, "  #5302: unused_all=%" PRIu64 " unused_buf=%" PRIu64 " dead_mops_buf=%" PRIu64 " (%.2f%%m) dead_B=%" PRIu64 " (%.2f%%B) post5300_dead_mops=%" PRIu64 "\n\n",
            g_st.ov5302_unused_slots_all, g_st.ov5302_unused_slots_buf, g_st.ov5302_dead_mops_buf,
            pct(g_st.ov5302_dead_mops_buf, tm), g_st.ov5302_dead_bytes_stock, pct(g_st.ov5302_dead_bytes_stock, tb),
            g_st.ov5302_post5300_dead_mops);

    fprintf(f, "--- PART A (#5321): DISJOINT UNION (ZERO DOUBLE-COUNTING) ---\n");
    fprintf(f, "  [Win4 direct]       gross=%7" PRIu64 " (%.2f%%m, %.2f%%B) | resid_cap=%7" PRIu64 " (%.2f%%m, %.2f%%B, %.2f%%B5239) | resid_all=%7" PRIu64 " (%.2f%%m)\n",
            g_st.u_win4_gross_mops, pct(g_st.u_win4_gross_mops, tm), pct(g_st.u_win4_gross_bytes_stock, tb),
            g_st.u_win4_resid_cap_mops, pct(g_st.u_win4_resid_cap_mops, tm), pct(g_st.u_win4_resid_cap_bytes_stock, tb), pct(g_st.u_win4_resid_cap_bytes_5239, tb5),
            g_st.u_win4_resid_all_mops, pct(g_st.u_win4_resid_all_mops, tm));
    fprintf(f, "  [Win4 + chained]    resid_cap=%7" PRIu64 " (%.2f%%m)\n",
            g_st.u_win4_chain_resid_cap_mops, pct(g_st.u_win4_chain_resid_cap_mops, tm));
    fprintf(f, "  [BB16 direct]       gross=%7" PRIu64 " (%.2f%%m, %.2f%%B) | resid_cap=%7" PRIu64 " (%.2f%%m, %.2f%%B, %.2f%%B5239) | resid_all=%7" PRIu64 " (%.2f%%m)\n",
            g_st.u_bb16_gross_mops, pct(g_st.u_bb16_gross_mops, tm), pct(g_st.u_bb16_gross_bytes_stock, tb),
            g_st.u_bb16_resid_cap_mops, pct(g_st.u_bb16_resid_cap_mops, tm), pct(g_st.u_bb16_resid_cap_bytes_stock, tb), pct(g_st.u_bb16_resid_cap_bytes_5239, tb5),
            g_st.u_bb16_resid_all_mops, pct(g_st.u_bb16_resid_all_mops, tm));
    fprintf(f, "  [BB16 + chained]    gross=%7" PRIu64 " (%.2f%%m) | resid_cap=%7" PRIu64 " (%.2f%%m, %.2f%%B, %.2f%%B5239) | resid_all=%7" PRIu64 " (%.2f%%m)\n",
            g_st.u_bb16_chain_gross_mops, pct(g_st.u_bb16_chain_gross_mops, tm),
            g_st.u_bb16_chain_resid_cap_mops, pct(g_st.u_bb16_chain_resid_cap_mops, tm),
            pct(g_st.u_bb16_chain_resid_cap_bytes_stock, tb), pct(g_st.u_bb16_chain_resid_cap_bytes_5239, tb5),
            g_st.u_bb16_chain_resid_all_mops, pct(g_st.u_bb16_chain_resid_all_mops, tm));
    fprintf(f, "  [BB16 opt ceiling]  resid_cap=%7" PRIu64 " (%.2f%%m) [counts ALL diff-reg reloads as 1 mop]\n",
            g_st.u_bb16_opt_resid_cap_mops, pct(g_st.u_bb16_opt_resid_cap_mops, tm));
    fprintf(f, "  [Static loops]      win4_resid=%.2f%% | bb16_direct_resid=%.2f%% | bb16_chain_resid=%.2f%% | bb16_opt_resid=%.2f%%\n",
            pct(g_st.loop_win4_resid_cap_mops, g_st.loop_mops),
            pct(g_st.loop_bb16_resid_cap_mops, g_st.loop_mops),
            pct(g_st.loop_bb16_chain_resid_cap_mops, g_st.loop_mops),
            pct(g_st.loop_bb16_opt_resid_cap_mops, g_st.loop_mops));
    if (g_st.perf_matched_samples > 0u)
    {
        fprintf(f, "  [Dynamic perf IPs]  matched_samples=%" PRIu64 " | win4_resid=%.2f%% | bb16_direct_resid=%.2f%% | bb16_chain_resid=%.2f%% | bb16_diff_reload=%.2f%% | #5302=%.2f%%\n",
                g_st.perf_matched_samples,
                pct(g_st.perf_win4_resid_cap_samples, g_st.perf_matched_samples),
                pct(g_st.perf_bb16_resid_cap_samples, g_st.perf_matched_samples),
                pct(g_st.perf_bb16_chain_resid_cap_samples, g_st.perf_matched_samples),
                pct(g_st.perf_bb16_diff_reload_samples, g_st.perf_matched_samples),
                pct(g_st.perf_5302_samples, g_st.perf_matched_samples));
    }

    fprintf(f, "\n--- PART B (#5287): STRUCT COPIES & LOCAL ZERO-INIT HISTOGRAM (POST-#5356) ---\n");
    uint64_t c16_cnt = 0, c16_m = 0, c16_b = 0, c16_b5 = 0, c16_ai = 0, c16_am = 0, c16_ab = 0, c16_ad32 = 0, c16_sm = 0, c16_sb = 0, c16_sb5 = 0;
    uint64_t z16_cnt = 0, z16_m = 0, z16_b = 0, z16_b5 = 0, z16_ai = 0, z16_am = 0, z16_ab = 0, z16_ad32 = 0, z16_sm = 0, z16_sb = 0, z16_sb5 = 0;
    fprintf(f, "  [STRUCT COPIES]\n");
    for (uint32_t b = 0u; b < CZ_BUCKETS; b += 1u)
    {
        const CzBucketStats* s = &g_st.copy_hist[b];
        fprintf(f, "    %-8s: cnt=%6" PRIu64 " mops=%7" PRIu64 " (%5.2f%%) B=%8" PRIu64 " (%5.2f%%) | AVX(ins=%6" PRIu64 " m8b=%7" PRIu64 " B=%8" PRIu64 " d32=%6" PRIu64 ") | SSE(m=%6" PRIu64 " B=%8" PRIu64 ")\n",
                cz_bucket_names[b], s->count, s->mops_today, pct(s->mops_today, tm), s->bytes_today, pct(s->bytes_today, tb),
                s->avx_insns, s->avx_mops_8b, s->avx_bytes, s->avx_disp32_ops, s->sse_mops, s->sse_bytes_stock);
        if (b >= 1u && b <= 12u)
        {
            c16_cnt += s->count; c16_m += s->mops_today; c16_b += s->bytes_today; c16_b5 += s->bytes_today_5239;
            c16_ai += s->avx_insns; c16_am += s->avx_mops_8b; c16_ab += s->avx_bytes; c16_ad32 += s->avx_disp32_ops;
            c16_sm += s->sse_mops; c16_sb += s->sse_bytes_stock; c16_sb5 += s->sse_bytes_5239;
        }
    }
    fprintf(f, "  [LOCAL ZERO-INITS (decl=%" PRIu64 ", clit=%" PRIu64 ")]\n", g_st.zero_decl_cnt, g_st.zero_clit_cnt);
    for (uint32_t b = 0u; b < CZ_BUCKETS; b += 1u)
    {
        const CzBucketStats* s = &g_st.zero_hist[b];
        fprintf(f, "    %-8s: cnt=%6" PRIu64 " mops=%7" PRIu64 " (%5.2f%%) B=%8" PRIu64 " (%5.2f%%) | AVX(ins=%6" PRIu64 " m8b=%7" PRIu64 " B=%8" PRIu64 " d32=%6" PRIu64 ") | SSE(m=%6" PRIu64 " B=%8" PRIu64 ")\n",
                cz_bucket_names[b], s->count, s->mops_today, pct(s->mops_today, tm), s->bytes_today, pct(s->bytes_today, tb),
                s->avx_insns, s->avx_mops_8b, s->avx_bytes, s->avx_disp32_ops, s->sse_mops, s->sse_bytes_stock);
        if (b >= 1u && b <= 12u)
        {
            z16_cnt += s->count; z16_m += s->mops_today; z16_b += s->bytes_today; z16_b5 += s->bytes_today_5239;
            z16_ai += s->avx_insns; z16_am += s->avx_mops_8b; z16_ab += s->avx_bytes; z16_ad32 += s->avx_disp32_ops;
            z16_sm += s->sse_mops; z16_sb += s->sse_bytes_stock; z16_sb5 += s->sse_bytes_5239;
        }
    }
    const uint64_t t16_cnt = c16_cnt + z16_cnt;
    const uint64_t t16_m = c16_m + z16_m;
    const uint64_t t16_b = c16_b + z16_b;
    const uint64_t t16_ai = c16_ai + z16_ai;
    const uint64_t t16_am = c16_am + z16_am;
    const uint64_t t16_ab = c16_ab + z16_ab;
    const uint64_t t16_sm = c16_sm + z16_sm;
    const uint64_t t16_sb = c16_sb + z16_sb;
    fprintf(f, "  [TOTAL 16..511B COMBINED]\n");
    fprintf(f, "    cnt=%" PRIu64 " (copy=%" PRIu64 ", zero=%" PRIu64 ") | today: %" PRIu64 " mops (%.2f%%m), %" PRIu64 " B (%.2f%%B, %.2f%%B5239)\n",
            t16_cnt, c16_cnt, z16_cnt, t16_m, pct(t16_m, tm), t16_b, pct(t16_b, tb), pct(c16_b5 + z16_b5, tb5));
    fprintf(f, "    AVX-512: ideal_insns=%" PRIu64 " (delta %+.2f%%m), 8B_lane_mops=%" PRIu64 " (delta %+.2f%%m), bytes=%" PRIu64 " (delta %+.2f%%B), disp32_overflow_ops=%" PRIu64 "\n",
            t16_ai, 100.0 * ((double)t16_ai - (double)t16_m) / (double)(tm ? tm : 1u),
            t16_am, 100.0 * ((double)t16_am - (double)t16_m) / (double)(tm ? tm : 1u),
            t16_ab, 100.0 * ((double)t16_ab - (double)t16_b) / (double)(tb ? tb : 1u),
            c16_ad32 + z16_ad32);
    fprintf(f, "    SSE2 movups: mops=%" PRIu64 " (delta %+.2f%%m), bytes=%" PRIu64 " (delta %+.2f%%B), bytes5239=%" PRIu64 "\n",
            t16_sm, 100.0 * ((double)t16_sm - (double)t16_m) / (double)(tm ? tm : 1u),
            t16_sb, 100.0 * ((double)t16_sb - (double)t16_b) / (double)(tb ? tb : 1u),
            c16_sb5 + z16_sb5);
    fprintf(f, "  [LDOUBLE+I128 16B SEPARATE]: cnt=%" PRIu64 " mops=%" PRIu64 " B=%" PRIu64 "\n",
            g_st.ld128_hist.count, g_st.ld128_hist.mops_today, g_st.ld128_hist.bytes_today);
    fprintf(f, "  [COPY SUBSITES]: va_copy=%" PRIu64 " va_arg=%" PRIu64 " vec_slot=%" PRIu64 " vec_arg=%" PRIu64 " call_stk=%" PRIu64 " call_arg=%" PRIu64 " assign=%" PRIu64 " init_mem=%" PRIu64 " decl_loop=%" PRIu64 " local_st=%" PRIu64 " sret=%" PRIu64 "\n",
            g_st.copy_by_subsite[1], g_st.copy_by_subsite[2], g_st.copy_by_subsite[3], g_st.copy_by_subsite[4],
            g_st.copy_by_subsite[5], g_st.copy_by_subsite[6], g_st.copy_by_subsite[7], g_st.copy_by_subsite[8],
            g_st.copy_by_subsite[9], g_st.copy_by_subsite[10], g_st.copy_by_subsite[11]);
    fprintf(f, "  [COPY PATHS]: scalar<=8=%" PRIu64 " inline12..32=%" PRIu64 " rep_movsb=%" PRIu64 " inline_fast_8_16=%" PRIu64 "\n",
            g_st.copy_by_path[0], g_st.copy_by_path[1], g_st.copy_by_path[2], g_st.copy_by_path[3]);
    fprintf(f, "  [COPY EXACT SIZES >0]:");
    for (uint32_t sz = 1u; sz <= 512u; sz += 1u)
    {
        if (g_st.copy_exact_sz[sz] != 0u)
        {
            if (sz == 512u) fprintf(f, " >=512B:%" PRIu64, g_st.copy_exact_sz[sz]);
            else fprintf(f, " %uB:%" PRIu64, sz, g_st.copy_exact_sz[sz]);
        }
    }
    fprintf(f, "\n  [ZERO EXACT SIZES >0]:");
    for (uint32_t sz = 1u; sz <= 512u; sz += 1u)
    {
        if (g_st.zero_exact_sz[sz] != 0u)
        {
            if (sz == 512u) fprintf(f, " >=512B:%" PRIu64, g_st.zero_exact_sz[sz]);
            else fprintf(f, " %uB:%" PRIu64, sz, g_st.zero_exact_sz[sz]);
        }
    }
    fprintf(f, "\n");
    fclose(f);

    // Write machine-readable TSV row for Part A (#5321)
    snprintf(pbuf, sizeof(pbuf), "%s/%s_5321.tsv", out_dir, corpus);
    f = fopen(pbuf, "w");
    fprintf(f, "corpus\tunits\tfuncs\ttotal_mops\temitted_mops\ttext_bytes\ttext_bytes_5239\t"
               "r1_d1_same\tr1_d2_same\tr1_d3_same\tr1_gt3_bb16_same\tr1_gt3_dm16_same\tr1_gt3_unl_same\t"
               "r1_d1_diff\tr1_d2_diff\tr1_d3_diff\tr1_gt3_bb16_diff\tr1_chain_bb16\t"
               "r2_selfmov64\tr2_selfmov32_tot\tr2_selfmov32_red\t"
               "r3_fwd_win4\tr3_fwd_bb\tr3_bwd_win4\tr3_bwd_bb\tr3_lea\t"
               "r4_d1\tr4_d23\tr4_gt3\tr4_from_zero\t"
               "ov5239_mov0\tov5239_cmp0\tov5239_disp0\tov5239_disp8\tov5239_imm8\tov5239_rel8\t"
               "ov5300_end_cap\tov5300_cap_mops\tov5302_dead_mops\t"
               "u_win4_gross\tu_win4_resid_cap\tu_win4_resid_all\t"
               "u_bb16_gross\tu_bb16_resid_cap\tu_bb16_resid_all\t"
               "u_bb16_chain_gross\tu_bb16_chain_resid_cap\tu_bb16_opt_resid_cap\t"
               "u_win4_resid_bytes\tu_win4_resid_bytes5239\tu_bb16_resid_bytes\tu_bb16_resid_bytes5239\t"
               "loop_mops\tloop_win4_resid\tloop_bb16_resid\tloop_bb16_chain_resid\n");
    fprintf(f, "%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
            corpus, g_st.units, g_st.funcs, tm, em, tb, tb5,
            g_st.r1_same_dist[0], g_st.r1_same_dist[1], g_st.r1_same_dist[2],
            g_st.r1_same_dist[3], g_st.r1_same_dist[4], g_st.r1_same_dist[5],
            g_st.r1_diff_dist[0], g_st.r1_diff_dist[1], g_st.r1_diff_dist[2], g_st.r1_diff_dist[3],
            g_st.r1_chain_dist[0] + g_st.r1_chain_dist[1] + g_st.r1_chain_dist[2] + g_st.r1_chain_dist[3],
            g_st.r2_selfmov64, g_st.r2_selfmov32_total, g_st.r2_selfmov32_redundant,
            g_st.r3_fwd_win4, g_st.r3_fwd_bb, g_st.r3_bwd_win4, g_st.r3_bwd_bb, g_st.r3_lea_fuse,
            g_st.r4_dist1, g_st.r4_dist23, g_st.r4_bb_gt3, g_st.r4_from_zero_init,
            g_st.ov5239_mov_zero, g_st.ov5239_cmp_zero, g_st.ov5239_disp0, g_st.ov5239_disp8, g_st.ov5239_imm8,
            g_st.ov5239_rel8_jcc + g_st.ov5239_rel8_jmp,
            g_st.ov5300_end_cap, g_st.ov5300_cap_slot_mops, g_st.ov5302_dead_mops_buf,
            g_st.u_win4_gross_mops, g_st.u_win4_resid_cap_mops, g_st.u_win4_resid_all_mops,
            g_st.u_bb16_gross_mops, g_st.u_bb16_resid_cap_mops, g_st.u_bb16_resid_all_mops,
            g_st.u_bb16_chain_gross_mops, g_st.u_bb16_chain_resid_cap_mops, g_st.u_bb16_opt_resid_cap_mops,
            g_st.u_win4_resid_cap_bytes_stock, g_st.u_win4_resid_cap_bytes_5239,
            g_st.u_bb16_resid_cap_bytes_stock, g_st.u_bb16_resid_cap_bytes_5239,
            g_st.loop_mops, g_st.loop_win4_resid_cap_mops, g_st.loop_bb16_resid_cap_mops, g_st.loop_bb16_chain_resid_cap_mops);
    fclose(f);

    // Write Part B (#5287) histogram TSV
    snprintf(pbuf, sizeof(pbuf), "%s/%s_5287_hist.tsv", out_dir, corpus);
    f = fopen(pbuf, "w");
    fprintf(f, "corpus\tkind\tbucket\tcount\tmops_today\tbytes_today\tbytes_today_5239\tavx_insns\tavx_mops_8b\tavx_bytes\tavx_disp32_ops\tsse_mops\tsse_bytes_stock\tsse_bytes_5239\n");
    for (uint32_t b = 0u; b < CZ_BUCKETS; b += 1u)
    {
        const CzBucketStats* s = &g_st.copy_hist[b];
        fprintf(f, "%s\tcopy\t%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
                corpus, cz_bucket_names[b], s->count, s->mops_today, s->bytes_today, s->bytes_today_5239,
                s->avx_insns, s->avx_mops_8b, s->avx_bytes, s->avx_disp32_ops, s->sse_mops, s->sse_bytes_stock, s->sse_bytes_5239);
    }
    for (uint32_t b = 0u; b < CZ_BUCKETS; b += 1u)
    {
        const CzBucketStats* s = &g_st.zero_hist[b];
        fprintf(f, "%s\tzero\t%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
                corpus, cz_bucket_names[b], s->count, s->mops_today, s->bytes_today, s->bytes_today_5239,
                s->avx_insns, s->avx_mops_8b, s->avx_bytes, s->avx_disp32_ops, s->sse_mops, s->sse_bytes_stock, s->sse_bytes_5239);
    }
    fclose(f);

    // Write top-60 functions TSV (sorted by mop count)
    qsort(g_fn_rows, g_fn_row_cnt, sizeof(*g_fn_rows), cmp_fn_row_mops);
    snprintf(pbuf, sizeof(pbuf), "%s/%s_top_funcs.tsv", out_dir, corpus);
    f = fopen(pbuf, "w");
    fprintf(f, "unit\tfunc\ttext_bytes\tmops_total\tloop_mops\twin4_resid_cap\tbb16_resid_cap\tbb16_chain_resid_cap\tloop_bb16_resid_cap\tloop_bb16_chain_resid_cap\treload_hits_bb16\tcz_mops_16_511\tcz_bytes_16_511\n");
    const uint32_t lim = g_fn_row_cnt < 80u ? g_fn_row_cnt : 80u;
    for (uint32_t i = 0u; i < lim; i += 1u)
    {
        const FuncSummaryRow* r = &g_fn_rows[i];
        fprintf(f, "%s\t%s\t%u\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
                r->unit, r->name, r->text_bytes, r->mops_total, r->loop_mops,
                r->elim_win4_resid_cap, r->elim_bb16_resid_cap, r->elim_bb16_chain_resid_cap,
                r->loop_elim_bb16_resid_cap, r->loop_elim_bb16_chain_resid_cap,
                r->reload_hits_bb16, r->cz_mops_16_511, r->cz_bytes_16_511);
    }
    fclose(f);

    // Also print concise summary to stdout
    printf("ANALYZED %-10s | units=%4" PRIu64 " funcs=%5" PRIu64 " mops=%9" PRIu64 " text=%8" PRIu64 "B | "
           "#5321 win4_resid=%5.2f%% bb16_resid=%5.2f%% bb16_chain=%5.2f%% (loop=%5.2f%%) | "
           "#5287 16-511B: %5.2f%%m %5.2f%%B (AVX_B=%+.2f%%, SSE_B=%+.2f%%)\n",
           corpus, g_st.units, g_st.funcs, tm, tb,
           pct(g_st.u_win4_resid_cap_mops, tm), pct(g_st.u_bb16_resid_cap_mops, tm),
           pct(g_st.u_bb16_chain_resid_cap_mops, tm), pct(g_st.loop_bb16_chain_resid_cap_mops, g_st.loop_mops),
           pct(t16_m, tm), pct(t16_b, tb),
           100.0 * ((double)t16_ab - (double)t16_b) / (double)(tb ? tb : 1u),
           100.0 * ((double)t16_sb - (double)t16_b) / (double)(tb ? tb : 1u));
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: %s <corpus> <dump.wfm> <out_dir> [--perf-ips <perf_ips.tsv>]\n", argv[0]);
        return 2;
    }
    const char* corpus = argv[1];
    const char* dump_path = argv[2];
    const char* out_dir = argv[3];
    for (int i = 4; i + 1 < argc; i += 2)
    {
        if (strcmp(argv[i], "--perf-ips") == 0)
        {
            load_perf_ips(argv[i + 1]);
        }
    }

    FILE* fp = fopen(dump_path, "rb");
    if (!fp)
    {
        fprintf(stderr, "error: cannot open %s: %s\n", dump_path, strerror(errno));
        return 1;
    }
    WfcFileHdr fh;
    if (fread(&fh, sizeof(fh), 1u, fp) != 1u || fh.magic != WFC_MAGIC || fh.version != WFC_VERSION)
    {
        fprintf(stderr, "error: bad WFC1 header in %s\n", dump_path);
        fclose(fp);
        return 1;
    }

    UnitData unit = { 0 };
    bool in_unit = false;
    uint32_t cur_epoch = 0u;
    WfcRecHdr rh;
    while (fread(&rh, sizeof(rh), 1u, fp) == 1u)
    {
        switch (rh.type)
        {
            case WFC_REC_UNIT_BEGIN:
            {
                if (in_unit) { fprintf(stderr, "error: nested UNIT_BEGIN\n"); return 1; }
                WfcUnitBegin r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                memset(&unit, 0, sizeof(unit));
                unit.unit_id = r.unit_id;
                unit.path = malloc((size_t)r.path_len + 1u);
                if (r.path_len && fread(unit.path, 1u, r.path_len, fp) != r.path_len) return 1;
                unit.path[r.path_len] = '\0';
                cur_epoch = 0u;
                in_unit = true;
                break;
            }
            case WFC_REC_UNIT_END:
            {
                WfcUnitEnd r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                unit.failed = r.failed;
                unit.text_used = r.text_used;
                unit.total_mops = r.total_mops;
                unit.tile_epoch_cnt = cur_epoch + 1u;
                if (unit.failed != 0u)
                {
                    fprintf(stderr, "error: unit %s failed during compile\n", unit.path);
                    return 1;
                }
                analyze_unit(&unit);
                free_unit(&unit);
                in_unit = false;
                break;
            }
            case WFC_REC_FUNC_BEGIN:
            {
                WfcFuncBegin r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                if (unit.func_cnt == unit.func_cap)
                {
                    unit.func_cap = unit.func_cap ? unit.func_cap * 2u : 256u;
                    unit.funcs = realloc(unit.funcs, unit.func_cap * sizeof(*unit.funcs));
                }
                FuncInfo* fn = &unit.funcs[unit.func_cnt++];
                memset(fn, 0, sizeof(*fn));
                fn->fn_uid = r.fn_uid;
                fn->fn_start_lbl = r.fn_start_lbl;
                fn->epilogue_label = r.epilogue_label;
                fn->used_callee = r.used_callee;
                fn->param_next_callee = r.param_next_callee;
                fn->mop_start = r.mop_start_global;
                fn->name = malloc((size_t)r.name_len + 1u);
                if (r.name_len && fread(fn->name, 1u, r.name_len, fp) != r.name_len) return 1;
                fn->name[r.name_len] = '\0';
                break;
            }
            case WFC_REC_FUNC_END:
            {
                WfcFuncEnd r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                if (unit.func_cnt == 0u || unit.funcs[unit.func_cnt - 1u].fn_uid != r.fn_uid)
                {
                    fprintf(stderr, "error: FUNC_END mismatch uid=%u\n", r.fn_uid);
                    return 1;
                }
                FuncInfo* fn = &unit.funcs[unit.func_cnt - 1u];
                fn->fn_end_lbl = r.fn_end_lbl;
                fn->ep_used_callee = r.ep_used_callee;
                fn->fn_next_callee = r.fn_next_callee;
                fn->prolog_buffered = r.prolog_buffered;
                fn->total_below_rbp = r.total_below_rbp;
                fn->epilog_mop = r.epilog_mop_global;
                fn->mop_end = r.mop_end_global;
                break;
            }
            case WFC_REC_LOCAL_SLOT:
            {
                WfcLocalSlot r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                if (unit.func_cnt > 0u && unit.funcs[unit.func_cnt - 1u].fn_uid == r.fn_uid)
                {
                    FuncInfo* fn = &unit.funcs[unit.func_cnt - 1u];
                    if (fn->loc_cnt == fn->loc_cap)
                    {
                        fn->loc_cap = fn->loc_cap ? fn->loc_cap * 2u : 16u;
                        fn->locs = realloc(fn->locs, fn->loc_cap * sizeof(*fn->locs));
                    }
                    fn->locs[fn->loc_cnt++] = r;
                }
                break;
            }
            case WFC_REC_FLUSH:
            {
                WfcFlush r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                if (unit.flush_cnt == unit.flush_cap)
                {
                    unit.flush_cap = unit.flush_cap ? unit.flush_cap * 2u : 64u;
                    unit.flushes = realloc(unit.flushes, unit.flush_cap * sizeof(*unit.flushes));
                }
                FlushInfo* fl = &unit.flushes[unit.flush_cnt++];
                fl->flush_id = r.flush_id;
                fl->mop_count = r.mop_count;
                fl->text_start = r.text_start;
                fl->tile_epoch = cur_epoch;
                fl->global_mop_base = r.global_mop_base;
                fl->mops = malloc((size_t)r.mop_count * sizeof(uint64_t));
                if (fread(fl->mops, sizeof(uint64_t), r.mop_count, fp) != r.mop_count) return 1;
                break;
            }
            case WFC_REC_COPY_ZERO:
            {
                WfcCopyZero r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                if (unit.cz_cnt == unit.cz_cap)
                {
                    unit.cz_cap = unit.cz_cap ? unit.cz_cap * 2u : 64u;
                    unit.czs = realloc(unit.czs, unit.cz_cap * sizeof(*unit.czs));
                }
                unit.czs[unit.cz_cnt++] = r;
                break;
            }
            case WFC_REC_INIT_MEM_SPAN:
            {
                WfcInitMemSpan r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                if (unit.im_cnt == unit.im_cap)
                {
                    unit.im_cap = unit.im_cap ? unit.im_cap * 2u : 64u;
                    unit.ims = realloc(unit.ims, unit.im_cap * sizeof(*unit.ims));
                }
                unit.ims[unit.im_cnt++] = r;
                break;
            }
            case WFC_REC_RAW_RELOC:
            {
                WfcRawReloc r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                if (unit.rr_cnt == unit.rr_cap)
                {
                    unit.rr_cap = unit.rr_cap ? unit.rr_cap * 2u : 16u;
                    unit.rrs = realloc(unit.rrs, unit.rr_cap * sizeof(*unit.rrs));
                }
                unit.rrs[unit.rr_cnt++] = r;
                break;
            }
            case WFC_REC_TILE_PATCH:
            {
                WfcTilePatch r;
                if (fread(&r, sizeof(r), 1u, fp) != 1u) return 1;
                cur_epoch += 1u;
                break;
            }
            default:
                fprintf(stderr, "error: unknown record type %u (len %u)\n", rh.type, rh.payload_bytes);
                return 1;
        }
    }
    fclose(fp);
    write_reports(corpus, out_dir);
    free(g_fn_rows);
    free(g_perf_ips);
    return 0;
}
