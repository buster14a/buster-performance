// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// buster#5694 step 0: census of random-evaluation signatures as a GVN congruence filter on WFIRBIN1 dumps.
// Counting prototype for a measurement record; not part of the engine. Build from a buster checkout:
//   clang -std=c17 -O3 -march=native -fno-strict-aliasing -Wno-unused-function -Isrc wf_gvn_sig_census.c -o census -lm
// Rows (per issue): (a) a dominator-scoped hashing walk on (opcode, type, immediate, operand value numbers) merges;
// (b) further rows whose (signature, type) equals a dominating row's; (c) those of (b) whose exact canonical form
// (polynomial over atoms for add/sub/mul/neg/not/shl-by-constant/ptradd, flattened and/or/xor, ordered commutative
// operands and swapped compare predicates) equals that row's; (d) instructions per row of the signature pass
// (--sig-only --iters N, measured with perf stat outside this tool).
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <immintrin.h>
#include <buster/compiler/c_wavefront_opt_ir.c>

#define CEN_LANES 8u
#define CEN_MAX_DEG 6u
#define CEN_MAX_TERMS 24u
#ifndef CEN_CHAIN_CAP
#define CEN_CHAIN_CAP 4000000000u
#endif

static const uint64_t cen_k1 = UINT64_C(0x9E3779B97F4A7C15);
static const uint64_t cen_k2 = UINT64_C(0xC2B2AE3D27D4EB4F);
static const uint64_t cen_k3 = UINT64_C(0x165667B19E3779F9);

static inline uint64_t cen_mix(uint64_t x)
{
    x ^= x >> 30;
    x *= UINT64_C(0xBF58476D1CE4E5B9);
    x ^= x >> 27;
    x *= UINT64_C(0x94D049BB133111EB);
    x ^= x >> 31;
    return x;
}

static inline uint64_t cen_h(uint64_t h, uint64_t v)
{
    return cen_mix(h ^ (v * cen_k1) ^ cen_k2);
}

// ---------------------------------------------------------------------------
// Row classes, shared by the signature pass and the exact canonical form so that exact-equal implies sig-equal.
// ---------------------------------------------------------------------------

enum CenClass
{
    CEN_C_SKIP = 0,     // void / no value: not evaluated
    CEN_C_LEAF = 1,     // unique random value per row (loads, calls, allocas, undef, atomics, ...)
    CEN_C_PARAM = 2,    // random keyed by parameter index
    CEN_C_SYM = 3,      // random keyed by symbol id
    CEN_C_ICONST = 4,   // broadcast masked immediate
    CEN_C_ADD = 5,
    CEN_C_SUB = 6,
    CEN_C_MUL = 7,
    CEN_C_NEG = 8,
    CEN_C_NOT = 9,
    CEN_C_AND = 10,
    CEN_C_OR = 11,
    CEN_C_XOR = 12,
    CEN_C_SHLC = 13,    // shl by a constant (< width): multiply by 2^c in the ring
    CEN_C_LSHRC = 14,   // exact evaluation, canonical atom
    CEN_C_ASHRC = 15,
    CEN_C_TRUNC = 16,   // exact evaluation, canonical atom
    CEN_C_ZEXT = 17,
    CEN_C_SEXT = 18,
    CEN_C_IDENT = 19,   // ptrtoint / inttoptr / bitcast between equal-width integer types: identity
    CEN_C_HASH = 20,    // opcode, type, immediate and operand signatures mixed
    CEN_C_HASHC = 21,   // commutative hash (fadd, fmul): operand order free
    CEN_C_ICMP = 22,    // hash, symmetric under operand swap with predicate swap
    CEN_C_PHI = 23,     // hash of block and arguments (unevaluated back-edge arguments hashed by row id)
};

static const char* const cen_class_names[24] = {
    "skip", "leaf", "param", "sym", "iconst", "add", "sub", "mul", "neg", "not", "and", "or", "xor",
    "shlc", "lshrc", "ashrc", "trunc", "zext", "sext", "ident", "hash", "hashc", "icmp", "phi",
};

static uint32_t cen_ty_bits(uint8_t ty)
{
    uint32_t b = 0u;
    switch (ty)
    {
        case WF_IR_TY_I1: b = 1u; break;
        case WF_IR_TY_I8: b = 8u; break;
        case WF_IR_TY_I16: b = 16u; break;
        case WF_IR_TY_I32: b = 32u; break;
        case WF_IR_TY_I64: b = 64u; break;
        case WF_IR_TY_PTR: b = 64u; break;
        default: b = 0u; break;
    }
    return b;
}

// Ring types: i8..i64 and ptr (i1 has no entropy left after masking; i128, fp and vectors are hashed).
static bool cen_ty_ring(uint8_t ty)
{
    const uint32_t b = cen_ty_bits(ty);
    return b >= 8u;
}

static uint64_t cen_ty_mask(uint8_t ty)
{
    const uint32_t b = cen_ty_bits(ty);
    return (b == 0u || b >= 64u) ? UINT64_MAX : ((UINT64_C(1) << b) - 1u);
}

static uint16_t cen_flags_key(uint16_t f)
{
    return (uint16_t)(f & ~(BUSTER_WF_IR_F_NSW | BUSTER_WF_IR_F_NUW | BUSTER_WF_IR_F_EXACT | BUSTER_WF_IR_F_WRAP |
                            BUSTER_WF_IR_F_RANGE_PROVED | BUSTER_WF_IR_F_IMPLICIT_HELPER));
}

// Pure value-producing rows that GVN may merge.
static bool cen_op_pure(const WfOptInst* in)
{
    bool p = false;
    const uint8_t op = in->op;
    if (in->ty != WF_IR_TY_VOID && (in->flags & (BUSTER_WF_IR_F_VOLATILE | BUSTER_WF_IR_F_FP_FENV)) == 0u)
    {
        p = op == WF_IR_OP_ICONST || op == WF_IR_OP_FCONST || op == WF_IR_OP_SYMADDR || op == WF_IR_OP_BLOCKADDR ||
            op == WF_IR_OP_PHI2 || op == WF_IR_OP_PHI || (op >= WF_IR_OP_ADD && op <= WF_IR_OP_I128_HI) ||
            (op >= WF_IR_OP_FADD && op <= WF_IR_OP_FMA) || op == WF_IR_OP_ICMP || op == WF_IR_OP_FCMP ||
            op == WF_IR_OP_SELECT || (op >= WF_IR_OP_TRUNC && op <= WF_IR_OP_BITCAST) || op == WF_IR_OP_PTRADD ||
            op == WF_IR_OP_VBROADCAST || op == WF_IR_OP_VEXTRACT_LANE || op == WF_IR_OP_VINSERT_LANE;
    }
    return p;
}

static bool cen_op_const(uint8_t op)
{
    return op == WF_IR_OP_ICONST || op == WF_IR_OP_FCONST || op == WF_IR_OP_SYMADDR || op == WF_IR_OP_BLOCKADDR;
}

// Value of a constant expression: ICONST, or a cast of one (the B1 builder emits sext(iconst) for shift counts and
// multipliers; Sweep 1 folding would fold these before GVN runs).
static bool cen_const_value(const WfOptFunc* fn, uint32_t v, uint32_t depth, uint64_t* out)
{
    bool ok = false;
    if (v < fn->inst_count && depth < 4u)
    {
        const WfOptInst* const in = &fn->insts[v];
        const uint64_t m = cen_ty_mask(in->ty);
        uint64_t x = 0u;
        if (in->op == WF_IR_OP_ICONST && cen_ty_bits(in->ty) != 0u)
        {
            *out = fn->aux[v].imm_u64 & m;
            ok = true;
        }
        else if ((in->op == WF_IR_OP_TRUNC || in->op == WF_IR_OP_ZEXT || in->op == WF_IR_OP_SEXT || in->op == WF_IR_OP_BITCAST) &&
                 cen_ty_bits(in->ty) != 0u && cen_const_value(fn, in->op0, depth + 1u, &x))
        {
            const uint32_t sb = cen_ty_bits(fn->insts[in->op0].ty);
            if (in->op == WF_IR_OP_SEXT && sb != 0u && sb < 64u && ((x >> (sb - 1u)) & 1u) != 0u)
            {
                x |= ~((UINT64_C(1) << sb) - 1u);
            }
            *out = x & m;
            ok = true;
        }
    }
    return ok;
}

static uint32_t cen_class(const WfOptFunc* fn, uint32_t r)
{
    const WfOptInst* const in = &fn->insts[r];
    const uint8_t op = in->op;
    const uint8_t ty = in->ty;
    const bool ring = cen_ty_ring(ty);
    uint32_t c = CEN_C_LEAF;
    if (ty == WF_IR_TY_VOID)
    {
        c = CEN_C_SKIP;
    }
    else if (!cen_op_pure(in))
    {
        c = op == WF_IR_OP_PARAM ? CEN_C_PARAM : CEN_C_LEAF;
    }
    else
    {
        switch (op)
        {
            case WF_IR_OP_ICONST: c = CEN_C_ICONST; break;
            case WF_IR_OP_SYMADDR: c = CEN_C_SYM; break;
            case WF_IR_OP_ADD: c = ring ? CEN_C_ADD : CEN_C_HASHC; break;
            case WF_IR_OP_PTRADD: c = ring && cen_ty_bits(fn->insts[in->op1].ty) == 64u ? CEN_C_ADD : CEN_C_HASH; break;
            case WF_IR_OP_SUB: c = ring ? CEN_C_SUB : CEN_C_HASH; break;
            case WF_IR_OP_MUL: c = ring ? CEN_C_MUL : CEN_C_HASHC; break;
            case WF_IR_OP_NEG: c = ring ? CEN_C_NEG : CEN_C_HASH; break;
            case WF_IR_OP_NOT: c = ring ? CEN_C_NOT : CEN_C_HASH; break;
            case WF_IR_OP_AND: c = (ring || ty == WF_IR_TY_I1) ? CEN_C_AND : CEN_C_HASHC; break;
            case WF_IR_OP_OR: c = (ring || ty == WF_IR_TY_I1) ? CEN_C_OR : CEN_C_HASHC; break;
            case WF_IR_OP_XOR: c = (ring || ty == WF_IR_TY_I1) ? CEN_C_XOR : CEN_C_HASHC; break;
            case WF_IR_OP_SHL:
            case WF_IR_OP_LSHR:
            case WF_IR_OP_ASHR:
            {
                uint64_t cv = 0u;
                const bool cst = cen_const_value(fn, in->op1, 0u, &cv) && cv < cen_ty_bits(ty);
                if (ring && cst)
                {
                    c = op == WF_IR_OP_SHL ? CEN_C_SHLC : (op == WF_IR_OP_LSHR ? CEN_C_LSHRC : CEN_C_ASHRC);
                }
                else
                {
                    c = CEN_C_HASH;
                }
                break;
            }
            case WF_IR_OP_TRUNC:
            case WF_IR_OP_ZEXT:
            case WF_IR_OP_SEXT:
            {
                const bool src_ring = cen_ty_ring(fn->insts[in->op0].ty);
                c = (ring && src_ring) ? (op == WF_IR_OP_TRUNC ? CEN_C_TRUNC : (op == WF_IR_OP_ZEXT ? CEN_C_ZEXT : CEN_C_SEXT)) : CEN_C_HASH;
                break;
            }
            case WF_IR_OP_PTRTOINT:
            case WF_IR_OP_INTTOPTR:
            case WF_IR_OP_BITCAST:
            {
                const uint8_t sty = fn->insts[in->op0].ty;
                c = (ring && cen_ty_ring(sty) && cen_ty_bits(sty) == cen_ty_bits(ty)) ? CEN_C_IDENT : CEN_C_HASH;
                break;
            }
            case WF_IR_OP_FADD:
            case WF_IR_OP_FMUL:
                c = CEN_C_HASHC;
                break;
            case WF_IR_OP_ICMP: c = CEN_C_ICMP; break;
            case WF_IR_OP_PHI2:
            case WF_IR_OP_PHI: c = CEN_C_PHI; break;
            default: c = CEN_C_HASH; break;
        }
    }
    return c;
}

// Immediate that distinguishes otherwise equal hashed rows.
static uint64_t cen_imm_key(const WfOptFunc* fn, uint32_t r)
{
    const WfOptInst* const in = &fn->insts[r];
    const WfOptInstAux* const ax = &fn->aux[r];
    uint64_t k = 0u;
    switch (in->op)
    {
        case WF_IR_OP_ICONST:
        case WF_IR_OP_SYMADDR:
        case WF_IR_OP_BLOCKADDR:
        case WF_IR_OP_PARAM:
        case WF_IR_OP_ICMP:
        case WF_IR_OP_FCMP:
        case WF_IR_OP_VEXTRACT_LANE:
        case WF_IR_OP_VINSERT_LANE:
            k = ax->imm_u64;
            break;
        case WF_IR_OP_FCONST:
            if (in->ty == WF_IR_TY_F80)
            {
                const uint32_t ci = wf_ir_aux_lo(ax->imm_u64);
                k = ci < fn->const_pool_count ? cen_h(fn->const_pool[ci].lo, fn->const_pool[ci].hi) : 0u;
            }
            else
            {
                k = ax->imm_u64;
            }
            break;
        default:
            k = 0u;
            break;
    }
    return k;
}

// Value operands of a pure row (phis: positional arguments).
static uint32_t cen_operands(const WfOptFunc* fn, uint32_t r, uint32_t* out)
{
    const WfOptInst* const in = &fn->insts[r];
    uint32_t n = 0u;
    switch (in->op)
    {
        case WF_IR_OP_PHI:
        {
            const uint32_t off = wf_ir_aux_lo(fn->aux[r].imm_u64);
            const uint32_t cnt = wf_ir_aux_hi(fn->aux[r].imm_u64);
            for (uint32_t k = 0u; k < cnt && k < 64u; k += 1u)
            {
                out[n] = fn->phi_args[off + k];
                n += 1u;
            }
            break;
        }
        case WF_IR_OP_ICONST:
        case WF_IR_OP_FCONST:
        case WF_IR_OP_SYMADDR:
        case WF_IR_OP_BLOCKADDR:
            break;
        case WF_IR_OP_FMA:
        case WF_IR_OP_SELECT:
            out[0] = in->op0;
            out[1] = in->op1;
            out[2] = in->op2;
            n = 3u;
            break;
        case WF_IR_OP_NEG:
        case WF_IR_OP_NOT:
        case WF_IR_OP_I128_LO:
        case WF_IR_OP_I128_HI:
        case WF_IR_OP_FNEG:
        case WF_IR_OP_VBROADCAST:
        case WF_IR_OP_VEXTRACT_LANE:
            out[0] = in->op0;
            n = 1u;
            break;
        default:
            if (in->op >= WF_IR_OP_TRUNC && in->op <= WF_IR_OP_BITCAST)
            {
                out[0] = in->op0;
                n = 1u;
            }
            else
            {
                out[0] = in->op0;
                out[1] = in->op1;
                n = 2u;
            }
            break;
    }
    return n;
}

// All value operands of any row, for liveness.
static uint32_t cen_all_operands(const WfOptFunc* fn, uint32_t r, uint32_t* out, uint32_t cap)
{
    const WfOptInst* const in = &fn->insts[r];
    const WfOptInstAux* const ax = &fn->aux[r];
    uint32_t n = 0u;
    const uint32_t ni = fn->inst_count;
    switch (in->op)
    {
        case WF_IR_OP_PHI:
        {
            const uint32_t off = wf_ir_aux_lo(ax->imm_u64);
            const uint32_t cnt = wf_ir_aux_hi(ax->imm_u64);
            for (uint32_t k = 0u; k < cnt && n < cap; k += 1u)
            {
                out[n] = fn->phi_args[off + k];
                n += 1u;
            }
            break;
        }
        case WF_IR_OP_CALL:
        case WF_IR_OP_CALL_HELPER:
        case WF_IR_OP_CALL_IND:
        {
            const uint32_t off = wf_ir_aux_lo(ax->imm_u64);
            const uint32_t cnt = wf_ir_aux_hi(ax->imm_u64);
            if (in->op == WF_IR_OP_CALL_IND)
            {
                out[n] = in->op0;
                n += 1u;
            }
            for (uint32_t k = 0u; k < cnt && n < cap; k += 1u)
            {
                out[n] = fn->call_args[off + k];
                n += 1u;
            }
            break;
        }
        case WF_IR_OP_BR:
        case WF_IR_OP_INLINE_ASM:
        case WF_IR_OP_ICONST:
        case WF_IR_OP_FCONST:
        case WF_IR_OP_SYMADDR:
        case WF_IR_OP_BLOCKADDR:
        case WF_IR_OP_PARAM:
        case WF_IR_OP_UNDEF:
        case WF_IR_OP_NOP:
        case WF_IR_OP_FENCE:
        case WF_IR_OP_UNREACHABLE:
            break;
        case WF_IR_OP_COND_BR:
        case WF_IR_OP_BR_TABLE:
        case WF_IR_OP_INDIRECT_BR:
            out[0] = in->op0;
            n = 1u;
            break;
        default:
            out[0] = in->op0;
            out[1] = in->op1;
            out[2] = in->op2;
            n = 3u;
            break;
    }
    uint32_t m = 0u;
    for (uint32_t k = 0u; k < n; k += 1u)
    {
        if (out[k] < ni)
        {
            out[m] = out[k];
            m += 1u;
        }
    }
    return m;
}

static bool cen_is_root(const WfOptInst* in)
{
    const uint8_t op = in->op;
    bool root = (in->flags & BUSTER_WF_IR_F_VOLATILE) != 0u;
    root = root || op == WF_IR_OP_STORE || op == WF_IR_OP_MEMCPY || op == WF_IR_OP_MEMMOVE || op == WF_IR_OP_MEMSET ||
           op == WF_IR_OP_AGG_STORE || (op >= WF_IR_OP_ATOMIC_LOAD && op <= WF_IR_OP_FENCE) ||
           (op >= WF_IR_OP_CALL && op <= WF_IR_OP_VA_END) || (op >= WF_IR_OP_BR && op <= WF_IR_OP_UNREACHABLE);
    return root;
}

// ---------------------------------------------------------------------------
// Per-function workspace
// ---------------------------------------------------------------------------

typedef struct CenTerm CenTerm;
struct CenTerm
{
    uint64_t coeff;
    uint32_t deg;
    uint32_t pad;
    uint64_t mono[CEN_MAX_DEG];
};

typedef struct CenWs CenWs;
struct CenWs
{
    uint32_t cap;
    uint32_t* bb_of;
    uint32_t* order;      // rows in dominator preorder (reachable blocks only)
    uint32_t order_n;
    uint8_t* done;        // evaluated in the sig pass so far
    uint8_t* live;
    uint8_t* cls;
    uint32_t* wl;
    __m512i* sig;
    uint64_t* vn_a;
    uint64_t* vn_ac;
    uint64_t* canon;
    uint32_t* poly_off;   // UINT32_MAX: atom form (no polynomial)
    uint8_t* poly_n;
    uint8_t* pkind;       // 1: polynomial, 2: flattened and/or/xor list
    uint8_t* const_fold;
    uint32_t* next_a;
    uint32_t* next_ac;
    uint32_t* next_s;
    uint32_t* next_c;
    uint32_t tcap;
    uint64_t* tkey;       // 4 tables of tcap entries: key
    uint32_t* tval;       // head row
    CenTerm* pool;
    uint32_t pool_n;
    uint32_t pool_cap;
    uint32_t bcap;
    uint32_t* bb_order;
    WfOptIrArena scratch;
};

typedef struct CenTotals CenTotals;
struct CenTotals
{
    uint64_t fns;
    uint64_t rows;
    uint64_t unreachable_rows;
    uint64_t live_rows;
    uint64_t live_pure;
    uint64_t live_pure_nonconst;
    uint64_t a_merged;            // non-constant rows merged by the hashing walk
    uint64_t a_merged_const;      // constant rows (iconst/fconst/symaddr/blockaddr) merged by it
    uint64_t a_merged_phi;
    uint64_t fold_const;          // non-constant rows whose exact form is a constant (folding, not GVN)
    uint64_t b_sig;               // further rows whose (sig, type) equals a dominating row's
    uint64_t c_exact;             // of b: exact canonical form equal
    uint64_t c_commute;           // of c: a commutative-ordering hashing walk would also merge
    uint64_t c_identity;          // of c, not commute: matches a row it is computed from (identity, peephole territory)
    uint64_t c_identity_by_class[24];
    uint64_t c_by_class[24];
    uint64_t b_by_class[24];
    uint64_t canon_without_sig;   // soundness check: exact-equal but sig differs (must be 0)
    uint64_t chain_cap_hits;
    uint64_t poly_bail;
    uint64_t class_rows[24];
    uint64_t sig_hash_rows;       // evaluated rows that mix rather than compute
    uint64_t live_loads;
    uint64_t live_loads_alloca;   // live loads whose address operand is an alloca row
};

static void* cen_xalloc(size_t n)
{
    void* const p = aligned_alloc(64u, (n + 63u) & ~(size_t)63u);
    if (p == NULL)
    {
        fprintf(stderr, "census: out of memory\n");
        exit(2);
    }
    return p;
}

static void cen_ws_reserve(CenWs* ws, uint32_t ni, uint32_t nb)
{
    if (ni > ws->cap)
    {
        uint32_t c = ws->cap == 0u ? 4096u : ws->cap;
        while (c < ni)
        {
            c *= 2u;
        }
        free(ws->bb_of); free(ws->order); free(ws->done); free(ws->live); free(ws->cls); free(ws->wl); free(ws->sig);
        free(ws->vn_a); free(ws->vn_ac); free(ws->canon); free(ws->poly_off); free(ws->poly_n); free(ws->pkind); free(ws->const_fold);
        free(ws->next_a); free(ws->next_ac); free(ws->next_s); free(ws->next_c); free(ws->tkey); free(ws->tval);
        ws->cap = c;
        ws->bb_of = cen_xalloc((size_t)c * 4u);
        ws->order = cen_xalloc((size_t)c * 4u);
        ws->done = cen_xalloc((size_t)c);
        ws->live = cen_xalloc((size_t)c);
        ws->cls = cen_xalloc((size_t)c);
        ws->wl = cen_xalloc((size_t)c * 4u);
        ws->sig = cen_xalloc((size_t)c * 64u);
        ws->vn_a = cen_xalloc((size_t)c * 8u);
        ws->vn_ac = cen_xalloc((size_t)c * 8u);
        ws->canon = cen_xalloc((size_t)c * 8u);
        ws->poly_off = cen_xalloc((size_t)c * 4u);
        ws->poly_n = cen_xalloc((size_t)c);
        ws->pkind = cen_xalloc((size_t)c);
        ws->const_fold = cen_xalloc((size_t)c);
        ws->next_a = cen_xalloc((size_t)c * 4u);
        ws->next_ac = cen_xalloc((size_t)c * 4u);
        ws->next_s = cen_xalloc((size_t)c * 4u);
        ws->next_c = cen_xalloc((size_t)c * 4u);
        ws->tcap = c * 2u;
        ws->tkey = cen_xalloc((size_t)ws->tcap * 4u * 8u);
        ws->tval = cen_xalloc((size_t)ws->tcap * 4u * 4u);
    }
    if (nb > ws->bcap)
    {
        uint32_t c = ws->bcap == 0u ? 1024u : ws->bcap;
        while (c < nb)
        {
            c *= 2u;
        }
        free(ws->bb_order);
        ws->bcap = c;
        ws->bb_order = cen_xalloc((size_t)c * 4u);
    }
}

static uint32_t cen_tsize(uint32_t ni)
{
    uint32_t t = 64u;
    while (t < 2u * ni)
    {
        t *= 2u;
    }
    return t;
}

// Table t: find head row for key (UINT32_MAX if none); insert row as new head.
static uint32_t cen_tab_head(CenWs* ws, uint32_t t, uint32_t tsz, uint64_t key, uint32_t** slot_out)
{
    uint64_t* const keys = ws->tkey + (size_t)t * ws->tcap;
    uint32_t* const vals = ws->tval + (size_t)t * ws->tcap;
    const uint64_t k = key == 0u ? 1u : key;
    uint32_t i = (uint32_t)(cen_mix(k) & (tsz - 1u));
    while (keys[i] != 0u && keys[i] != k)
    {
        i = (i + 1u) & (tsz - 1u);
    }
    if (keys[i] == 0u)
    {
        vals[i] = UINT32_MAX;
    }
    keys[i] = k;
    *slot_out = &vals[i];
    return vals[i];
}

// ---------------------------------------------------------------------------
// Signature pass: one ZMM (8 x u64) per row, rows in dominator preorder.
// ---------------------------------------------------------------------------

static inline __m512i cen_vmix(__m512i x)
{
    const __m512i c1 = _mm512_set1_epi64((long long)UINT64_C(0xBF58476D1CE4E5B9));
    const __m512i c2 = _mm512_set1_epi64((long long)UINT64_C(0x94D049BB133111EB));
    x = _mm512_xor_si512(x, _mm512_srli_epi64(x, 30));
    x = _mm512_mullo_epi64(x, c1);
    x = _mm512_xor_si512(x, _mm512_srli_epi64(x, 27));
    x = _mm512_mullo_epi64(x, c2);
    x = _mm512_xor_si512(x, _mm512_srli_epi64(x, 31));
    return x;
}

static inline __m512i cen_vleaf(uint64_t key)
{
    const __m512i lanes = _mm512_set_epi64((long long)UINT64_C(0x8F1BBCDCA62C1D6), (long long)UINT64_C(0x6ED9EBA1CA62C1D6),
                                           (long long)UINT64_C(0x5A827999F1BBCDC), (long long)UINT64_C(0x3C6EF372A54FF53A),
                                           (long long)UINT64_C(0x510E527F9B05688C), (long long)UINT64_C(0x1F83D9AB5BE0CD19),
                                           (long long)UINT64_C(0x243F6A8885A308D3), (long long)UINT64_C(0x13198A2E03707344));
    return cen_vmix(_mm512_xor_si512(_mm512_set1_epi64((long long)key), lanes));
}

static inline __m512i cen_vkeyed(uint64_t k, __m512i a, __m512i b, __m512i c)
{
    const __m512i m1 = _mm512_set1_epi64((long long)cen_k1);
    const __m512i m2 = _mm512_set1_epi64((long long)cen_k2);
    const __m512i m3 = _mm512_set1_epi64((long long)cen_k3);
    __m512i x = _mm512_set1_epi64((long long)k);
    x = _mm512_xor_si512(x, _mm512_mullo_epi64(a, m1));
    x = _mm512_xor_si512(x, _mm512_mullo_epi64(_mm512_rol_epi64(b, 21), m2));
    x = _mm512_xor_si512(x, _mm512_mullo_epi64(_mm512_rol_epi64(c, 42), m3));
    return cen_vmix(x);
}

static const uint8_t cen_icmp_swap[WF_IR_ICMP_COUNT] = {
    WF_IR_ICMP_EQ, WF_IR_ICMP_NE, WF_IR_ICMP_SGT, WF_IR_ICMP_SGE, WF_IR_ICMP_SLT,
    WF_IR_ICMP_SLE, WF_IR_ICMP_UGT, WF_IR_ICMP_UGE, WF_IR_ICMP_ULT, WF_IR_ICMP_ULE,
};

static inline __m512i cen_vsext(__m512i a, uint32_t bits)
{
    const uint32_t sh = 64u - bits;
    return _mm512_srai_epi64(_mm512_slli_epi64(a, sh), sh);
}

static __m512i cen_vsext_var(__m512i a, uint32_t bits)
{
    const __m512i sh = _mm512_set1_epi64((long long)(64u - bits));
    return _mm512_srav_epi64(_mm512_sllv_epi64(a, sh), sh);
}

static uint64_t cen_sig_pass(const WfOptFunc* fn, const uint32_t* order, uint32_t order_n, const uint8_t* cls,
                             const uint32_t* bb_of, __m512i* sig, uint8_t* done, uint64_t fn_salt)
{
    uint64_t hashed = 0u;
    memset(done, 0, fn->inst_count);
    for (uint32_t oi = 0u; oi < order_n; oi += 1u)
    {
        const uint32_t r = order[oi];
        const WfOptInst* const in = &fn->insts[r];
        const uint64_t mask = cen_ty_mask(in->ty);
        const __m512i vm = _mm512_set1_epi64((long long)mask);
        __m512i v = _mm512_setzero_si512();
        const uint32_t c = cls[r];
        switch (c)
        {
            case CEN_C_SKIP:
                break;
            case CEN_C_LEAF:
                v = cen_vleaf(fn_salt ^ ((uint64_t)r * cen_k3));
                break;
            case CEN_C_PARAM:
                v = cen_vleaf(fn_salt ^ cen_h(UINT64_C(0x5041524D), fn->aux[r].imm_u64));
                break;
            case CEN_C_SYM:
                v = cen_vleaf(cen_h(UINT64_C(0x53594D), fn->aux[r].imm_u64));
                break;
            case CEN_C_ICONST:
                v = _mm512_set1_epi64((long long)(fn->aux[r].imm_u64 & mask));
                break;
            case CEN_C_ADD:
                v = _mm512_and_si512(_mm512_add_epi64(sig[in->op0], sig[in->op1]), vm);
                break;
            case CEN_C_SUB:
                v = _mm512_and_si512(_mm512_sub_epi64(sig[in->op0], sig[in->op1]), vm);
                break;
            case CEN_C_MUL:
                v = _mm512_and_si512(_mm512_mullo_epi64(sig[in->op0], sig[in->op1]), vm);
                break;
            case CEN_C_NEG:
                v = _mm512_and_si512(_mm512_sub_epi64(_mm512_setzero_si512(), sig[in->op0]), vm);
                break;
            case CEN_C_NOT:
                v = _mm512_andnot_si512(sig[in->op0], vm);
                break;
            case CEN_C_AND:
                v = _mm512_and_si512(sig[in->op0], sig[in->op1]);
                break;
            case CEN_C_OR:
                v = _mm512_or_si512(sig[in->op0], sig[in->op1]);
                break;
            case CEN_C_XOR:
                v = _mm512_xor_si512(sig[in->op0], sig[in->op1]);
                break;
            case CEN_C_SHLC:
                v = _mm512_and_si512(_mm512_sllv_epi64(sig[in->op0], sig[in->op1]), vm);
                break;
            case CEN_C_LSHRC:
                v = _mm512_srlv_epi64(_mm512_and_si512(sig[in->op0], vm), sig[in->op1]);
                break;
            case CEN_C_ASHRC:
                v = _mm512_and_si512(_mm512_srav_epi64(cen_vsext_var(sig[in->op0], cen_ty_bits(in->ty)), sig[in->op1]), vm);
                break;
            case CEN_C_TRUNC:
            case CEN_C_ZEXT:
            case CEN_C_IDENT:
            {
                const __m512i sm = _mm512_set1_epi64((long long)cen_ty_mask(fn->insts[in->op0].ty));
                v = _mm512_and_si512(_mm512_and_si512(sig[in->op0], sm), vm);
                break;
            }
            case CEN_C_SEXT:
                v = _mm512_and_si512(cen_vsext_var(sig[in->op0], cen_ty_bits(fn->insts[in->op0].ty)), vm);
                break;
            case CEN_C_ICMP:
            {
                const uint32_t p = wf_ir_aux_lo(fn->aux[r].imm_u64);
                const uint32_t ps = p < WF_IR_ICMP_COUNT ? cen_icmp_swap[p] : p;
                const __m512i a = sig[in->op0];
                const __m512i b = sig[in->op1];
                const uint64_t base = cen_h((uint64_t)in->ty << 8 | in->op, fn->insts[in->op0].ty);
                v = _mm512_add_epi64(cen_vkeyed(cen_h(base, p), a, b, a), cen_vkeyed(cen_h(base, ps), b, a, b));
                hashed += 1u;
                break;
            }
            case CEN_C_HASHC:
            {
                const __m512i a = sig[in->op0];
                const __m512i b = sig[in->op1];
                const uint64_t k = cen_h(cen_h((uint64_t)in->ty << 8 | in->op, cen_flags_key(in->flags)), fn->insts[in->op0].ty);
                v = _mm512_add_epi64(cen_vkeyed(k, a, b, a), cen_vkeyed(k, b, a, b));
                hashed += 1u;
                break;
            }
            case CEN_C_HASH:
            {
                uint32_t ops[64];
                const uint32_t n = cen_operands(fn, r, ops);
                uint64_t k = cen_h(cen_h((uint64_t)in->ty << 8 | in->op, cen_flags_key(in->flags)), cen_imm_key(fn, r));
                k = cen_h(k, n > 0u ? fn->insts[ops[0]].ty : 0u);
                const __m512i z = _mm512_setzero_si512();
                const __m512i a = n > 0u ? sig[ops[0]] : z;
                const __m512i b = n > 1u ? sig[ops[1]] : z;
                const __m512i d = n > 2u ? sig[ops[2]] : z;
                v = cen_vkeyed(k, a, b, d);
                hashed += 1u;
                break;
            }
            case CEN_C_PHI:
            {
                uint32_t ops[64];
                const uint32_t n = cen_operands(fn, r, ops);
                v = cen_vleaf(fn_salt ^ cen_h(UINT64_C(0x504849), bb_of[r]));
                for (uint32_t k = 0u; k < n; k += 1u)
                {
                    const uint32_t a = ops[k];
                    const __m512i av = (a < fn->inst_count && done[a]) ? sig[a] : cen_vleaf(fn_salt ^ cen_h(UINT64_C(0x524157), a));
                    v = cen_vkeyed(cen_h(in->ty, k), v, av, av);
                }
                hashed += 1u;
                break;
            }
            default:
                break;
        }
        sig[r] = cen_ty_ring(in->ty) ? _mm512_and_si512(v, vm) : v;
        done[r] = 1u;
    }
    return hashed;
}

// ---------------------------------------------------------------------------
// Exact canonical form (scalar, census only).
// ---------------------------------------------------------------------------

static int cen_term_cmp(const CenTerm* a, const CenTerm* b)
{
    int c = 0;
    if (a->deg != b->deg)
    {
        c = a->deg < b->deg ? -1 : 1;
    }
    for (uint32_t i = 0u; c == 0 && i < a->deg; i += 1u)
    {
        if (a->mono[i] != b->mono[i])
        {
            c = a->mono[i] < b->mono[i] ? -1 : 1;
        }
    }
    return c;
}

static int cen_term_qcmp(const void* a, const void* b)
{
    return cen_term_cmp((const CenTerm*)a, (const CenTerm*)b);
}

// Operand of a ring row as a polynomial (into out, returns count).
static uint32_t cen_poly_of(const CenWs* ws, const WfOptFunc* fn, uint32_t v, uint32_t width, CenTerm* out)
{
    uint32_t n = 0u;
    const uint32_t vw = cen_ty_bits(fn->insts[v].ty);
    if (ws->pkind[v] == 1u && vw == width)
    {
        n = ws->poly_n[v];
        memcpy(out, ws->pool + ws->poly_off[v], (size_t)n * sizeof(CenTerm));
    }
    else
    {
        memset(&out[0], 0, sizeof(CenTerm));
        out[0].coeff = 1u;
        out[0].deg = 1u;
        out[0].mono[0] = ws->canon[v];
        n = 1u;
    }
    return n;
}

// Sort, merge equal monomials, drop zero coefficients.
static uint32_t cen_poly_norm(CenTerm* t, uint32_t n, uint64_t mask)
{
    qsort(t, n, sizeof(CenTerm), cen_term_qcmp);
    uint32_t m = 0u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (m > 0u && cen_term_cmp(&t[m - 1u], &t[i]) == 0)
        {
            t[m - 1u].coeff = (t[m - 1u].coeff + t[i].coeff) & mask;
        }
        else
        {
            t[m] = t[i];
            t[m].coeff &= mask;
            m += 1u;
        }
    }
    uint32_t k = 0u;
    for (uint32_t i = 0u; i < m; i += 1u)
    {
        if (t[i].coeff != 0u)
        {
            t[k] = t[i];
            k += 1u;
        }
    }
    return k;
}

static uint64_t cen_poly_hash(const CenTerm* t, uint32_t n, uint32_t width)
{
    uint64_t h = cen_h(UINT64_C(0x504F4C59), width);
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        h = cen_h(h, t[i].coeff);
        h = cen_h(h, t[i].deg);
        for (uint32_t j = 0u; j < t[i].deg; j += 1u)
        {
            h = cen_h(h, t[i].mono[j]);
        }
    }
    return h;
}

static int cen_u64_cmp(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : (x > y ? 1 : 0);
}

// Computes canon[r] (and the polynomial for ring rows). Returns true when the row folds to a constant.
static bool cen_canon_row(CenWs* ws, const WfOptFunc* fn, uint32_t r, uint64_t fn_salt, CenTotals* tot)
{
    const WfOptInst* const in = &fn->insts[r];
    const uint32_t c = ws->cls[r];
    const uint32_t width = cen_ty_bits(in->ty);
    const uint64_t mask = cen_ty_mask(in->ty);
    bool is_poly = false;
    bool folded = false;
    bool c_forced_const = false;
    CenTerm res[CEN_MAX_TERMS * CEN_MAX_TERMS];
    uint32_t rn = 0u;
    bool bail = false;
    uint64_t canon = 0u;
    ws->poly_off[r] = UINT32_MAX;
    ws->pkind[r] = 0u;
    uint64_t cfold = 0u;
    const bool exact_cls = c >= CEN_C_ADD && c <= CEN_C_IDENT && width >= 8u;
    if (exact_cls && cen_const_value(fn, in->op0, 0u, &cfold) &&
        (c == CEN_C_NEG || c == CEN_C_NOT || c == CEN_C_TRUNC || c == CEN_C_ZEXT || c == CEN_C_SEXT || c == CEN_C_IDENT ||
         cen_const_value(fn, in->op1, 0u, &cfold)))
    {
        // Every operand is a constant expression: the signature lane is the exact value.
        uint64_t l[8];
        _mm512_storeu_si512((void*)l, ws->sig[r]);
        memset(&res[0], 0, sizeof(CenTerm));
        res[0].coeff = l[0] & mask;
        rn = res[0].coeff != 0u ? 1u : 0u;
        is_poly = true;
        c_forced_const = true;
    }
    switch (c_forced_const ? CEN_C_SKIP : c)
    {
        case CEN_C_ICONST:
            memset(&res[0], 0, sizeof(CenTerm));
            res[0].coeff = fn->aux[r].imm_u64 & mask;
            rn = res[0].coeff != 0u ? 1u : 0u;
            is_poly = true;
            break;
        case CEN_C_ADD:
        case CEN_C_SUB:
        {
            CenTerm b[CEN_MAX_TERMS];
            rn = cen_poly_of(ws, fn, in->op0, width, res);
            const uint32_t bn = cen_poly_of(ws, fn, in->op1, width, b);
            for (uint32_t i = 0u; i < bn; i += 1u)
            {
                res[rn] = b[i];
                res[rn].coeff = c == CEN_C_SUB ? (0u - b[i].coeff) : b[i].coeff;
                rn += 1u;
            }
            is_poly = true;
            break;
        }
        case CEN_C_NEG:
        case CEN_C_NOT:
        {
            rn = cen_poly_of(ws, fn, in->op0, width, res);
            for (uint32_t i = 0u; i < rn; i += 1u)
            {
                res[i].coeff = 0u - res[i].coeff;
            }
            if (c == CEN_C_NOT)
            {
                memset(&res[rn], 0, sizeof(CenTerm));
                res[rn].coeff = UINT64_MAX;
                rn += 1u;
            }
            is_poly = true;
            break;
        }
        case CEN_C_MUL:
        case CEN_C_SHLC:
        {
            CenTerm a[CEN_MAX_TERMS];
            CenTerm b[CEN_MAX_TERMS];
            const uint32_t an = cen_poly_of(ws, fn, in->op0, width, a);
            uint32_t bn = 0u;
            if (c == CEN_C_SHLC)
            {
                memset(&b[0], 0, sizeof(CenTerm));
                uint64_t cv = 0u;
                (void)cen_const_value(fn, in->op1, 0u, &cv);
                b[0].coeff = UINT64_C(1) << cv;
                bn = 1u;
            }
            else
            {
                bn = cen_poly_of(ws, fn, in->op1, width, b);
            }
            for (uint32_t i = 0u; i < an && !bail; i += 1u)
            {
                for (uint32_t j = 0u; j < bn && !bail; j += 1u)
                {
                    if (a[i].deg + b[j].deg > CEN_MAX_DEG)
                    {
                        bail = true;
                    }
                    else
                    {
                        CenTerm* const t = &res[rn];
                        memset(t, 0, sizeof(*t));
                        t->coeff = a[i].coeff * b[j].coeff;
                        t->deg = a[i].deg + b[j].deg;
                        memcpy(t->mono, a[i].mono, a[i].deg * 8u);
                        memcpy(t->mono + a[i].deg, b[j].mono, b[j].deg * 8u);
                        qsort(t->mono, t->deg, 8u, cen_u64_cmp);
                        rn += 1u;
                    }
                }
            }
            is_poly = true;
            break;
        }
        default:
            break;
    }
    if (is_poly && !bail)
    {
        rn = cen_poly_norm(res, rn, mask);
        bail = rn > CEN_MAX_TERMS;
    }
    if (is_poly && bail)
    {
        tot->poly_bail += 1u;
        // Opaque atom of the operator over its operands' canonical ids (operands ordered for commutative ops).
        uint64_t x = ws->canon[in->op0];
        uint64_t y = ws->canon[in->op1];
        if (c == CEN_C_MUL && x > y)
        {
            const uint64_t s = x;
            x = y;
            y = s;
        }
        canon = cen_h(cen_h(cen_h(UINT64_C(0x4241494C), (uint64_t)in->ty << 8 | c), x), y);
    }
    else if (is_poly)
    {
        if (rn == 1u && res[0].deg == 1u && res[0].coeff == 1u)
        {
            canon = res[0].mono[0];
        }
        else
        {
            canon = cen_poly_hash(res, rn, width);
            if (ws->pool_n + rn > ws->pool_cap)
            {
                ws->pool_cap = (ws->pool_cap + rn) * 2u;
                ws->pool = realloc(ws->pool, (size_t)ws->pool_cap * sizeof(CenTerm));
            }
            memcpy(ws->pool + ws->pool_n, res, (size_t)rn * sizeof(CenTerm));
            ws->poly_off[r] = ws->pool_n;
            ws->poly_n[r] = (uint8_t)rn;
            ws->pkind[r] = 1u;
            ws->pool_n += rn;
            folded = (rn == 0u || (rn == 1u && res[0].deg == 0u)) && in->op != WF_IR_OP_ICONST;
        }
    }
    else
    {
        switch (c)
        {
            case CEN_C_SKIP:
                canon = 0u;
                break;
            case CEN_C_LEAF:
                canon = cen_h(fn_salt ^ UINT64_C(0x4C454146), r);
                break;
            case CEN_C_PARAM:
                canon = cen_h(fn_salt ^ UINT64_C(0x5041524D), fn->aux[r].imm_u64);
                break;
            case CEN_C_SYM:
                canon = cen_h(UINT64_C(0x53594D), fn->aux[r].imm_u64);
                break;
            case CEN_C_IDENT:
                canon = ws->canon[in->op0];
                break;
            case CEN_C_AND:
            case CEN_C_OR:
            case CEN_C_XOR:
            {
                // Flatten same-operator children of the same type; and/or: set, xor: parity multiset.
                uint64_t ch[2];
                const uint32_t ops2[2] = {in->op0, in->op1};
                ch[0] = ws->canon[in->op0];
                ch[1] = ws->canon[in->op1];
                // Expand children that are themselves flattened nodes of this operator (stored in the pool as deg-0 lists).
                uint64_t flat[64];
                uint32_t fnn = 0u;
                for (uint32_t k = 0u; k < 2u; k += 1u)
                {
                    const uint32_t o = ops2[k];
                    if (ws->cls[o] == c && fn->insts[o].ty == in->ty && ws->pkind[o] == 2u)
                    {
                        const CenTerm* const lst = ws->pool + ws->poly_off[o];
                        const uint32_t ln = ws->poly_n[o];
                        for (uint32_t q = 0u; q < ln && fnn < 60u; q += 1u)
                        {
                            flat[fnn] = lst[q].mono[0];
                            fnn += 1u;
                        }
                    }
                    else if (fnn < 60u)
                    {
                        flat[fnn] = ch[k];
                        fnn += 1u;
                    }
                }
                qsort(flat, fnn, 8u, cen_u64_cmp);
                uint32_t m = 0u;
                if (c == CEN_C_XOR)
                {
                    for (uint32_t k = 0u; k < fnn; k += 1u)
                    {
                        if (k + 1u < fnn && flat[k] == flat[k + 1u])
                        {
                            k += 1u;
                        }
                        else
                        {
                            flat[m] = flat[k];
                            m += 1u;
                        }
                    }
                }
                else
                {
                    for (uint32_t k = 0u; k < fnn; k += 1u)
                    {
                        if (m == 0u || flat[m - 1u] != flat[k])
                        {
                            flat[m] = flat[k];
                            m += 1u;
                        }
                    }
                }
                if (m == 1u)
                {
                    canon = flat[0];
                }
                else if (m == 0u)
                {
                    // xor of a value with itself: constant 0 of this width.
                    canon = cen_poly_hash(NULL, 0u, width);
                    folded = true;
                }
                else
                {
                    canon = cen_h(UINT64_C(0x424F4F4C), (uint64_t)in->ty << 8 | c);
                    for (uint32_t k = 0u; k < m; k += 1u)
                    {
                        canon = cen_h(canon, flat[k]);
                    }
                    // Keep the flattened list for parents of the same operator.
                    if (ws->pool_n + m > ws->pool_cap)
                    {
                        ws->pool_cap = (ws->pool_cap + m) * 2u;
                        ws->pool = realloc(ws->pool, (size_t)ws->pool_cap * sizeof(CenTerm));
                    }
                    for (uint32_t k = 0u; k < m; k += 1u)
                    {
                        memset(&ws->pool[ws->pool_n + k], 0, sizeof(CenTerm));
                        ws->pool[ws->pool_n + k].mono[0] = flat[k];
                    }
                    ws->poly_off[r] = ws->pool_n;
                    ws->poly_n[r] = (uint8_t)m;
                    ws->pkind[r] = 2u;
                    ws->pool_n += m;
                }
                break;
            }
            case CEN_C_ICMP:
            {
                uint32_t p = wf_ir_aux_lo(fn->aux[r].imm_u64);
                uint64_t x = ws->canon[in->op0];
                uint64_t y = ws->canon[in->op1];
                if (x > y && p < WF_IR_ICMP_COUNT)
                {
                    const uint64_t s = x;
                    x = y;
                    y = s;
                    p = cen_icmp_swap[p];
                }
                canon = cen_h(cen_h(cen_h(cen_h(UINT64_C(0x49434D50), fn->insts[in->op0].ty), p), x), y);
                break;
            }
            case CEN_C_HASHC:
            {
                uint64_t x = ws->canon[in->op0];
                uint64_t y = ws->canon[in->op1];
                if (x > y)
                {
                    const uint64_t s = x;
                    x = y;
                    y = s;
                }
                canon = cen_h(cen_h(cen_h(cen_h(UINT64_C(0x48434F4D), (uint64_t)in->ty << 8 | in->op), cen_flags_key(in->flags)), x), y);
                canon = cen_h(canon, fn->insts[in->op0].ty);
                break;
            }
            case CEN_C_PHI:
            {
                uint32_t ops[64];
                const uint32_t n = cen_operands(fn, r, ops);
                canon = cen_h(cen_h(UINT64_C(0x504849), ws->bb_of[r]), in->ty);
                for (uint32_t k = 0u; k < n; k += 1u)
                {
                    const uint32_t a = ops[k];
                    canon = cen_h(canon, (a < fn->inst_count && ws->done[a]) ? ws->canon[a] : cen_h(UINT64_C(0x524157), a));
                }
                break;
            }
            default:
            {
                // Hashed and exactly evaluated non-ring rows (lshr/ashr/trunc/zext/sext and the rest): an atom keyed
                // by operator, type, immediate and operands' canonical ids in order.
                uint32_t ops[64];
                const uint32_t n = cen_operands(fn, r, ops);
                canon = cen_h(cen_h(cen_h(UINT64_C(0x41544F4D), (uint64_t)in->ty << 8 | in->op), cen_flags_key(in->flags)), cen_imm_key(fn, r));
                canon = cen_h(canon, n > 0u ? fn->insts[ops[0]].ty : 0u);
                for (uint32_t k = 0u; k < n; k += 1u)
                {
                    canon = cen_h(canon, ws->canon[ops[k]]);
                }
                break;
            }
        }
    }
    ws->canon[r] = canon;
    return folded;
}

// ---------------------------------------------------------------------------
// Hashing walk value numbers (a) and with commutative operand order (ac).
// ---------------------------------------------------------------------------

static bool cen_commutative(uint8_t op)
{
    return op == WF_IR_OP_ADD || op == WF_IR_OP_MUL || op == WF_IR_OP_AND || op == WF_IR_OP_OR || op == WF_IR_OP_XOR ||
           op == WF_IR_OP_FADD || op == WF_IR_OP_FMUL;
}

static uint64_t cen_vn_key(const WfOptFunc* fn, const CenWs* ws, uint32_t r, const uint64_t* vn, bool commute)
{
    const WfOptInst* const in = &fn->insts[r];
    uint32_t ops[64];
    const uint32_t n = cen_operands(fn, r, ops);
    uint64_t v[64];
    for (uint32_t k = 0u; k < n; k += 1u)
    {
        const uint32_t a = ops[k];
        v[k] = (a < fn->inst_count && ws->done[a]) ? vn[a] : cen_h(UINT64_C(0x524157), a);
    }
    uint64_t imm = cen_imm_key(fn, r);
    if (commute && n == 2u)
    {
        if (cen_commutative(in->op) && v[0] > v[1])
        {
            const uint64_t s = v[0];
            v[0] = v[1];
            v[1] = s;
        }
        else if (in->op == WF_IR_OP_ICMP && v[0] > v[1] && wf_ir_aux_lo(imm) < WF_IR_ICMP_COUNT)
        {
            const uint64_t s = v[0];
            v[0] = v[1];
            v[1] = s;
            imm = cen_icmp_swap[wf_ir_aux_lo(imm)];
        }
    }
    uint64_t h = cen_h(cen_h(cen_h(UINT64_C(0x564E), (uint64_t)in->ty << 8 | in->op), cen_flags_key(in->flags)), imm);
    if (in->op == WF_IR_OP_PHI || in->op == WF_IR_OP_PHI2)
    {
        h = cen_h(h, ws->bb_of[r]);
    }
    h = cen_h(h, n > 0u ? fn->insts[ops[0]].ty : 0u);
    for (uint32_t k = 0u; k < n; k += 1u)
    {
        h = cen_h(h, v[k]);
    }
    return h;
}

static inline bool cen_row_dominates(const WfOptDomTree* dt, const CenWs* ws, uint32_t d, uint32_t r)
{
    const uint32_t bd = ws->bb_of[d];
    const uint32_t br = ws->bb_of[r];
    return bd == br ? d < r : wf_opt_dom_dominates(dt, bd, br);
}

// First row in table t's chain for key that dominates r (UINT32_MAX if none); then pushes r.
static uint32_t cen_find_push(CenWs* ws, const WfOptDomTree* dt, uint32_t t, uint32_t tsz, uint64_t key, uint32_t* next,
                              uint32_t r, bool scan, CenTotals* tot)
{
    uint32_t* slot = NULL;
    const uint32_t head = cen_tab_head(ws, t, tsz, key, &slot);
    uint32_t found = UINT32_MAX;
    uint32_t steps = 0u;
    for (uint32_t d = head; scan && d != UINT32_MAX && found == UINT32_MAX; d = next[d])
    {
        if (steps >= CEN_CHAIN_CAP)
        {
            tot->chain_cap_hits += 1u;
            break;
        }
        if (cen_row_dominates(dt, ws, d, r))
        {
            found = d;
        }
        steps += 1u;
    }
    next[r] = head;
    *slot = r;
    return found;
}

static void cen_dbg_tree(const WfOptFunc* fn, const CenWs* ws, uint32_t v, uint32_t depth)
{
    if (v >= fn->inst_count || depth > 5u)
    {
        return;
    }
    const WfOptInst* const in = &fn->insts[v];
    uint64_t l[8];
    _mm512_storeu_si512((void*)l, ws->sig[v]);
    printf("  %*s%%%u op %u ty %u cls %u canon %016llx sig0 %016llx sig1 %016llx imm %llx pk %u\n", (int)(depth * 2u), "", v, in->op, in->ty,
           ws->cls[v], (unsigned long long)ws->canon[v], (unsigned long long)l[0], (unsigned long long)l[1],
           (unsigned long long)fn->aux[v].imm_u64, ws->pkind[v]);
    if (in->op != WF_IR_OP_PHI && in->op != WF_IR_OP_PHI2 && in->op != WF_IR_OP_ICONST && cen_op_pure(in))
    {
        cen_dbg_tree(fn, ws, in->op0, depth + 1u);
        if (in->op1 != BUSTER_WF_IR_VAL_NONE)
        {
            cen_dbg_tree(fn, ws, in->op1, depth + 1u);
        }
    }
}

// True when d is r itself or reachable from r through pure operand edges (depth-limited): r's exact form equals that
// of a row it is computed from, i.e. an identity (x+0, x*1, x<<0, (p-1)+1, same-width casts), which peephole folding
// removes without GVN.
static bool cen_reaches(const WfOptFunc* fn, uint32_t r, uint32_t d, uint32_t depth)
{
    bool hit = r == d;
    if (!hit && depth < 8u && r < fn->inst_count && cen_op_pure(&fn->insts[r]) && fn->insts[r].op != WF_IR_OP_PHI &&
        fn->insts[r].op != WF_IR_OP_PHI2)
    {
        uint32_t ops[64];
        const uint32_t n = cen_operands(fn, r, ops);
        for (uint32_t k = 0u; k < n && !hit; k += 1u)
        {
            hit = ops[k] < fn->inst_count && cen_reaches(fn, ops[k], d, depth + 1u);
        }
    }
    return hit;
}

static bool cen_sig_uniform(const __m512i* s)
{
    const __m512i b = _mm512_permutexvar_epi64(_mm512_setzero_si512(), *s);
    return _mm512_cmpeq_epi64_mask(*s, b) == 0xFFu;
}

static uint64_t cen_sig_key(const __m512i* s, uint8_t ty)
{
    uint64_t lanes[8];
    _mm512_storeu_si512((void*)lanes, *s);
    uint64_t h = cen_h(UINT64_C(0x534947), ty);
    for (uint32_t i = 0u; i < 8u; i += 1u)
    {
        h = cen_h(h, lanes[i]);
    }
    return h;
}

// ---------------------------------------------------------------------------
// Driver
// ---------------------------------------------------------------------------

typedef struct CenTbOrd CenTbOrd;
struct CenTbOrd
{
    uint32_t tin;
    uint32_t bb;
};

static int cen_tb_cmp(const void* a, const void* b)
{
    const CenTbOrd* const x = (const CenTbOrd*)a;
    const CenTbOrd* const y = (const CenTbOrd*)b;
    return x->tin < y->tin ? -1 : (x->tin > y->tin ? 1 : 0);
}

static bool cen_prepare(const WfOptFunc* fn, CenWs* ws, WfOptDomTree* dt)
{
    bool ok = false;
    const uint32_t ni = fn->inst_count;
    const uint32_t nb = fn->block_count;
    cen_ws_reserve(ws, ni, nb);
    wf_opt_ir_arena_reset(&ws->scratch);
    memset(dt, 0, sizeof(*dt));
    if (nb > 0u && wf_opt_compute_doms(&ws->scratch, fn, dt))
    {
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            const WfOptBlock* const bk = &fn->blocks[b];
            for (uint32_t i = 0u; i < bk->inst_count; i += 1u)
            {
                ws->bb_of[bk->inst_off + i] = b;
            }
        }
        CenTbOrd* const tb = (CenTbOrd*)wf_opt_ir_arena_alloc(&ws->scratch, (size_t)nb * sizeof(CenTbOrd), 8u);
        uint32_t nr = 0u;
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            if (b == 0u || dt->tin[b] != 0u)
            {
                tb[nr].tin = dt->tin[b];
                tb[nr].bb = b;
                nr += 1u;
            }
        }
        qsort(tb, nr, sizeof(CenTbOrd), cen_tb_cmp);
        ws->order_n = 0u;
        for (uint32_t k = 0u; k < nr; k += 1u)
        {
            const WfOptBlock* const bk = &fn->blocks[tb[k].bb];
            ws->bb_order[k] = tb[k].bb;
            for (uint32_t i = 0u; i < bk->inst_count; i += 1u)
            {
                ws->order[ws->order_n] = bk->inst_off + i;
                ws->order_n += 1u;
            }
        }
        for (uint32_t r = 0u; r < ni; r += 1u)
        {
            ws->cls[r] = (uint8_t)cen_class(fn, r);
        }
        ok = true;
    }
    return ok;
}

static void cen_function(const WfOptModule* mod, uint32_t fi, CenWs* ws, CenTotals* tot)
{
    const WfOptFunc* const fn = &mod->funcs[fi];
    const uint32_t ni = fn->inst_count;
    WfOptDomTree dt;
    const uint64_t fn_salt = cen_mix(UINT64_C(0xF00D) + fi);
    if (ni == 0u || !cen_prepare(fn, ws, &dt))
    {
        return;
    }
    tot->fns += 1u;
    tot->rows += ni;
    tot->unreachable_rows += ni - ws->order_n;

    // Liveness from side-effect roots.
    memset(ws->live, 0, ni);
    uint32_t wn = 0u;
    for (uint32_t oi = 0u; oi < ws->order_n; oi += 1u)
    {
        const uint32_t r = ws->order[oi];
        if (cen_is_root(&fn->insts[r]))
        {
            ws->live[r] = 1u;
            ws->wl[wn] = r;
            wn += 1u;
        }
    }
    while (wn > 0u)
    {
        wn -= 1u;
        const uint32_t r = ws->wl[wn];
        uint32_t ops[4096];
        const uint32_t n = cen_all_operands(fn, r, ops, 4096u);
        for (uint32_t k = 0u; k < n; k += 1u)
        {
            if (!ws->live[ops[k]])
            {
                ws->live[ops[k]] = 1u;
                ws->wl[wn] = ops[k];
                wn += 1u;
            }
        }
    }

    tot->sig_hash_rows += cen_sig_pass(fn, ws->order, ws->order_n, ws->cls, ws->bb_of, ws->sig, ws->done, fn_salt);

    // Walk in dominator preorder.
    const uint32_t tsz = cen_tsize(ni);
    for (uint32_t t = 0u; t < 4u; t += 1u)
    {
        memset(ws->tkey + (size_t)t * ws->tcap, 0, (size_t)tsz * 8u);
    }
    ws->pool_n = 0u;
    memset(ws->done, 0, ni);
    for (uint32_t oi = 0u; oi < ws->order_n; oi += 1u)
    {
        const uint32_t r = ws->order[oi];
        const WfOptInst* const in = &fn->insts[r];
        const uint32_t c = ws->cls[r];
        const bool pure = cen_op_pure(in);
        const bool live = ws->live[r] != 0u;
        if (getenv("CEN_DEBUG_FN") != NULL && (uint32_t)atoi(getenv("CEN_DEBUG_FN")) == fi)
        {
            printf("ROW %%%u op %u ty %u ops %u %u %u imm %llx\n", r, in->op, in->ty, in->op0, in->op1, in->op2, (unsigned long long)fn->aux[r].imm_u64);
        }
        tot->live_rows += live ? 1u : 0u;
        tot->class_rows[c] += live ? 1u : 0u;
        const bool folded = cen_canon_row(ws, fn, r, fn_salt, tot);
        if (live && in->op == WF_IR_OP_LOAD)
        {
            tot->live_loads += 1u;
            tot->live_loads_alloca += (in->op0 < ni && fn->insts[in->op0].op == WF_IR_OP_ALLOCA) ? 1u : 0u;
        }
        if (!pure)
        {
            ws->vn_a[r] = cen_h(fn_salt ^ UINT64_C(0x564C), r);
            ws->vn_ac[r] = ws->vn_a[r];
            if (c == CEN_C_PARAM)
            {
                ws->vn_a[r] = cen_h(fn_salt ^ UINT64_C(0x5650), fn->aux[r].imm_u64);
                ws->vn_ac[r] = ws->vn_a[r];
            }
            ws->done[r] = 1u;
            continue;
        }
        const bool is_const = cen_op_const(in->op);
        const uint64_t ka = cen_vn_key(fn, ws, r, ws->vn_a, false);
        const uint64_t kac = cen_vn_key(fn, ws, r, ws->vn_ac, true);
        const uint32_t da = cen_find_push(ws, &dt, 0u, tsz, ka, ws->next_a, r, true, tot);
        const uint32_t dac = cen_find_push(ws, &dt, 1u, tsz, kac, ws->next_ac, r, true, tot);
        ws->vn_a[r] = da != UINT32_MAX ? ws->vn_a[da] : ka;
        ws->vn_ac[r] = dac != UINT32_MAX ? ws->vn_ac[dac] : kac;
        const uint64_t ks = cen_sig_key(&ws->sig[r], in->ty);
        const uint64_t kc = cen_h(ws->canon[r], in->ty);
        const uint32_t ds = cen_find_push(ws, &dt, 2u, tsz, ks, ws->next_s, r, !is_const, tot);
        const uint32_t dc = cen_find_push(ws, &dt, 3u, tsz, kc, ws->next_c, r, !is_const, tot);
        ws->done[r] = 1u;
        if (!live)
        {
            continue;
        }
        tot->live_pure += 1u;
        if (is_const)
        {
            tot->a_merged_const += da != UINT32_MAX ? 1u : 0u;
            continue;
        }
        tot->live_pure_nonconst += 1u;
        if (dc != UINT32_MAX && ds == UINT32_MAX)
        {
            tot->canon_without_sig += 1u;
            if (getenv("CEN_DEBUG_CS") != NULL)
            {
                const WfOptInst* const m = &fn->insts[dc];
                printf("CANONNOSIG fn %u row %u op %u ty %u cls %u ops %u %u ; match %u op %u ty %u cls %u ops %u %u\n", fi, r, in->op, in->ty, c,
                       in->op0, in->op1, dc, m->op, m->ty, ws->cls[dc], m->op0, m->op1);
                cen_dbg_tree(fn, ws, r, 0u);
                cen_dbg_tree(fn, ws, dc, 0u);
            }
        }
        if (da != UINT32_MAX)
        {
            tot->a_merged += 1u;
            tot->a_merged_phi += (c == CEN_C_PHI) ? 1u : 0u;
        }
        else if (folded || cen_sig_uniform(&ws->sig[r]))
        {
            if (getenv("CEN_DEBUG_FOLD") != NULL)
            {
                printf("FOLD fn %u row %u op %u ty %u ops %u %u (%u %u)\n", fi, r, in->op, in->ty, in->op0, in->op1,
                       fn->insts[in->op0].op, in->op1 < ni ? fn->insts[in->op1].op : 255u);
            }
            tot->fold_const += 1u;
        }
        else if (ds != UINT32_MAX)
        {
            tot->b_sig += 1u;
            tot->b_by_class[c] += 1u;
            if (dc == UINT32_MAX && getenv("CEN_DEBUG_B") != NULL)
            {
                const WfOptInst* const m = &fn->insts[ds];
                printf("BNOTC fn %u row %u op %u ty %u ops %u(op%u,ty%u) %u(op%u) ; match row %u op %u ty %u ops %u(op%u,ty%u) %u(op%u)\n", fi, r,
                       in->op, in->ty, in->op0, in->op0 < ni ? fn->insts[in->op0].op : 255u, in->op0 < ni ? fn->insts[in->op0].ty : 255u,
                       in->op1, in->op1 < ni ? fn->insts[in->op1].op : 255u, ds, m->op, m->ty, m->op0,
                       m->op0 < ni ? fn->insts[m->op0].op : 255u, m->op0 < ni ? fn->insts[m->op0].ty : 255u, m->op1,
                       m->op1 < ni ? fn->insts[m->op1].op : 255u);
            }
            if (dc != UINT32_MAX && getenv("CEN_DEBUG_C") != NULL)
            {
                printf("CHIT fn %u row %u cls %s commute %u identity %u matches row %u\n", fi, r, cen_class_names[c], dac != UINT32_MAX ? 1u : 0u,
                       cen_reaches(fn, r, dc, 0u) ? 1u : 0u, dc);
                cen_dbg_tree(fn, ws, r, 0u);
                cen_dbg_tree(fn, ws, dc, 0u);
            }
            if (dc != UINT32_MAX)
            {
                tot->c_exact += 1u;
                tot->c_by_class[c] += 1u;
                tot->c_commute += dac != UINT32_MAX ? 1u : 0u;
                if (dac == UINT32_MAX && cen_reaches(fn, r, dc, 0u))
                {
                    tot->c_identity += 1u;
                    tot->c_identity_by_class[c] += 1u;
                }
            }
        }
    }
}

static uint8_t* cen_read_file(const char* path, size_t* out_len)
{
    uint8_t* buf = NULL;
    *out_len = 0u;
    FILE* const fp = fopen(path, "rb");
    if (fp != NULL)
    {
        if (fseek(fp, 0, SEEK_END) == 0)
        {
            const long sz = ftell(fp);
            if (sz > 0 && fseek(fp, 0, SEEK_SET) == 0)
            {
                buf = (uint8_t*)malloc((size_t)sz);
                if (buf != NULL && fread(buf, 1u, (size_t)sz, fp) == (size_t)sz)
                {
                    *out_len = (size_t)sz;
                }
            }
        }
        fclose(fp);
    }
    return buf;
}

static double cen_pct(uint64_t a, uint64_t b)
{
    return b == 0u ? 0.0 : 100.0 * (double)a / (double)b;
}

int main(int argc, char** argv)
{
    const char* path = NULL;
    uint32_t iters = 0u;
    bool sig_only = false;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--dump") == 0 && i + 1 < argc)
        {
            path = argv[++i];
        }
        else if (strcmp(argv[i], "--sig-only") == 0)
        {
            sig_only = true;
        }
        else if (strcmp(argv[i], "--iters") == 0 && i + 1 < argc)
        {
            iters = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
    }
    size_t len = 0u;
    uint8_t* const buf = path != NULL ? cen_read_file(path, &len) : NULL;
    WfOptModule mod;
    if (buf == NULL || !wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u,
                                           32u * 1024u * 1024u, 131072u) || !wf_opt_load_bin(buf, len, &mod))
    {
        fprintf(stderr, "usage: census --dump FILE.wfir [--sig-only --iters N]\n");
        return 1;
    }
    CenWs ws;
    memset(&ws, 0, sizeof(ws));
    if (!wf_opt_ir_arena_init(&ws.scratch, 256u * 1024u * 1024u))
    {
        return 2;
    }
    int rc = 0;
    if (sig_only)
    {
        // Prepare every function once (dominator preorder, classes), then time the signature pass alone.
        typedef struct
        {
            uint32_t fi;
            uint32_t n;
            uint32_t* order;
            uint8_t* cls;
            uint32_t* bb_of;
        } Prep;
        Prep* const pp = calloc(mod.func_count, sizeof(Prep));
        uint32_t np = 0u;
        uint64_t rows = 0u;
        uint32_t maxi = 0u;
        for (uint32_t fi = 0u; fi < mod.func_count; fi += 1u)
        {
            WfOptDomTree dt;
            const WfOptFunc* const f = &mod.funcs[fi];
            if (f->inst_count != 0u && cen_prepare(f, &ws, &dt))
            {
                Prep* const q = &pp[np];
                q->fi = fi;
                q->n = ws.order_n;
                q->order = malloc((size_t)ws.order_n * 4u + 4u);
                q->cls = malloc((size_t)f->inst_count + 1u);
                q->bb_of = malloc((size_t)f->inst_count * 4u + 4u);
                memcpy(q->order, ws.order, (size_t)ws.order_n * 4u);
                memcpy(q->cls, ws.cls, f->inst_count);
                memcpy(q->bb_of, ws.bb_of, (size_t)f->inst_count * 4u);
                maxi = f->inst_count > maxi ? f->inst_count : maxi;
                rows += ws.order_n;
                np += 1u;
            }
        }
        __m512i* const sg = cen_xalloc((size_t)maxi * 64u);
        uint8_t* const dn = cen_xalloc((size_t)maxi);
        uint64_t h = 0u;
        struct timespec t0;
        struct timespec t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (uint32_t it = 0u; it < iters; it += 1u)
        {
            for (uint32_t k = 0u; k < np; k += 1u)
            {
                h += cen_sig_pass(&mod.funcs[pp[k].fi], pp[k].order, pp[k].n, pp[k].cls, pp[k].bb_of, sg, dn, cen_mix(UINT64_C(0xF00D) + pp[k].fi));
            }
        }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        const double ns = (double)(t1.tv_sec - t0.tv_sec) * 1e9 + (double)(t1.tv_nsec - t0.tv_nsec);
        printf("SIG_ONLY\tfunctions\t%u\trows\t%llu\titers\t%u\tns_per_row\t%.3f\tcheck\t%llu\n", np, (unsigned long long)rows,
               iters, iters == 0u ? 0.0 : ns / ((double)rows * iters), (unsigned long long)h);
    }
    else
    {
        CenTotals tot;
        memset(&tot, 0, sizeof(tot));
        for (uint32_t fi = 0u; fi < mod.func_count; fi += 1u)
        {
            cen_function(&mod, fi, &ws, &tot);
        }
        const uint64_t L = tot.live_rows;
        printf("CENSUS\tdump\t%s\n", path);
        printf("CENSUS\tfunctions\t%llu\n", (unsigned long long)tot.fns);
        printf("CENSUS\trows\t%llu\n", (unsigned long long)tot.rows);
        printf("CENSUS\tunreachable_rows\t%llu\n", (unsigned long long)tot.unreachable_rows);
        printf("CENSUS\tlive_rows\t%llu\n", (unsigned long long)L);
        printf("CENSUS\tlive_pure\t%llu\t%.3f%%\n", (unsigned long long)tot.live_pure, cen_pct(tot.live_pure, L));
        printf("CENSUS\tlive_pure_nonconst\t%llu\t%.3f%%\n", (unsigned long long)tot.live_pure_nonconst, cen_pct(tot.live_pure_nonconst, L));
        printf("CENSUS\ta_merged_const\t%llu\t%.3f%%\n", (unsigned long long)tot.a_merged_const, cen_pct(tot.a_merged_const, L));
        printf("CENSUS\ta_merged\t%llu\t%.3f%%\n", (unsigned long long)tot.a_merged, cen_pct(tot.a_merged, L));
        printf("CENSUS\ta_merged_phi\t%llu\t%.3f%%\n", (unsigned long long)tot.a_merged_phi, cen_pct(tot.a_merged_phi, L));
        printf("CENSUS\tfold_const\t%llu\t%.3f%%\n", (unsigned long long)tot.fold_const, cen_pct(tot.fold_const, L));
        printf("CENSUS\tb_sig\t%llu\t%.3f%%\n", (unsigned long long)tot.b_sig, cen_pct(tot.b_sig, L));
        printf("CENSUS\tc_exact\t%llu\t%.3f%%\n", (unsigned long long)tot.c_exact, cen_pct(tot.c_exact, L));
        printf("CENSUS\tc_commute_only\t%llu\t%.3f%%\n", (unsigned long long)tot.c_commute, cen_pct(tot.c_commute, L));
        printf("CENSUS\tc_beyond_commute\t%llu\t%.3f%%\n", (unsigned long long)(tot.c_exact - tot.c_commute), cen_pct(tot.c_exact - tot.c_commute, L));
        printf("CENSUS\tc_identity\t%llu\t%.3f%%\n", (unsigned long long)tot.c_identity, cen_pct(tot.c_identity, L));
        printf("CENSUS\tc_algebraic_duplicate\t%llu\t%.3f%%\n", (unsigned long long)(tot.c_exact - tot.c_commute - tot.c_identity),
               cen_pct(tot.c_exact - tot.c_commute - tot.c_identity, L));
        printf("CENSUS\tb_minus_c\t%llu\t%.3f%%\n", (unsigned long long)(tot.b_sig - tot.c_exact), cen_pct(tot.b_sig - tot.c_exact, L));
        printf("CENSUS\tcanon_without_sig\t%llu\n", (unsigned long long)tot.canon_without_sig);
        printf("CENSUS\tchain_cap_hits\t%llu\n", (unsigned long long)tot.chain_cap_hits);
        printf("CENSUS\tpoly_bail\t%llu\n", (unsigned long long)tot.poly_bail);
        printf("CENSUS\tlive_loads\t%llu\t%.3f%%\n", (unsigned long long)tot.live_loads, cen_pct(tot.live_loads, L));
        printf("CENSUS\tlive_loads_from_alloca\t%llu\t%.3f%%\n", (unsigned long long)tot.live_loads_alloca, cen_pct(tot.live_loads_alloca, L));
        printf("CENSUS\tsig_mixed_rows\t%llu\n", (unsigned long long)tot.sig_hash_rows);
        for (uint32_t c = 0u; c < 24u; c += 1u)
        {
            if (tot.class_rows[c] != 0u || tot.b_by_class[c] != 0u)
            {
                printf("CLASS\t%s\tlive\t%llu\tb\t%llu\tc\t%llu\tc_identity\t%llu\n", cen_class_names[c], (unsigned long long)tot.class_rows[c],
                       (unsigned long long)tot.b_by_class[c], (unsigned long long)tot.c_by_class[c], (unsigned long long)tot.c_identity_by_class[c]);
            }
        }
        rc = tot.canon_without_sig == 0u ? 0 : 3;
    }
    return rc;
}
