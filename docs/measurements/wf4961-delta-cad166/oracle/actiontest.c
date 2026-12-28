// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See Buster's licensing terms.
#include <stdio.h>
#include <stdint.h>
#include <immintrin.h>
#include <buster/compiler/engine.h>

// Pre-baked 32-bit operator table for shunting-yard (4 cache lines vs 8):
//   bits [19:16] = prec, bit [15] = right_assoc, bits [14:9] = tok, bits [3:0] = fast_idx.
//   Since pushed otop clears bit 15 and always has bits [14:0] != 0, thresh = push_op & 0xffff8000u!
#define BUSTER_WF_OP_FIDX(tok) \
    (((tok) >= WF_TOK_BITOR && (tok) <= WF_TOK_STAR) ? (uint32_t)((tok) - WF_TOK_BITOR) : UINT32_C(15))
#define BUSTER_WF_OPL(tok, prec) \
    (((uint32_t)(prec) << 16) | ((uint32_t)(tok) << 9) | BUSTER_WF_OP_FIDX(tok))
#define BUSTER_WF_OPR(tok, prec) \
    (((uint32_t)(prec) << 16) | UINT32_C(0x8000) | ((uint32_t)(tok) << 9) | BUSTER_WF_OP_FIDX(tok))

static const uint32_t original[256] __attribute__((aligned(64))) = {
    [WF_TOK_ASSIGN]     = BUSTER_WF_OPR(WF_TOK_ASSIGN, 2u),
    [WF_TOK_ADD_ASSIGN] = BUSTER_WF_OPR(WF_TOK_ADD_ASSIGN, 2u),
    [WF_TOK_SUB_ASSIGN] = BUSTER_WF_OPR(WF_TOK_SUB_ASSIGN, 2u),
    [WF_TOK_MUL_ASSIGN] = BUSTER_WF_OPR(WF_TOK_MUL_ASSIGN, 2u),
    [WF_TOK_DIV_ASSIGN] = BUSTER_WF_OPR(WF_TOK_DIV_ASSIGN, 2u),
    [WF_TOK_MOD_ASSIGN] = BUSTER_WF_OPR(WF_TOK_MOD_ASSIGN, 2u),
    [WF_TOK_AND_ASSIGN] = BUSTER_WF_OPR(WF_TOK_AND_ASSIGN, 2u),
    [WF_TOK_OR_ASSIGN]  = BUSTER_WF_OPR(WF_TOK_OR_ASSIGN, 2u),
    [WF_TOK_XOR_ASSIGN] = BUSTER_WF_OPR(WF_TOK_XOR_ASSIGN, 2u),
    [WF_TOK_SHL_ASSIGN] = BUSTER_WF_OPR(WF_TOK_SHL_ASSIGN, 2u),
    [WF_TOK_SHR_ASSIGN] = BUSTER_WF_OPR(WF_TOK_SHR_ASSIGN, 2u),
    [WF_TOK_LOR]        = (4u << 16) | UINT32_C(0x8000) | ((uint32_t)WF_TOK_LOR << 9) | 0x82u,
    [WF_TOK_LAND]       = (5u << 16) | UINT32_C(0x8000) | ((uint32_t)WF_TOK_LAND << 9) | 0x81u,
    [WF_TOK_QUESTION]   = (3u << 16) | 0x8083u,
    [WF_TOK_COLON]      = 0x100084u,
    [WF_TOK_COMMA]      = 0x110085u,
    [WF_TOK_DOT]        = 0x1f0000u,
    [WF_TOK_ARROW]      = 0x1f0000u,
    [WF_TOK_LBRACKET]   = 0x1f0000u,
    [WF_TOK_LPAREN]     = 0x1f0000u,
    [WF_TOK_INC]        = 0x1f0000u,
    [WF_TOK_DEC]        = 0x1f0000u,
    [WF_TOK_BITOR]      = BUSTER_WF_OPL(WF_TOK_BITOR, 6u),
    [WF_TOK_BITXOR]     = BUSTER_WF_OPL(WF_TOK_BITXOR, 7u),
    [WF_TOK_AMP]        = BUSTER_WF_OPL(WF_TOK_AMP, 8u),
    [WF_TOK_EQ]         = BUSTER_WF_OPL(WF_TOK_EQ, 9u),
    [WF_TOK_NE]         = BUSTER_WF_OPL(WF_TOK_NE, 9u),
    [WF_TOK_LT]         = BUSTER_WF_OPL(WF_TOK_LT, 10u),
    [WF_TOK_LE]         = BUSTER_WF_OPL(WF_TOK_LE, 10u),
    [WF_TOK_GT]         = BUSTER_WF_OPL(WF_TOK_GT, 10u),
    [WF_TOK_GE]         = BUSTER_WF_OPL(WF_TOK_GE, 10u),
    [WF_TOK_SHL]        = BUSTER_WF_OPL(WF_TOK_SHL, 11u),
    [WF_TOK_SHR]        = BUSTER_WF_OPL(WF_TOK_SHR, 11u),
    [WF_TOK_PLUS]       = BUSTER_WF_OPL(WF_TOK_PLUS, 12u),
    [WF_TOK_MINUS]      = BUSTER_WF_OPL(WF_TOK_MINUS, 12u),
    [WF_TOK_STAR]       = BUSTER_WF_OPL(WF_TOK_STAR, 13u),
    [WF_TOK_SLASH]      = BUSTER_WF_OPL(WF_TOK_SLASH, 13u),
    [WF_TOK_PERCENT]    = BUSTER_WF_OPL(WF_TOK_PERCENT, 13u),
};
#undef BUSTER_WF_OP_FIDX
#undef BUSTER_WF_OPL

#undef BUSTER_WF_OPR

// Operator and context in a single word. The depth byte accepts a nested
// delimiter, bit 6 accepts a comma, bit 23 accepts unconditionally. These
// are the same bit positions used by d_osp, so one test decides the key.
//   bits [19:16] = prec, bit [15] = right_assoc, bits [14:9] = tok, bits [3:0] = fast_idx.
//   Since pushed otop clears bit 15 and always has bits [14:0] != 0, thresh = push_op & 0xffff8000u!
#define BUSTER_WF_OP_ALWAYS UINT32_C(0x00800000)
#define BUSTER_WF_OP_VALUE UINT32_C(0x000fffbf)
#define BUSTER_WF_OP_POST (BUSTER_WF_OP_ALWAYS | UINT32_C(0x000f0080))
#define BUSTER_WF_OP_FIDX(tok) \
    (((tok) >= WF_TOK_BITOR && (tok) <= WF_TOK_STAR) ? (uint32_t)((tok) - WF_TOK_BITOR) : UINT32_C(15))
#define BUSTER_WF_OPL(tok, prec) \
    (((uint32_t)(prec) << 16) | ((uint32_t)(tok) << 9) | BUSTER_WF_OP_FIDX(tok))
#define BUSTER_WF_OPR(tok, prec) \
    (((uint32_t)(prec) << 16) | UINT32_C(0x8000) | ((uint32_t)(tok) << 9) | BUSTER_WF_OP_FIDX(tok))

static const uint32_t wf_op_lut32[256] __attribute__((aligned(64))) = {
    [WF_TOK_ASSIGN]     = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_ASSIGN, 2u),
    [WF_TOK_ADD_ASSIGN] = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_ADD_ASSIGN, 2u),
    [WF_TOK_SUB_ASSIGN] = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_SUB_ASSIGN, 2u),
    [WF_TOK_MUL_ASSIGN] = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_MUL_ASSIGN, 2u),
    [WF_TOK_DIV_ASSIGN] = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_DIV_ASSIGN, 2u),
    [WF_TOK_MOD_ASSIGN] = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_MOD_ASSIGN, 2u),
    [WF_TOK_AND_ASSIGN] = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_AND_ASSIGN, 2u),
    [WF_TOK_OR_ASSIGN]  = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_OR_ASSIGN, 2u),
    [WF_TOK_XOR_ASSIGN] = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_XOR_ASSIGN, 2u),
    [WF_TOK_SHL_ASSIGN] = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_SHL_ASSIGN, 2u),
    [WF_TOK_SHR_ASSIGN] = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPR(WF_TOK_SHR_ASSIGN, 2u),
    [WF_TOK_LOR]        = BUSTER_WF_OP_ALWAYS | (4u << 16) | UINT32_C(0x8000) | ((uint32_t)WF_TOK_LOR << 9) | 0x82u,
    [WF_TOK_LAND]       = BUSTER_WF_OP_ALWAYS | (5u << 16) | UINT32_C(0x8000) | ((uint32_t)WF_TOK_LAND << 9) | 0x81u,
    [WF_TOK_QUESTION]   = BUSTER_WF_OP_ALWAYS | (3u << 16) | 0x8083u,
    [WF_TOK_COLON]      = 0xff000084u,
    [WF_TOK_COMMA]      = 0xff0100c5u,
    [WF_TOK_DOT]        = BUSTER_WF_OP_POST,
    [WF_TOK_ARROW]      = BUSTER_WF_OP_POST,
    [WF_TOK_LBRACKET]   = BUSTER_WF_OP_POST,
    [WF_TOK_LPAREN]     = BUSTER_WF_OP_POST,
    [WF_TOK_INC]        = BUSTER_WF_OP_POST,
    [WF_TOK_DEC]        = BUSTER_WF_OP_POST,
    [WF_TOK_BITOR]      = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_BITOR, 6u),
    [WF_TOK_BITXOR]     = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_BITXOR, 7u),
    [WF_TOK_AMP]        = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_AMP, 8u),
    [WF_TOK_EQ]         = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_EQ, 9u),
    [WF_TOK_NE]         = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_NE, 9u),
    [WF_TOK_LT]         = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_LT, 10u),
    [WF_TOK_LE]         = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_LE, 10u),
    [WF_TOK_GT]         = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_GT, 10u),
    [WF_TOK_GE]         = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_GE, 10u),
    [WF_TOK_SHL]        = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_SHL, 11u),
    [WF_TOK_SHR]        = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_SHR, 11u),
    [WF_TOK_PLUS]       = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_PLUS, 12u),
    [WF_TOK_MINUS]      = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_MINUS, 12u),
    [WF_TOK_STAR]       = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_STAR, 13u),
    [WF_TOK_SLASH]      = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_SLASH, 13u),
    [WF_TOK_PERCENT]    = BUSTER_WF_OP_ALWAYS | BUSTER_WF_OPL(WF_TOK_PERCENT, 13u),
};
#undef BUSTER_WF_OP_FIDX
#undef BUSTER_WF_OPL
#undef BUSTER_WF_OPR

int main(void)
{
    unsigned tested = 0u;
    unsigned errors = 0u;
    for (unsigned depth = 0u; depth < 256u; ++depth)
    {
        for (unsigned comma = 0u; comma < 2u; ++comma)
        {
            for (unsigned k = 0u; k < 256u; ++k)
            {
                const uint32_t d = (depth << 24) | (comma << 6);
                const uint32_t high = depth << 24;
                const uint32_t a = original[k];
                uint32_t expect = 0u;
                const int post = a == 0x1f0000u;
                if (post)
                {
                    expect = high | 0xf0000u;
                }
                else if (a && (a < 0x100000u || depth != 0u || ((a & 1u) && comma)))
                {
                    expect = high | (a & 0xfffffu);
                }
                const uint32_t action = wf_op_lut32[k];
                const uint32_t accept = (d & UINT32_C(0xff000040)) | BUSTER_WF_OP_ALWAYS;
                const uint32_t key = (action & BUSTER_WF_OP_VALUE) | high;
                const uint32_t push = (action & accept) != 0u ? key : 0u;
                const int rescan = (push & 0xffffu) == 0x80u;
                const uint32_t normalized = rescan ? (push & ~0x80u) : push;
                const int fixed = k >= WF_TOK_LOR && k <= WF_TOK_PERCENT;
                if (post != (action == BUSTER_WF_OP_POST) || rescan != post ||
                    normalized != expect || (push & 0xffff8000u) != (expect & 0xffff8000u) ||
                    (fixed && (action & BUSTER_WF_OP_VALUE) != a))
                {
                    errors += 1u;
                }
                tested++;
            }
        }
    }
    printf("%u context keys, %u differences\n", tested, errors);
    return errors != 0u;
}
