// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// buster#5695 step 0: census of fold choices at multi-use values in B2's K-Match, offline on WFIRBIN1 dumps.
//
// For every live IR row with 2..4 uses (counted by K-LiveDCE, before K-Match consumes them) it classifies the row as
// a load, address arithmetic (PTRADD, or a SHL by 0..3 used as an index), a compare, or a constant, and prices two
// covers with K-Match's own fold forms:
//   R: the row is its own instruction and every user reads its register (today's choice for loads, PTRADDs, SHL
//      indexes and compares with 2+ uses);
//   F: the row is folded into each user (a memory operand, a base+index*scale+disp address, an imm32, a compare
//      inside jcc/cmov), legal only when every use is a fold form K-Match already knows, under the same legality it
//      applies today (same block, row before user, no live barrier between, operand widths), with the one-use limit
//      lifted.
// Mops are virtual mops (each maps to one physical mop), weighted by 10^min(loop depth, 4) of the row's block, the
// weight of B2's w_mops. Bytes come from an x86-64 length model of the forms involved; the .text denominator is the
// same model over every physical mop and edge mop K-RA emits, with every branch counted short (rel8), which keeps
// the denominator low and the shares high.
//
// Build (from a buster checkout):  clang -std=c17 -O2 -march=native -fno-strict-aliasing -Isrc -Itools/wavefront \
//                                    fold_census.c -o fold_census -lm
// Run:                             fold_census DUMP.wfir [--fn NAME]...
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <buster/compiler/c_wavefront_opt_b2.h>
#include <buster/compiler/c_wavefront_opt_b2_soa.c>
#include <buster/compiler/c_wavefront_opt_b2_verify.c>

enum
{
    FC_K_LOAD = 0,
    FC_K_PTRADD = 1,
    FC_K_SHLIDX = 2,
    FC_K_CMP = 3,
    FC_K_CONST32 = 4,
    FC_K_CONST64 = 5,
    FC_K_FRAMESYM = 6,
    FC_K_COUNT = 7,
};

static const char* const fc_kind_name[FC_K_COUNT] = {
    "load", "ptradd", "shl-index", "compare", "iconst imm32", "iconst imm64", "alloca/symaddr",
};

static const char* const fc_kind_today[FC_K_COUNT] = {
    "own load; users read the register",
    "own LEA; users use [reg]",
    "own SHL; users take the register",
    "own CMP+SETCC; each user TEST+Jcc/CMOV",
    "imm32 in every user that takes one; MOV if any does not",
    "own MOV r64, imm64 (no other cover)",
    "frame/rip address in every memory user; LEA if any other",
};

typedef struct FcAcc FcAcc;
struct FcAcc
{
    uint64_t rows[FC_K_COUNT][5];      // [kind][uses 0..4], uses index 2..4 used
    uint64_t w_rows[FC_K_COUNT];       // weighted rows with 2..4 uses
    uint64_t legal[FC_K_COUNT];        // rows where F is legal
    uint64_t w_legal[FC_K_COUNT];
    uint64_t x_block[FC_K_COUNT];      // rows refused only because a user sits in another block
    uint64_t x_form[FC_K_COUNT];       // rows refused because a use is not a fold form (phi, call arg, other op)
    int64_t mf_mops[FC_K_COUNT];       // mops-first choice: unweighted mop delta vs today
    int64_t mf_wmops[FC_K_COUNT];      // weighted
    int64_t mf_bytes[FC_K_COUNT];      // bytes delta
    int64_t bf_mops[FC_K_COUNT];       // bytes-first choice
    int64_t bf_wmops[FC_K_COUNT];
    int64_t bf_bytes[FC_K_COUNT];
    uint64_t wide_rows;                // rows with more than 4 uses, any kind (context)
    uint64_t pmops;
    uint64_t w_mops;
    uint64_t text_bytes;
    uint64_t funcs;
};

static bool fc_fits_i8(int64_t v)
{
    return v >= -128 && v <= 127;
}

static bool fc_fits_i32(int64_t v)
{
    return v >= INT32_MIN && v <= INT32_MAX;
}

// Bytes after the ModRM byte for a memory operand: SIB and displacement.
static uint32_t fc_addr_bytes(bool rip, bool frame, bool has_idx, int32_t disp)
{
    uint32_t n = 0u;
    if (rip)
    {
        n = 4u;
    }
    else if (frame)
    {
        n = fc_fits_i8(disp) ? 1u : 4u;
    }
    else
    {
        n = has_idx ? 1u : 0u;
        n += disp == 0 ? 0u : (fc_fits_i8(disp) ? 1u : 4u);
    }
    return n;
}

static uint32_t fc_imm_bytes(int64_t v)
{
    return fc_fits_i8(v) ? 1u : 4u;
}

static bool fc_is_xmm(uint8_t r)
{
    return r != BUSTER_WF_B2_REG_NONE && r >= BUSTER_WF_B2_XMM_BASE;
}

static uint32_t fc_rex(const WfOptPhysMop* pm)
{
    uint32_t rex = pm->width == 8u ? 1u : 0u;
    const uint8_t regs[4] = { pm->dst_reg, pm->src0_reg, pm->src1_reg, pm->idx_reg };
    for (uint32_t k = 0u; k < 4u; k += 1u)
    {
        const uint8_t r = regs[k];
        if (r != BUSTER_WF_B2_REG_NONE && ((r >= 8u && r < 16u) || (r >= 24u && r < 32u)))
        {
            rex = 1u;
        }
    }
    return rex;
}

// x86-64 length model of one physical mop (branches short, prologue and epilogue not modeled).
static uint32_t fc_pmop_bytes(const WfOptPhysMop* pm)
{
    const uint32_t rex = fc_rex(pm);
    const bool mem = (pm->flags & BUSTER_WF_PMOP_F_HAS_MEM) != 0u;
    const bool spill = (pm->flags & (BUSTER_WF_PMOP_F_SPILL_STORE | BUSTER_WF_PMOP_F_RELOAD_LOAD |
                                     BUSTER_WF_PMOP_F_FOLDED_SPILL)) != 0u;
    const bool rip = (pm->flags & BUSTER_WF_PMOP_F_MEM_RIP) != 0u;
    const bool frame = (pm->flags & BUSTER_WF_PMOP_F_MEM_FRAME) != 0u || spill;
    const uint32_t a = (mem || spill) ? fc_addr_bytes(rip, frame, pm->idx_reg != BUSTER_WF_B2_REG_NONE, pm->disp) : 0u;
    const bool imm8 = (pm->cc_scale & 0x40u) != 0u;
    const bool xmm = fc_is_xmm(pm->dst_reg) || fc_is_xmm(pm->src0_reg);
    uint32_t n = 0u;
    switch (pm->op)
    {
        case WF_MOP2_NOP:
        case WF_MOP2_MOV_UNDEF:
        case WF_MOP2_PARAM_IN:
            n = 0u;
            break;
        case WF_MOP2_MOV_RR:
        case WF_MOP2_ARG_MOV:
        case WF_MOP2_TRUNC:
        case WF_MOP2_XCHG_RR:
            n = xmm ? 4u : 2u + rex;
            break;
        case WF_MOP2_MOV_RI32:
            n = 5u + rex;
            break;
        case WF_MOP2_MOV_RI64:
            n = 10u;
            break;
        case WF_MOP2_MOV_FCONST:
        case WF_MOP2_LEA_RIP:
        case WF_MOP2_FNEG:
            n = 3u + rex + 4u;
            break;
        case WF_MOP2_LEA_FRAME:
        case WF_MOP2_LEA_SIB:
            n = 2u + rex + fc_addr_bytes(false, pm->op == WF_MOP2_LEA_FRAME,
                                         pm->idx_reg != BUSTER_WF_B2_REG_NONE, pm->disp);
            break;
        case WF_MOP2_SPILL_STORE:
        case WF_MOP2_RELOAD_LOAD:
        case WF_MOP2_LOAD:
        case WF_MOP2_STORE:
            n = (xmm ? 4u : 2u + rex + (pm->op == WF_MOP2_LOAD && pm->width < 4u ? 1u : 0u)) + a;
            break;
        case WF_MOP2_STORE_MI:
            n = 2u + rex + a + (pm->width == 1u ? 1u : (pm->width == 2u ? 3u : 4u));
            break;
        case WF_MOP2_STK_ARG:
            n = 5u + rex;
            break;
        case WF_MOP2_SHLX:
        case WF_MOP2_SHRX:
        case WF_MOP2_SARX:
        case WF_MOP2_ANDN:
        case WF_MOP2_BLSR:
        case WF_MOP2_BLSI:
        case WF_MOP2_FMA:
            n = 5u;
            break;
        case WF_MOP2_SHL_RI:
        case WF_MOP2_SHR_RI:
        case WF_MOP2_SAR_RI:
            n = 3u + rex;
            break;
        case WF_MOP2_NEG:
        case WF_MOP2_NOT:
        case WF_MOP2_CALL_IND:
        case WF_MOP2_JMP_IND:
            n = 2u + rex;
            break;
        case WF_MOP2_IDIV:
        case WF_MOP2_UDIV:
        case WF_MOP2_IREM:
        case WF_MOP2_UREM:
            n = 5u + rex;
            break;
        case WF_MOP2_MUL_RR:
            n = 3u + rex;
            break;
        case WF_MOP2_MUL_RI:
            n = 2u + rex + (imm8 ? 1u : 4u);
            break;
        case WF_MOP2_MUL_RM:
            n = 3u + rex + a;
            break;
        case WF_MOP2_ADD_RI:
        case WF_MOP2_SUB_RI:
        case WF_MOP2_AND_RI:
        case WF_MOP2_OR_RI:
        case WF_MOP2_XOR_RI:
        case WF_MOP2_CMP_RI:
        case WF_MOP2_TEST_RI:
            n = 2u + rex + (imm8 ? 1u : 4u);
            break;
        case WF_MOP2_ADD_RM:
        case WF_MOP2_SUB_RM:
        case WF_MOP2_AND_RM:
        case WF_MOP2_OR_RM:
        case WF_MOP2_XOR_RM:
        case WF_MOP2_CMP_RM:
        case WF_MOP2_RMW_ADD:
        case WF_MOP2_RMW_SUB:
        case WF_MOP2_RMW_AND:
        case WF_MOP2_RMW_OR:
        case WF_MOP2_RMW_XOR:
            n = 2u + rex + a + ((pm->flags & BUSTER_WF_PMOP_F_HAS_IMM) != 0u ? fc_imm_bytes(pm->imm32) : 0u);
            break;
        case WF_MOP2_SETCC:
        case WF_MOP2_ZEXT_RR:
        case WF_MOP2_SEXT_RR:
        case WF_MOP2_CMOVCC:
            n = 3u + rex;
            break;
        case WF_MOP2_ZEXT_RM:
        case WF_MOP2_SEXT_RM:
            n = 3u + rex + a;
            break;
        case WF_MOP2_UCOMIS_RR:
        case WF_MOP2_FADD_RR:
        case WF_MOP2_FSUB_RR:
        case WF_MOP2_FMUL_RR:
        case WF_MOP2_FDIV_RR:
        case WF_MOP2_FPEXT_RR:
        case WF_MOP2_FPTRUNC:
        case WF_MOP2_SITOFP_RR:
        case WF_MOP2_UITOFP:
        case WF_MOP2_FPTOSI:
        case WF_MOP2_FPTOUI:
        case WF_MOP2_BITCAST:
            n = 4u + rex;
            break;
        case WF_MOP2_UCOMIS_RM:
        case WF_MOP2_FADD_RM:
        case WF_MOP2_FSUB_RM:
        case WF_MOP2_FMUL_RM:
        case WF_MOP2_FDIV_RM:
        case WF_MOP2_FPEXT_RM:
        case WF_MOP2_SITOFP_RM:
            n = 4u + rex + a;
            break;
        case WF_MOP2_CALL_REL:
        case WF_MOP2_MEMCPY:
        case WF_MOP2_MEMMOVE:
        case WF_MOP2_MEMSET:
            n = 5u;
            break;
        case WF_MOP2_JMP:
        case WF_MOP2_JCC:
        case WF_MOP2_UD2:
            n = 2u;
            break;
        case WF_MOP2_RET:
            n = 1u;
            break;
        default:
            n = 2u + rex + a + 1u;
            break;
    }
    if (n == 0u && pm->op != WF_MOP2_NOP && pm->op != WF_MOP2_MOV_UNDEF && pm->op != WF_MOP2_PARAM_IN)
    {
        n = 3u;
    }
    return n;
}

static bool fc_is_alu(uint8_t op)
{
    return op == WF_IR_OP_ADD || op == WF_IR_OP_SUB || op == WF_IR_OP_MUL || op == WF_IR_OP_AND ||
           op == WF_IR_OP_OR || op == WF_IR_OP_XOR;
}

static bool fc_is_alu_rr(uint8_t mop)
{
    return mop == WF_MOP2_ADD_RR || mop == WF_MOP2_SUB_RR || mop == WF_MOP2_MUL_RR || mop == WF_MOP2_AND_RR ||
           mop == WF_MOP2_OR_RR || mop == WF_MOP2_XOR_RR || mop == WF_MOP2_LEA_SIB;
}

static bool fc_is_fop(uint8_t op)
{
    return op == WF_IR_OP_FADD || op == WF_IR_OP_FSUB || op == WF_IR_OP_FMUL || op == WF_IR_OP_FDIV;
}

static uint64_t fc_refuse_op[2][128];

typedef struct FcFn FcFn;
struct FcFn
{
    const WfOptSoAFunc* sf;
    const WfOptB2FuncOut* out;
    const WfB2SoaCtx* ctx;
    const uint32_t* use0;      // K-LiveDCE's use counts, before K-Match
    const uint32_t* users;     // users[v*4 + k], slot users only
    const uint8_t* uslot;      // operand slot of each user
    const uint8_t* ucnt;       // slot-use count (saturates at 5)
    const uint32_t* vm_first;  // first virtual mop of each IR row, UINT32_MAX if none
    const uint64_t* live_bar;  // live & barrier bits
    const uint32_t* depth;
};

static const WfOptMop* fc_vm(const FcFn* f, uint32_t i)
{
    const WfOptMop* m = NULL;
    if (f->vm_first[i] != UINT32_MAX)
    {
        m = &f->out->vmops[f->vm_first[i]];
    }
    return m;
}

static uint32_t fc_vm_addr_bytes(const WfOptMop* m, uint32_t ni)
{
    return fc_addr_bytes((m->flags & BUSTER_WF_VMOP_F_MEM_RIP) != 0u, (m->flags & BUSTER_WF_VMOP_F_MEM_FRAME) != 0u,
                         m->v_src1 < ni,
                         m->disp);
}

// Result of pricing cover F against today's cover for one row.
typedef struct FcPrice FcPrice;
struct FcPrice
{
    bool legal;
    bool x_block;
    int32_t d_mops;  // F minus today
    int32_t d_bytes;
};

static bool fc_user_same_block(const FcFn* f, uint32_t v, uint32_t u)
{
    return f->ctx->inst_bb[u] == f->ctx->inst_bb[v];
}

// Load v folded as a memory operand into each user.
static FcPrice fc_price_load(const FcFn* f, uint32_t v)
{
    const WfOptSoAFunc* const sf = f->sf;
    const uint32_t ni = sf->inst_count;
    FcPrice p = { true, false, 0, 0 };
    const uint8_t lw = wf_b2_type_width(sf->ty[v]);
    const WfOptMop* const lm = fc_vm(f, v);
    if ((sf->flags[v] & BUSTER_WF_IR_F_VOLATILE) != 0u || lm == NULL || lm->op != WF_MOP2_LOAD ||
        f->ucnt[v] != f->use0[v])
    {
        p.legal = false;
        fc_refuse_op[0][127] += 1u;
    }
    bool cross = false;
    const uint32_t k = f->use0[v];
    for (uint32_t j = 0u; j < k && p.legal; j += 1u)
    {
        const uint32_t u = f->users[v * 4u + j];
        const uint8_t s = f->uslot[v * 4u + j];
        const uint8_t uop = sf->op[u];
        const uint32_t other = s == 0u ? sf->op1[u] : sf->op0[u];
        const WfOptMop* const um = fc_vm(f, u);
        bool form = false;
        if (fc_is_alu(uop) && (lw == 4u || lw == 8u) && other != v && um != NULL && fc_is_alu_rr(um->op))
        {
            form = s == 1u || (s == 0u && uop != WF_IR_OP_SUB);
        }
        else if (fc_is_fop(uop) && (lw == 4u || lw == 8u) && other != v && um != NULL)
        {
            form = (s == 1u || (s == 0u && (uop == WF_IR_OP_FADD || uop == WF_IR_OP_FMUL))) &&
                   (um->op == WF_MOP2_FADD_RR || um->op == WF_MOP2_FSUB_RR || um->op == WF_MOP2_FMUL_RR ||
                    um->op == WF_MOP2_FDIV_RR);
        }
        else if (uop == WF_IR_OP_ICMP && s == 1u && (lw == 4u || lw == 8u) && other != v &&
                 f->out->folded_away[u] != 0u)
        {
            // K-Match folds a load only into the CMP of an ICMP that is itself folded into a COND_BR.
            const uint32_t c = f->users[u * 4u];
            const bool swapped = sf->op[other] == WF_IR_OP_ICONST && fc_fits_i32((int64_t)sf->imm_u64[other]);
            form = f->ucnt[u] == 1u && sf->op[c] == WF_IR_OP_COND_BR && !swapped;
        }
        else if ((uop == WF_IR_OP_ZEXT || uop == WF_IR_OP_SEXT || uop == WF_IR_OP_FPEXT || uop == WF_IR_OP_SITOFP) &&
                 s == 0u && um != NULL && um->op != WF_MOP2_ZEXT_RM && um->op != WF_MOP2_SEXT_RM &&
                 um->op != WF_MOP2_FPEXT_RM && um->op != WF_MOP2_SITOFP_RM)
        {
            form = true;
        }
        if (!form)
        {
            p.legal = false;
            fc_refuse_op[0][uop & 127u] += 1u;
        }
        else if (!fc_user_same_block(f, v, u) || u < v)
        {
            p.legal = false;
            cross = true;
        }
        else if (!wf_b2_soa_no_bar_between(f->live_bar, v, u))
        {
            p.legal = false;
        }
    }
    p.x_block = cross && !p.legal;
    if (p.legal)
    {
        const uint32_t a = fc_vm_addr_bytes(lm, ni);
        const bool xmm = sf->ty[v] == WF_IR_TY_F32 || sf->ty[v] == WF_IR_TY_F64;
        const uint32_t load_bytes = (xmm ? 4u : 2u + (lw == 8u ? 1u : 0u) + (lw < 4u ? 1u : 0u)) + a;
        p.d_mops = -1;
        p.d_bytes = (int32_t)(k * a) - (int32_t)load_bytes;
    }
    return p;
}

// Address of PTRADD v as K-Match would fold it into one memory user; false if it would not.
static bool fc_ptradd_addr(const FcFn* f, uint32_t v, uint32_t* a_bytes, uint32_t* chain_row)
{
    const WfOptSoAFunc* const sf = f->sf;
    const uint32_t ni = sf->inst_count;
    const uint32_t p0 = sf->op0[v];
    const uint32_t p1 = sf->op1[v];
    bool ok = true;
    *chain_row = ni;
    if (sf->op[p1] == WF_IR_OP_ICONST && fc_fits_i32((int64_t)sf->imm_u64[p1]))
    {
        const int32_t d = (int32_t)(int64_t)sf->imm_u64[p1];
        const uint8_t op0 = sf->op[p0];
        if (op0 == WF_IR_OP_ALLOCA && sf->op0[p0] == BUSTER_WF_IR_VAL_NONE && f->ctx->alloca_off != NULL)
        {
            *a_bytes = fc_addr_bytes(false, true, false, -(int32_t)f->ctx->alloca_off[p0] + d);
            *chain_row = p0;
        }
        else if (op0 == WF_IR_OP_SYMADDR)
        {
            *a_bytes = 4u;
            *chain_row = p0;
        }
        else
        {
            *a_bytes = fc_addr_bytes(false, false, false, d);
        }
    }
    else if (sf->ty[p1] == WF_IR_TY_I64)
    {
        *a_bytes = 1u;
    }
    else
    {
        ok = false;
    }
    return ok;
}

// PTRADD v folded as an address into each memory user.
static FcPrice fc_price_ptradd(const FcFn* f, uint32_t v)
{
    const WfOptSoAFunc* const sf = f->sf;
    const uint32_t ni = sf->inst_count;
    FcPrice p = { true, false, 0, 0 };
    uint32_t a = 0u;
    uint32_t chain = ni;
    const WfOptMop* const lm = fc_vm(f, v);
    if (lm == NULL || lm->op != WF_MOP2_LEA_SIB || f->ucnt[v] != f->use0[v] || !fc_ptradd_addr(f, v, &a, &chain))
    {
        p.legal = false;
        fc_refuse_op[1][127] += 1u;
    }
    bool cross = false;
    const uint32_t k = f->use0[v];
    for (uint32_t j = 0u; j < k && p.legal; j += 1u)
    {
        const uint32_t u = f->users[v * 4u + j];
        const uint8_t s = f->uslot[v * 4u + j];
        const uint8_t uop = sf->op[u];
        const bool form = s == 0u && (uop == WF_IR_OP_LOAD || (uop == WF_IR_OP_STORE && sf->op1[u] != v));
        if (!form)
        {
            p.legal = false;
            fc_refuse_op[1][uop & 127u] += 1u;
        }
        else if (!fc_user_same_block(f, v, u))
        {
            p.legal = false;
            cross = true;
        }
    }
    p.x_block = cross && !p.legal;
    if (p.legal)
    {
        const uint32_t lea_bytes = 2u + (lm->width == 8u ? 1u : 0u) +
                                   fc_addr_bytes(false, false, lm->v_src1 < ni, lm->disp);
        p.d_mops = -1;
        p.d_bytes = (int32_t)(k * a) - (int32_t)lea_bytes;
        // A frame or rip base whose only register use was this LEA disappears too.
        if (chain < ni && f->out->folded_away[chain] == 0u && f->ctx->use_cnt[chain] == 1u)
        {
            p.d_mops -= 1;
            p.d_bytes -= (int32_t)(sf->op[chain] == WF_IR_OP_SYMADDR ? 7u : 4u);
        }
    }
    return p;
}

// SHL v by 0..3 folded as the scale of each user's index.
static FcPrice fc_price_shlidx(const FcFn* f, uint32_t v)
{
    const WfOptSoAFunc* const sf = f->sf;
    FcPrice p = { true, false, 0, 0 };
    const WfOptMop* const lm = fc_vm(f, v);
    if (lm == NULL || lm->op != WF_MOP2_SHL_RI || f->ucnt[v] != f->use0[v])
    {
        p.legal = false;
    }
    bool cross = false;
    int32_t user_bytes = 0;
    const uint32_t k = f->use0[v];
    const uint64_t sc = sf->imm_u64[sf->op1[v]];
    for (uint32_t j = 0u; j < k && p.legal; j += 1u)
    {
        const uint32_t u = f->users[v * 4u + j];
        const uint8_t s = f->uslot[v * 4u + j];
        const uint8_t uop = sf->op[u];
        const uint8_t uw = wf_b2_type_width(sf->ty[u]);
        bool form = false;
        if (uop == WF_IR_OP_PTRADD && s == 1u && sf->ty[v] == WF_IR_TY_I64 && sf->op0[u] != v)
        {
            form = true;
        }
        else if (uop == WF_IR_OP_ADD && s == 1u && (uw == 4u || uw == 8u) && sc >= 1u && sf->op0[u] != v)
        {
            form = true;
            user_bytes += 1;
        }
        if (!form)
        {
            p.legal = false;
        }
        else if (!fc_user_same_block(f, v, u))
        {
            p.legal = false;
            cross = true;
        }
    }
    p.x_block = cross && !p.legal;
    if (p.legal)
    {
        p.d_mops = -1;
        p.d_bytes = user_bytes - (int32_t)(3u + (lm->width == 8u ? 1u : 0u));
    }
    return p;
}

// Compare v recomputed at each COND_BR / SELECT user.
static FcPrice fc_price_cmp(const FcFn* f, uint32_t v)
{
    const WfOptSoAFunc* const sf = f->sf;
    FcPrice p = { true, false, 0, 0 };
    if (f->ucnt[v] != f->use0[v] || f->vm_first[v] == UINT32_MAX)
    {
        p.legal = false;
    }
    bool cross = false;
    const uint32_t k = f->use0[v];
    for (uint32_t j = 0u; j < k && p.legal; j += 1u)
    {
        const uint32_t u = f->users[v * 4u + j];
        const uint8_t s = f->uslot[v * 4u + j];
        const uint8_t uop = sf->op[u];
        const bool form = s == 0u && (uop == WF_IR_OP_COND_BR || (uop == WF_IR_OP_SELECT && sf->op[v] == WF_IR_OP_ICMP));
        if (!form)
        {
            p.legal = false;
        }
        else if (!fc_user_same_block(f, v, u))
        {
            p.legal = false;
            cross = true;
        }
    }
    p.x_block = cross && !p.legal;
    if (p.legal)
    {
        // Today: SETCC + the compare, and TEST r8,r8 (2 B) in each user. F: the compare in each user.
        const WfOptMop* const m0 = &f->out->vmops[f->vm_first[v]];
        const WfOptMop* const m1 = m0 + 1;
        const WfOptMop* const cm = m0->op == WF_MOP2_SETCC ? m1 : m0;
        const uint32_t rex = cm->width == 8u ? 1u : 0u;
        uint32_t cmp_bytes = 2u + rex;
        if (cm->op == WF_MOP2_CMP_RI)
        {
            cmp_bytes = 2u + rex + fc_imm_bytes(cm->disp);
            if (cm->disp == 0)
            {
                cmp_bytes = 2u + rex; // eq/ne against 0 becomes TEST r,r in the COND_BR form
            }
        }
        else if (cm->op == WF_MOP2_UCOMIS_RR)
        {
            cmp_bytes = 4u;
        }
        p.d_mops = -2;
        p.d_bytes = (int32_t)(k * cmp_bytes) - (int32_t)(k * 2u) - (int32_t)(cmp_bytes + 3u);
    }
    return p;
}

// imm32 constant: today every user that takes an immediate does. The other cover is one register for all users.
// Returns that cover's price against today (mops >= 0), legal always.
static FcPrice fc_price_const32(const FcFn* f, uint32_t v)
{
    const WfOptSoAFunc* const sf = f->sf;
    FcPrice p = { true, false, 0, 0 };
    const int64_t iv = (int64_t)sf->imm_u64[v];
    uint32_t imm_users = 0u;
    const uint32_t k = f->ucnt[v] < 5u ? f->ucnt[v] : 4u;
    for (uint32_t j = 0u; j < k; j += 1u)
    {
        const uint32_t u = f->users[v * 4u + j];
        const WfOptMop* um = fc_vm(f, u);
        if (um != NULL && (um->flags & BUSTER_WF_VMOP_F_HAS_IMM) != 0u)
        {
            imm_users += 1u;
        }
    }
    const bool materialized = f->out->folded_away[v] == 0u;
    p.d_mops = materialized ? 0 : 1;
    p.d_bytes = (materialized ? 0 : 5) - (int32_t)(imm_users * fc_imm_bytes(iv));
    return p;
}

static void fc_add(FcAcc* acc, uint32_t kind, FcPrice p, uint64_t w)
{
    if (p.legal)
    {
        acc->legal[kind] += 1u;
        acc->w_legal[kind] += w;
        const bool mops_first = p.d_mops < 0 || (p.d_mops == 0 && p.d_bytes < 0);
        const bool bytes_first = p.d_bytes < 0 || (p.d_bytes == 0 && p.d_mops < 0);
        if (mops_first)
        {
            acc->mf_mops[kind] += p.d_mops;
            acc->mf_wmops[kind] += (int64_t)p.d_mops * (int64_t)w;
            acc->mf_bytes[kind] += p.d_bytes;
        }
        if (bytes_first)
        {
            acc->bf_mops[kind] += p.d_mops;
            acc->bf_wmops[kind] += (int64_t)p.d_mops * (int64_t)w;
            acc->bf_bytes[kind] += p.d_bytes;
        }
    }
    else if (p.x_block)
    {
        acc->x_block[kind] += 1u;
    }
    else
    {
        acc->x_form[kind] += 1u;
    }
}

static bool fc_census_fn(WfOptB2Work* work, WfOptIrArena* scratch, const WfOptSoAFunc* sf, uint32_t fi, FcAcc* acc)
{
    bool ok = false;
    const WfOptFunc* const fn = sf->base_fn;
    const uint32_t ni = sf->inst_count;
    const uint32_t np = sf->inst_pad;
    WfOptB2FuncOut out;
    memset(&out, 0, sizeof(out));
    WfB2SoaCtx ctx;
    wf_b2_work_reset_fn(work);
    scratch->used = 0u;
    uint32_t* const use0 = (uint32_t*)wf_opt_ir_arena_alloc(scratch, ((size_t)ni + 1u) * 4u, 64u);
    uint32_t* const users = (uint32_t*)wf_opt_ir_arena_alloc(scratch, ((size_t)ni + 1u) * 16u, 64u);
    uint8_t* const uslot = (uint8_t*)wf_opt_ir_arena_alloc(scratch, ((size_t)ni + 1u) * 4u, 64u);
    uint8_t* const ucnt = (uint8_t*)wf_opt_ir_arena_alloc(scratch, (size_t)ni + 1u, 64u);
    uint32_t* const vm_first = (uint32_t*)wf_opt_ir_arena_alloc(scratch, ((size_t)ni + 1u) * 4u, 64u);
    uint64_t* const live_bar = (uint64_t*)wf_opt_ir_arena_alloc(scratch, ((size_t)(np >> 6) + 2u) * 8u, 64u);
    uint32_t* const depth = (uint32_t*)wf_opt_ir_arena_alloc(scratch, ((size_t)fn->block_count + 1u) * 4u, 64u);
    if (use0 != NULL && users != NULL && uslot != NULL && ucnt != NULL && vm_first != NULL && live_bar != NULL &&
        depth != NULL && wf_b2_soa_live_dce(work, sf, fi, &out, &ctx))
    {
        memcpy(use0, ctx.use_cnt, (size_t)ni * 4u);
        for (uint32_t w = 0u; w < (np >> 6); w += 1u)
        {
            live_bar[w] = out.live_bits[w] & ctx.bar_bits[w];
        }
        ok = wf_b2_soa_match(work, sf, &out, &ctx) && wf_b2_soa_ra(work, sf, &out, &ctx, false) &&
             wf_b2_compute_exact_loop_depth(scratch, fn, out.rpo_order, out.rpo_num, out.rpo_count, depth, NULL);
    }
    if (ok)
    {
        memset(ucnt, 0, (size_t)ni + 1u);
        for (uint32_t i = 0u; i < ni; i += 1u)
        {
            vm_first[i] = UINT32_MAX;
        }
        for (uint32_t m = 0u; m < out.vmop_count; m += 1u)
        {
            const uint32_t id = out.vmops[m].ir_id;
            if (id < ni && vm_first[id] == UINT32_MAX)
            {
                vm_first[id] = m;
            }
        }
        for (uint32_t u = 0u; u < ni; u += 1u)
        {
            if (wf_b2_bit_get(out.live_bits, u))
            {
                const uint8_t mask = wf_b2_soa_op_uses[sf->op[u] & 127u] & 7u;
                const uint32_t ops[3] = { sf->op0[u], sf->op1[u], sf->op2[u] };
                for (uint32_t s = 0u; s < 3u; s += 1u)
                {
                    const uint32_t v = ops[s];
                    if ((mask & (1u << s)) != 0u && v < ni)
                    {
                        if (ucnt[v] < 4u)
                        {
                            users[v * 4u + ucnt[v]] = u;
                            uslot[v * 4u + ucnt[v]] = (uint8_t)s;
                        }
                        ucnt[v] = (uint8_t)(ucnt[v] < 5u ? ucnt[v] + 1u : 5u);
                    }
                }
            }
        }
        FcFn f;
        f.sf = sf;
        f.out = &out;
        f.ctx = &ctx;
        f.use0 = use0;
        f.users = users;
        f.uslot = uslot;
        f.ucnt = ucnt;
        f.vm_first = vm_first;
        f.live_bar = live_bar;
        f.depth = depth;
        for (uint32_t v = 0u; v < ni; v += 1u)
        {
            if (wf_b2_bit_get(out.live_bits, v) && use0[v] >= 2u)
            {
                const uint8_t op = sf->op[v];
                uint32_t kind = FC_K_COUNT;
                if (op == WF_IR_OP_LOAD)
                {
                    kind = FC_K_LOAD;
                }
                else if (op == WF_IR_OP_PTRADD)
                {
                    kind = FC_K_PTRADD;
                }
                else if (op == WF_IR_OP_SHL && sf->op[sf->op1[v]] == WF_IR_OP_ICONST && sf->imm_u64[sf->op1[v]] <= 3u)
                {
                    kind = FC_K_SHLIDX;
                }
                else if (op == WF_IR_OP_ICMP || op == WF_IR_OP_FCMP)
                {
                    kind = FC_K_CMP;
                }
                else if (op == WF_IR_OP_ICONST)
                {
                    kind = fc_fits_i32((int64_t)sf->imm_u64[v]) ? FC_K_CONST32 : FC_K_CONST64;
                }
                else if ((op == WF_IR_OP_ALLOCA && sf->op0[v] == BUSTER_WF_IR_VAL_NONE) || op == WF_IR_OP_SYMADDR)
                {
                    kind = FC_K_FRAMESYM;
                }
                if (use0[v] > 4u)
                {
                    acc->wide_rows += 1u;
                }
                else if (kind < FC_K_COUNT)
                {
                    const uint64_t w = wf_b2_loop_weight(depth[ctx.inst_bb[v]]);
                    acc->rows[kind][use0[v]] += 1u;
                    acc->w_rows[kind] += w;
                    FcPrice p = { false, false, 0, 0 };
                    if (kind == FC_K_LOAD)
                    {
                        p = fc_price_load(&f, v);
                    }
                    else if (kind == FC_K_PTRADD)
                    {
                        p = fc_price_ptradd(&f, v);
                    }
                    else if (kind == FC_K_SHLIDX)
                    {
                        p = fc_price_shlidx(&f, v);
                    }
                    else if (kind == FC_K_CMP)
                    {
                        p = fc_price_cmp(&f, v);
                    }
                    else if (kind == FC_K_CONST32)
                    {
                        p = fc_price_const32(&f, v);
                    }
                    fc_add(acc, kind, p, w);
                }
            }
        }
        acc->funcs += 1u;
        for (uint32_t ri = 0u; ri < out.rpo_count; ri += 1u)
        {
            const uint32_t b = out.rpo_order[ri];
            const uint64_t w = wf_b2_loop_weight(depth[b]);
            for (uint32_t mi = 0u; mi < out.bb_pmop_cnt[b]; mi += 1u)
            {
                const WfOptPhysMop* const pm = &out.pmops[out.bb_pmop_off[b] + mi];
                if (pm->op != WF_MOP2_MOV_UNDEF && pm->op != WF_MOP2_PARAM_IN)
                {
                    acc->pmops += 1u;
                    acc->w_mops += w;
                    acc->text_bytes += fc_pmop_bytes(pm);
                }
            }
        }
        for (uint32_t ri = 0u; ri < out.rpo_count; ri += 1u)
        {
            const uint32_t b = out.rpo_order[ri];
            const WfOptBlock* const blk = &fn->blocks[b];
            for (uint32_t s = 0u; s < blk->succ_count; s += 1u)
            {
                const uint32_t e = blk->succ_off + s;
                const uint32_t succ = fn->succs[e];
                const uint32_t ed = depth[b] < depth[succ] ? depth[b] : depth[succ];
                for (uint32_t mi = 0u; mi < out.edge_mop_cnt[e]; mi += 1u)
                {
                    const WfOptPhysMop* const pm = &out.edge_mops[out.edge_mop_off[e] + mi];
                    if (pm->op != WF_MOP2_MOV_UNDEF)
                    {
                        acc->w_mops += wf_b2_loop_weight(ed);
                        acc->text_bytes += fc_pmop_bytes(pm);
                    }
                }
                if (out.edge_mop_cnt[e] > 0u && blk->succ_count > 1u && fn->blocks[succ].pred_count > 1u)
                {
                    acc->w_mops += wf_b2_loop_weight(ed); // critical-edge stub jmp, as B2's w_mops counts it
                    acc->text_bytes += 2u;
                }
            }
        }
    }
    return ok;
}

static void fc_print(const char* label, const FcAcc* acc)
{
    int64_t mf_w = 0;
    int64_t mf_b = 0;
    int64_t bf_w = 0;
    int64_t bf_b = 0;
    printf("== %s: %lu functions, %lu pmops, w_mops %lu, modeled .text %lu B, rows with >4 uses %lu\n", label,
           (unsigned long)acc->funcs, (unsigned long)acc->pmops, (unsigned long)acc->w_mops,
           (unsigned long)acc->text_bytes, (unsigned long)acc->wide_rows);
    printf("%-15s %7s %7s %7s %12s %7s %12s %7s %7s | %8s %12s %8s | %8s %12s %8s | today\n", "kind", "u=2", "u=3",
           "u=4", "w_rows", "F-legal", "w_legal", "x-blk", "x-form", "mf.mops", "mf.w_mops", "mf.B", "bf.mops",
           "bf.w_mops", "bf.B");
    for (uint32_t k = 0u; k < FC_K_COUNT; k += 1u)
    {
        printf("%-15s %7lu %7lu %7lu %12lu %7lu %12lu %7lu %7lu | %8ld %12ld %8ld | %8ld %12ld %8ld | %s\n",
               fc_kind_name[k], (unsigned long)acc->rows[k][2], (unsigned long)acc->rows[k][3],
               (unsigned long)acc->rows[k][4], (unsigned long)acc->w_rows[k], (unsigned long)acc->legal[k],
               (unsigned long)acc->w_legal[k], (unsigned long)acc->x_block[k], (unsigned long)acc->x_form[k],
               (long)acc->mf_mops[k], (long)acc->mf_wmops[k], (long)acc->mf_bytes[k], (long)acc->bf_mops[k],
               (long)acc->bf_wmops[k], (long)acc->bf_bytes[k], fc_kind_today[k]);
        mf_w += acc->mf_wmops[k];
        mf_b += acc->mf_bytes[k];
        bf_w += acc->bf_wmops[k];
        bf_b += acc->bf_bytes[k];
    }
    const double wm = acc->w_mops > 0u ? (double)acc->w_mops : 1.0;
    const double tb = acc->text_bytes > 0u ? (double)acc->text_bytes : 1.0;
    printf("mops-first (area flow) vs today: w_mops %ld (%.3f%%), bytes %ld (%.3f%%)\n", (long)mf_w,
           100.0 * (double)mf_w / wm, (long)mf_b, 100.0 * (double)mf_b / tb);
    printf("bytes-first vs today:            w_mops %ld (%.3f%%), bytes %ld (%.3f%%)\n", (long)bf_w,
           100.0 * (double)bf_w / wm, (long)bf_b, 100.0 * (double)bf_b / tb);
}

int main(int argc, char** argv)
{
    int rc = 1;
    const char* path = NULL;
    const char* fns[8];
    uint32_t fn_cnt = 0u;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--fn") == 0 && i + 1 < argc && fn_cnt < 8u)
        {
            fns[fn_cnt] = argv[i + 1];
            fn_cnt += 1u;
            i += 1;
        }
        else
        {
            path = argv[i];
        }
    }
    FILE* const fp = path != NULL ? fopen(path, "rb") : NULL;
    uint8_t* buf = NULL;
    size_t len = 0u;
    if (fp != NULL)
    {
        fseek(fp, 0, SEEK_END);
        len = (size_t)ftell(fp);
        fseek(fp, 0, SEEK_SET);
        buf = (uint8_t*)malloc(len);
        if (buf != NULL && fread(buf, 1u, len, fp) != len)
        {
            free(buf);
            buf = NULL;
        }
        fclose(fp);
    }
    WfOptModule mod;
    memset(&mod, 0, sizeof(mod));
    WfOptSoAModule smod;
    memset(&smod, 0, sizeof(smod));
    WfOptB2Work work;
    memset(&work, 0, sizeof(work));
    WfOptIrArena scratch;
    memset(&scratch, 0, sizeof(scratch));
    if (buf == NULL)
    {
        fprintf(stderr, "usage: fold_census DUMP.wfir [--fn NAME]...\n");
    }
    else if (!wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u,
                                 32u * 1024u * 1024u, 131072u) ||
             !wf_opt_load_bin(buf, len, &mod) || !wf_b2_soa_build_from_mod(&mod, &smod, 512u * 1024u * 1024u) ||
             !wf_b2_work_init(&work, 512u * 1024u * 1024u) || !wf_opt_ir_arena_init(&scratch, 256u * 1024u * 1024u))
    {
        fprintf(stderr, "fold_census: cannot load '%s'\n", path);
    }
    else
    {
        static FcAcc all;
        static FcAcc per[8];
        bool ok = true;
        for (uint32_t fi = 0u; fi < smod.func_count && ok; fi += 1u)
        {
            const WfOptFunc* const fn = &mod.funcs[fi];
            const WfOptSymbol* const sym = &mod.syms[fn->sym_id];
            FcAcc one;
            memset(&one, 0, sizeof(one));
            ok = fc_census_fn(&work, &scratch, &smod.funcs[fi], fi, &one);
            if (!ok)
            {
                fprintf(stderr, "fold_census: function %u failed\n", fi);
            }
            for (uint32_t j = 0u; j < fn_cnt && ok; j += 1u)
            {
                if (strlen(fns[j]) == sym->name_len && memcmp(fns[j], mod.str_pool + sym->name_off, sym->name_len) == 0)
                {
                    per[j] = one;
                }
            }
            for (uint32_t k = 0u; k < FC_K_COUNT && ok; k += 1u)
            {
                for (uint32_t u = 0u; u < 5u; u += 1u)
                {
                    all.rows[k][u] += one.rows[k][u];
                }
                all.w_rows[k] += one.w_rows[k];
                all.legal[k] += one.legal[k];
                all.w_legal[k] += one.w_legal[k];
                all.x_block[k] += one.x_block[k];
                all.x_form[k] += one.x_form[k];
                all.mf_mops[k] += one.mf_mops[k];
                all.mf_wmops[k] += one.mf_wmops[k];
                all.mf_bytes[k] += one.mf_bytes[k];
                all.bf_mops[k] += one.bf_mops[k];
                all.bf_wmops[k] += one.bf_wmops[k];
                all.bf_bytes[k] += one.bf_bytes[k];
            }
            all.wide_rows += one.wide_rows;
            all.pmops += one.pmops;
            all.w_mops += one.w_mops;
            all.text_bytes += one.text_bytes;
            all.funcs += one.funcs;
        }
        if (ok)
        {
            fc_print(path, &all);
            for (uint32_t j = 0u; j < fn_cnt; j += 1u)
            {
                fc_print(fns[j], &per[j]);
            }
            for (uint32_t k = 0u; k < 2u; k += 1u)
            {
                printf("first refusing use, %s rows (IR op: count; 127 = a phi or call use):", k == 0u ? "load" : "ptradd");
                for (uint32_t o = 0u; o < 128u; o += 1u)
                {
                    if (fc_refuse_op[k][o] != 0u)
                    {
                        printf(" %u:%lu", o, (unsigned long)fc_refuse_op[k][o]);
                    }
                }
                printf("\n");
            }
            rc = 0;
        }
    }
    free(buf);
    return rc;
}
