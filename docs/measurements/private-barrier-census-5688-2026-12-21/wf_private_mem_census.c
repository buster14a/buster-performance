// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// buster#5688's census: a private barrier class for locals whose address never leaves the function.
// Reads WFIRBIN1 dumps (wf_opt_b1_test --dump-bin) and counts, per module:
//   1. ALLOCAs by tier (escaping, private by the issue's rule), their bytes, private objects per function;
//   2. loads from private objects that a dominating same-object store forwards: under the plan as written (one
//      barrier stream, scheme A) or only with the private tier (scheme B), split by what lies between;
//   3. stores to private objects that nothing reads afterwards;
//   4. each count weighted by 10^min(loop depth, 4) (B2's wf_b2_loop_weight, exact depth from wf_b2_compute_exact_loop_depth).
// A one-off measurement: scalar, offline, no engine change. Build from a buster checkout:
//   clang -std=c17 -O2 -march=native -fno-strict-aliasing -Wall -Wextra -Wno-unused-function \
//     -I$BUSTER/src -I$BUSTER/tools/wavefront wf_private_mem_census.c -o wf_private_mem_census -lm
#include <buster/compiler/c_wavefront_opt_b2.h>
#include <buster/compiler/c_wavefront_opt_b2_soa.c>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CEN_NONE UINT32_MAX
#define CEN_TOP (UINT32_MAX - 1u)
#define CEN_CONFLICT (UINT32_MAX - 2u)

enum
{
    ESC_NONE = 0,
    ESC_CALL_ARG,
    ESC_STORED_VALUE,
    ESC_RET,
    ESC_PTRTOINT,
    ESC_MERGE,
    ESC_ICMP,
    ESC_VOLATILE_ATOMIC,
    ESC_OFFSET_OR_SIZE,
    ESC_OTHER,
    ESC_COUNT,
};

static const char* const esc_names[ESC_COUNT] = {
    "private", "call argument", "stored as a value", "returned", "ptrtoint", "phi/select merge with another pointer",
    "icmp operand", "volatile/atomic access", "used as an offset/size/value operand", "other use",
};

typedef struct CenStats CenStats;
struct CenStats
{
    uint64_t funcs;
    uint64_t funcs_with_alloca;
    uint64_t funcs_with_private;
    uint64_t funcs_private_over_64;
    uint64_t private_in_funcs_over_64;
    uint64_t max_private_per_fn;
    char max_private_fn[128];
    uint64_t funcs_skipped_global;
    uint64_t allocas;
    uint64_t allocas_dynamic;
    uint64_t allocas_unused;
    uint64_t esc_reason[ESC_COUNT];
    uint64_t private_lenient;
    uint64_t private_addressed;
    uint64_t private_whole_agg;
    uint64_t loads_private_whole_scalar[2];
    uint64_t max_addressed_per_fn;
    char max_addressed_fn[128];
    uint64_t funcs_addressed_over_64;
    uint64_t addressed_in_funcs_over_64;
    uint64_t bytes_private_addressed;
    uint64_t loads_private_addr[2];
    uint64_t fwd_priv_tier_addr[2];
    uint64_t fwd_priv_plan_addr[2];
    uint64_t stores_private_dead_addr[2];
    uint64_t bytes_private;
    uint64_t bytes_escaping;
    uint64_t size_hist_private[6];
    uint64_t size_hist_escaping[6];
    // Loads: all, from private objects, from escaping allocas, from other memory.
    uint64_t loads_all[2];
    uint64_t loads_private[2];
    uint64_t loads_escaping[2];
    uint64_t loads_other[2];
    uint64_t loads_private_known_off[2];
    // Forwarding of loads from private objects.
    uint64_t fwd_priv_plan_local[2];
    uint64_t fwd_priv_plan_global[2];
    uint64_t fwd_priv_tier_local[2];
    uint64_t fwd_priv_tier_global[2];
    // Plan-as-written forwarding of every load (context).
    uint64_t fwd_all_plan_local[2];
    uint64_t fwd_all_plan_global[2];
    // What a tier-only load's store had between itself and the load, block-local cases only.
    uint64_t tier_only_local_call[2];
    uint64_t tier_only_local_store[2];
    // Stores.
    uint64_t stores_all[2];
    uint64_t stores_private[2];
    uint64_t stores_private_dead[2];
    uint64_t stores_private_dead_writeonly[2];
};

typedef struct CenTop CenTop;
struct CenTop
{
    uint64_t w_tier_only;
    uint64_t w_loads;
    uint64_t n_tier_only;
    uint32_t n_private;
    char name[96];
};

#define CEN_TOP_N 12u

// Per-function scratch, grown as needed.
typedef struct CenWork CenWork;
struct CenWork
{
    uint32_t cap_inst;
    uint32_t cap_block;
    uint32_t* obj;       // object (alloca index) a pointer value derives from, or CEN_NONE/CEN_TOP/CEN_CONFLICT
    uint32_t* root;      // root pointer value after stripping constant PTRADDs
    int64_t* off;        // constant offset from root
    uint8_t* off_known;  // root/off valid (root == v means unknown relation to anything else)
    int64_t* obj_off;    // offset from the object's ALLOCA, when obj_off_known
    uint8_t* obj_off_known;
    uint32_t* inst_bb;
    uint32_t* alloca_of; // alloca index -> inst
    uint8_t* esc;        // per alloca: escape reason (strict)
    uint8_t* esc_icmp;   // per alloca: escapes only through icmp
    uint8_t* addressed;  // per alloca: some access is not a whole-object load/store at the ALLOCA itself
    uint8_t* agg_access; // per alloca: some access is AGG_LOAD/AGG_STORE
    uint32_t* priv_idx;  // alloca index -> private ordinal or CEN_NONE
    uint32_t* rpo_order;
    uint32_t* rpo_num;
    uint32_t* depth;
    uint64_t* weight;
    // Store sites.
    uint32_t* site_inst;
    uint32_t* site_of_inst;
    uint32_t cap_site;
};

static void* cen_grow(void* p, size_t n, size_t elem)
{
    void* const q = realloc(p, n * elem);
    if (q == NULL)
    {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    return q;
}

static void cen_work_reserve(CenWork* w, uint32_t ni, uint32_t nb)
{
    if (ni > w->cap_inst)
    {
        const uint32_t c = ni + ni / 2u + 64u;
        w->obj = cen_grow(w->obj, c, sizeof(uint32_t));
        w->root = cen_grow(w->root, c, sizeof(uint32_t));
        w->off = cen_grow(w->off, c, sizeof(int64_t));
        w->off_known = cen_grow(w->off_known, c, 1u);
        w->obj_off = cen_grow(w->obj_off, c, sizeof(int64_t));
        w->obj_off_known = cen_grow(w->obj_off_known, c, 1u);
        w->inst_bb = cen_grow(w->inst_bb, c, sizeof(uint32_t));
        w->alloca_of = cen_grow(w->alloca_of, c, sizeof(uint32_t));
        w->esc = cen_grow(w->esc, c, 1u);
        w->esc_icmp = cen_grow(w->esc_icmp, c, 1u);
        w->addressed = cen_grow(w->addressed, c, 1u);
        w->agg_access = cen_grow(w->agg_access, c, 1u);
        w->priv_idx = cen_grow(w->priv_idx, c, sizeof(uint32_t));
        w->site_of_inst = cen_grow(w->site_of_inst, c, sizeof(uint32_t));
        w->site_inst = cen_grow(w->site_inst, c, sizeof(uint32_t));
        w->cap_inst = c;
    }
    if (nb > w->cap_block)
    {
        const uint32_t c = nb + nb / 2u + 64u;
        w->rpo_order = cen_grow(w->rpo_order, c, sizeof(uint32_t));
        w->rpo_num = cen_grow(w->rpo_num, c, sizeof(uint32_t));
        w->depth = cen_grow(w->depth, c, sizeof(uint32_t));
        w->weight = cen_grow(w->weight, c, sizeof(uint64_t));
        w->cap_block = c;
    }
}

static int64_t cen_sext(uint8_t ty, uint64_t v)
{
    int64_t r = (int64_t)v;
    switch (ty)
    {
        case WF_IR_TY_I1: r = (int64_t)(v & 1u); break;
        case WF_IR_TY_I8: r = (int64_t)(int8_t)(uint8_t)v; break;
        case WF_IR_TY_I16: r = (int64_t)(int16_t)(uint16_t)v; break;
        case WF_IR_TY_I32: r = (int64_t)(int32_t)(uint32_t)v; break;
        default: break;
    }
    return r;
}

static bool cen_is_iconst(const WfOptFunc* fn, uint32_t v, int64_t* out)
{
    bool r = false;
    if (v < fn->inst_count && fn->insts[v].op == WF_IR_OP_ICONST)
    {
        *out = cen_sext(fn->insts[v].ty, fn->aux[v].imm_u64);
        r = true;
    }
    return r;
}

static uint32_t cen_size_bucket(uint64_t s)
{
    uint32_t b = 5u;
    if (s <= 8u)
    {
        b = 0u;
    }
    else if (s <= 16u)
    {
        b = 1u;
    }
    else if (s <= 64u)
    {
        b = 2u;
    }
    else if (s <= 256u)
    {
        b = 3u;
    }
    else if (s <= 4096u)
    {
        b = 4u;
    }
    return b;
}

static void cen_escape(CenWork* w, uint32_t o, uint8_t reason)
{
    if (o < CEN_CONFLICT && w->esc[o] == ESC_NONE)
    {
        w->esc[o] = reason;
    }
}

// Meet of a phi/select operand into the running object; returns the new object.
static uint32_t cen_meet(CenWork* w, uint32_t cur, uint32_t x)
{
    uint32_t r = cur;
    if (x == CEN_TOP)
    {
        r = cur;
    }
    else if (cur == CEN_TOP)
    {
        r = x;
    }
    else if (cur != x)
    {
        cen_escape(w, cur, ESC_MERGE);
        cen_escape(w, x, ESC_MERGE);
        r = CEN_CONFLICT;
    }
    return r;
}

static bool cen_op_is_call(uint8_t op)
{
    return op == WF_IR_OP_CALL || op == WF_IR_OP_CALL_IND || op == WF_IR_OP_CALL_HELPER;
}

// Ops that write memory nobody can name (calls, asm, fences, atomics, va_*): barriers for scheme A.
static bool cen_op_is_opaque_barrier(const WfOptInst* in)
{
    const uint8_t op = in->op;
    bool r = cen_op_is_call(op) || op == WF_IR_OP_INLINE_ASM || op == WF_IR_OP_FENCE || op == WF_IR_OP_ATOMIC_LOAD ||
             op == WF_IR_OP_ATOMIC_STORE || op == WF_IR_OP_ATOMIC_RMW || op == WF_IR_OP_ATOMIC_CAS ||
             op == WF_IR_OP_VA_START || op == WF_IR_OP_VA_ARG || op == WF_IR_OP_VA_COPY || op == WF_IR_OP_VA_END;
    if ((op == WF_IR_OP_LOAD || op == WF_IR_OP_STORE || op == WF_IR_OP_AGG_LOAD || op == WF_IR_OP_AGG_STORE ||
         op == WF_IR_OP_MEMCPY || op == WF_IR_OP_MEMMOVE || op == WF_IR_OP_MEMSET) &&
        (in->flags & BUSTER_WF_IR_F_VOLATILE) != 0u)
    {
        r = true;
    }
    return r;
}

static bool cen_is_write(uint8_t op)
{
    return op == WF_IR_OP_STORE || op == WF_IR_OP_AGG_STORE || op == WF_IR_OP_MEMCPY || op == WF_IR_OP_MEMMOVE ||
           op == WF_IR_OP_MEMSET;
}

static bool cen_is_load(uint8_t op)
{
    return op == WF_IR_OP_LOAD || op == WF_IR_OP_AGG_LOAD;
}

// Bytes a load or a write touches at op0 (0: unknown).
static uint64_t cen_access_size(const WfOptFunc* fn, uint32_t i)
{
    const WfOptInst* const in = &fn->insts[i];
    uint64_t s = 0u;
    int64_t c = 0;
    switch (in->op)
    {
        case WF_IR_OP_LOAD: s = wf_ir_type_bytes(in->ty); break;
        case WF_IR_OP_AGG_LOAD:
        case WF_IR_OP_AGG_STORE: s = wf_ir_aux_lo(fn->aux[i].imm_u64); break;
        case WF_IR_OP_STORE: s = in->op1 < fn->inst_count ? wf_ir_type_bytes(fn->insts[in->op1].ty) : 0u; break;
        case WF_IR_OP_MEMCPY:
        case WF_IR_OP_MEMMOVE:
        case WF_IR_OP_MEMSET:
            if (cen_is_iconst(fn, in->op2, &c) && c > 0)
            {
                s = (uint64_t)c;
            }
            break;
        default: break;
    }
    return s;
}

// Pass 1: provenance (object, root, offsets) to a fixpoint over phis and selects, then the escape test.
static void cen_provenance(const WfOptFunc* fn, CenWork* w, uint32_t n_alloca)
{
    const uint32_t ni = fn->inst_count;
    uint32_t next_alloca = 0u;
    for (uint32_t i = 0u; i < ni; i += 1u)
    {
        const uint8_t op = fn->insts[i].op;
        w->obj[i] = (op == WF_IR_OP_PHI || op == WF_IR_OP_PHI2 || op == WF_IR_OP_SELECT) ? CEN_TOP : CEN_NONE;
        w->root[i] = i;
        w->off[i] = 0;
        w->off_known[i] = 1u;
        w->obj_off[i] = 0;
        w->obj_off_known[i] = 0u;
        if (op == WF_IR_OP_ALLOCA)
        {
            w->obj[i] = next_alloca;
            w->obj_off_known[i] = 1u;
            next_alloca += 1u;
        }
    }
    memset(w->esc, 0, n_alloca);
    memset(w->esc_icmp, 0, n_alloca);
    memset(w->addressed, 0, n_alloca);
    memset(w->agg_access, 0, n_alloca);
    bool changed = true;
    uint32_t rounds = 0u;
    while (changed && rounds < 64u)
    {
        changed = false;
        rounds += 1u;
        for (uint32_t i = 0u; i < ni; i += 1u)
        {
            const WfOptInst* const in = &fn->insts[i];
            uint32_t o = w->obj[i];
            if (in->op == WF_IR_OP_ALLOCA)
            {
                // obj set by the caller's numbering; keep it.
            }
            else if (in->op == WF_IR_OP_PTRADD)
            {
                const uint32_t b = in->op0;
                int64_t c = 0;
                o = b < ni ? w->obj[b] : CEN_NONE;
                if (o == CEN_TOP)
                {
                    o = CEN_TOP;
                }
                if (b < ni && cen_is_iconst(fn, in->op1, &c))
                {
                    w->root[i] = w->root[b];
                    w->off[i] = w->off[b] + c;
                    w->obj_off[i] = w->obj_off[b] + c;
                    w->obj_off_known[i] = w->obj_off_known[b];
                }
                else
                {
                    w->root[i] = i;
                    w->off[i] = 0;
                    w->obj_off_known[i] = 0u;
                }
            }
            else if (in->op == WF_IR_OP_PHI2 || in->op == WF_IR_OP_PHI || in->op == WF_IR_OP_SELECT)
            {
                uint32_t m = CEN_TOP;
                bool same_off = true;
                int64_t first_off = 0;
                bool have_off = false;
                uint32_t cnt = 0u;
                uint32_t args[3];
                const uint32_t* list = args;
                if (in->op == WF_IR_OP_PHI2)
                {
                    args[0] = in->op0;
                    args[1] = in->op1;
                    cnt = 2u;
                }
                else if (in->op == WF_IR_OP_SELECT)
                {
                    args[0] = in->op1;
                    args[1] = in->op2;
                    cnt = 2u;
                }
                else
                {
                    list = fn->phi_args + wf_ir_aux_lo(fn->aux[i].imm_u64);
                    cnt = wf_ir_aux_hi(fn->aux[i].imm_u64);
                }
                for (uint32_t k = 0u; k < cnt; k += 1u)
                {
                    const uint32_t a = list[k];
                    const uint32_t x = a < ni ? w->obj[a] : CEN_NONE;
                    m = cen_meet(w, m, x);
                    if (a < ni && x != CEN_TOP)
                    {
                        if (!w->obj_off_known[a])
                        {
                            same_off = false;
                        }
                        else if (!have_off)
                        {
                            first_off = w->obj_off[a];
                            have_off = true;
                        }
                        else if (first_off != w->obj_off[a])
                        {
                            same_off = false;
                        }
                    }
                }
                o = m;
                const uint8_t ok = (uint8_t)(o < CEN_CONFLICT && same_off && have_off);
                if (ok != w->obj_off_known[i] || (ok && w->obj_off[i] != first_off))
                {
                    changed = true;
                }
                w->obj_off_known[i] = ok;
                w->obj_off[i] = first_off;
            }
            else
            {
                o = CEN_NONE;
            }
            if (o != w->obj[i])
            {
                w->obj[i] = o;
                changed = true;
            }
        }
    }
    // A phi still at TOP feeds only itself: no object.
    for (uint32_t i = 0u; i < ni; i += 1u)
    {
        if (w->obj[i] == CEN_TOP)
        {
            w->obj[i] = CEN_NONE;
        }
    }
    // Escape test: every use of a derived value must be an address operand.
    for (uint32_t i = 0u; i < ni; i += 1u)
    {
        const WfOptInst* const in = &fn->insts[i];
        const uint8_t op = in->op;
        const bool vol = (in->flags & BUSTER_WF_IR_F_VOLATILE) != 0u;
        if ((cen_is_load(op) || op == WF_IR_OP_STORE || op == WF_IR_OP_AGG_STORE) && in->op0 < ni &&
            w->obj[in->op0] < CEN_CONFLICT)
        {
            const uint32_t k = w->obj[in->op0];
            const bool whole = fn->insts[in->op0].op == WF_IR_OP_ALLOCA &&
                               cen_access_size(fn, i) == wf_ir_aux_lo(fn->aux[in->op0].imm_u64);
            if (!whole)
            {
                w->addressed[k] = 1u;
            }
            if (op == WF_IR_OP_AGG_LOAD || op == WF_IR_OP_AGG_STORE)
            {
                w->agg_access[k] = 1u;
            }
        }
        else if (op == WF_IR_OP_MEMCPY || op == WF_IR_OP_MEMMOVE || op == WF_IR_OP_MEMSET)
        {
            if (in->op0 < ni && w->obj[in->op0] < CEN_CONFLICT)
            {
                w->addressed[w->obj[in->op0]] = 1u;
            }
            if (op != WF_IR_OP_MEMSET && in->op1 < ni && w->obj[in->op1] < CEN_CONFLICT)
            {
                w->addressed[w->obj[in->op1]] = 1u;
            }
        }
#define CEN_USE(v, reason)                                                                   \
    do                                                                                       \
    {                                                                                        \
        const uint32_t cen_v = (v);                                                          \
        if (cen_v < ni && w->obj[cen_v] < CEN_CONFLICT)                                      \
        {                                                                                    \
            cen_escape(w, w->obj[cen_v], (uint8_t)(reason));                                 \
        }                                                                                    \
    } while (0)
        switch (op)
        {
            case WF_IR_OP_NOP:
            case WF_IR_OP_PARAM:
            case WF_IR_OP_ICONST:
            case WF_IR_OP_FCONST:
            case WF_IR_OP_SYMADDR:
            case WF_IR_OP_BLOCKADDR:
            case WF_IR_OP_UNDEF:
            case WF_IR_OP_FENCE:
            case WF_IR_OP_UNREACHABLE:
            case WF_IR_OP_BR:
            case WF_IR_OP_INLINE_ASM:
            case WF_IR_OP_PHI2:
            case WF_IR_OP_PHI:
                break;
            case WF_IR_OP_ALLOCA:
                if (in->op0 != BUSTER_WF_IR_VAL_NONE)
                {
                    CEN_USE(in->op0, ESC_OFFSET_OR_SIZE);
                }
                break;
            case WF_IR_OP_SELECT:
                CEN_USE(in->op0, ESC_OTHER);
                break;
            case WF_IR_OP_PTRADD:
                CEN_USE(in->op1, ESC_OFFSET_OR_SIZE);
                break;
            case WF_IR_OP_LOAD:
            case WF_IR_OP_AGG_LOAD:
                if (vol)
                {
                    CEN_USE(in->op0, ESC_VOLATILE_ATOMIC);
                }
                break;
            case WF_IR_OP_STORE:
            case WF_IR_OP_AGG_STORE:
                if (vol)
                {
                    CEN_USE(in->op0, ESC_VOLATILE_ATOMIC);
                }
                CEN_USE(in->op1, ESC_STORED_VALUE);
                break;
            case WF_IR_OP_MEMCPY:
            case WF_IR_OP_MEMMOVE:
                if (vol)
                {
                    CEN_USE(in->op0, ESC_VOLATILE_ATOMIC);
                    CEN_USE(in->op1, ESC_VOLATILE_ATOMIC);
                }
                CEN_USE(in->op2, ESC_OFFSET_OR_SIZE);
                break;
            case WF_IR_OP_MEMSET:
                if (vol)
                {
                    CEN_USE(in->op0, ESC_VOLATILE_ATOMIC);
                }
                CEN_USE(in->op1, ESC_OFFSET_OR_SIZE);
                CEN_USE(in->op2, ESC_OFFSET_OR_SIZE);
                break;
            case WF_IR_OP_ATOMIC_LOAD:
            case WF_IR_OP_ATOMIC_STORE:
            case WF_IR_OP_ATOMIC_RMW:
            case WF_IR_OP_ATOMIC_CAS:
            case WF_IR_OP_LOAD_ALIGNED_PAGE:
                CEN_USE(in->op0, ESC_VOLATILE_ATOMIC);
                if (op != WF_IR_OP_ATOMIC_LOAD)
                {
                    CEN_USE(in->op1, ESC_STORED_VALUE);
                }
                if (op == WF_IR_OP_ATOMIC_CAS || op == WF_IR_OP_LOAD_ALIGNED_PAGE)
                {
                    CEN_USE(in->op2, ESC_STORED_VALUE);
                }
                break;
            case WF_IR_OP_ICMP:
                if (in->op0 < ni && w->obj[in->op0] < CEN_CONFLICT)
                {
                    w->esc_icmp[w->obj[in->op0]] = 1u;
                }
                if (in->op1 < ni && w->obj[in->op1] < CEN_CONFLICT)
                {
                    w->esc_icmp[w->obj[in->op1]] = 1u;
                }
                CEN_USE(in->op0, ESC_ICMP);
                CEN_USE(in->op1, ESC_ICMP);
                break;
            case WF_IR_OP_PTRTOINT:
                CEN_USE(in->op0, ESC_PTRTOINT);
                break;
            case WF_IR_OP_RET:
                if (in->op0 != BUSTER_WF_IR_VAL_NONE)
                {
                    CEN_USE(in->op0, ESC_RET);
                }
                break;
            case WF_IR_OP_CALL:
            case WF_IR_OP_CALL_HELPER:
            case WF_IR_OP_CALL_IND:
            {
                if (op == WF_IR_OP_CALL_IND)
                {
                    CEN_USE(in->op0, ESC_CALL_ARG);
                }
                const uint32_t aoff = wf_ir_aux_lo(fn->aux[i].imm_u64);
                const uint32_t acnt = wf_ir_aux_hi(fn->aux[i].imm_u64);
                for (uint32_t k = 0u; k < acnt; k += 1u)
                {
                    CEN_USE(fn->call_args[aoff + k], ESC_CALL_ARG);
                }
                break;
            }
            case WF_IR_OP_COND_BR:
            case WF_IR_OP_BR_TABLE:
            case WF_IR_OP_INDIRECT_BR:
                CEN_USE(in->op0, ESC_OTHER);
                break;
            case WF_IR_OP_VA_START:
            case WF_IR_OP_VA_END:
            case WF_IR_OP_VA_ARG:
                CEN_USE(in->op0, ESC_OTHER);
                break;
            case WF_IR_OP_FMA:
                CEN_USE(in->op0, ESC_OTHER);
                CEN_USE(in->op1, ESC_OTHER);
                CEN_USE(in->op2, ESC_OTHER);
                break;
            case WF_IR_OP_NEG:
            case WF_IR_OP_NOT:
            case WF_IR_OP_I128_LO:
            case WF_IR_OP_I128_HI:
            case WF_IR_OP_FNEG:
            case WF_IR_OP_TRUNC:
            case WF_IR_OP_ZEXT:
            case WF_IR_OP_SEXT:
            case WF_IR_OP_FPTRUNC:
            case WF_IR_OP_FPEXT:
            case WF_IR_OP_SITOFP:
            case WF_IR_OP_UITOFP:
            case WF_IR_OP_FPTOSI:
            case WF_IR_OP_FPTOUI:
            case WF_IR_OP_INTTOPTR:
            case WF_IR_OP_BITCAST:
            case WF_IR_OP_VBROADCAST:
            case WF_IR_OP_VEXTRACT_LANE:
                CEN_USE(in->op0, ESC_OTHER);
                break;
            default:
                // Binary value ops (arith, fcmp, va_copy, vinsert, i128_make).
                CEN_USE(in->op0, ESC_OTHER);
                CEN_USE(in->op1, ESC_OTHER);
                break;
        }
#undef CEN_USE
    }
}

typedef struct CenSite CenSite;
struct CenSite
{
    uint32_t inst;
    uint32_t root;    // scheme A key
    int64_t off;
    uint64_t size;
    uint32_t obj;     // private object or CEN_NONE (scheme B key with obj_off)
    int64_t obj_off;
    uint8_t obj_off_known;
};

static bool cen_overlap(int64_t a, uint64_t as, int64_t b, uint64_t bs)
{
    return !(a + (int64_t)as <= b || b + (int64_t)bs <= a);
}

// Scheme A kill for a write: everything except same-root sites provably disjoint.
static uint32_t cen_kill_a(uint32_t* act, uint32_t n, const CenSite* sites, uint32_t root, int64_t off, uint64_t size,
                           bool known)
{
    uint32_t m = 0u;
    for (uint32_t k = 0u; k < n; k += 1u)
    {
        const CenSite* const s = &sites[act[k]];
        const bool keep = known && size != 0u && s->root == root && !cen_overlap(s->off, s->size, off, size);
        if (keep)
        {
            act[m] = act[k];
            m += 1u;
        }
    }
    return m;
}

// Scheme B kill for a write to private object o: its overlapping sites (all of them when the offset is unknown).
static uint32_t cen_kill_b(uint32_t* act, uint32_t n, const CenSite* sites, uint32_t o, int64_t off, uint64_t size,
                           bool known)
{
    uint32_t m = 0u;
    for (uint32_t k = 0u; k < n; k += 1u)
    {
        const CenSite* const s = &sites[act[k]];
        const bool kill = s->obj == o && (!known || size == 0u || !s->obj_off_known || cen_overlap(s->obj_off, s->size, off, size));
        if (!kill)
        {
            act[m] = act[k];
            m += 1u;
        }
    }
    return m;
}

typedef struct CenFlow CenFlow;
struct CenFlow
{
    uint32_t nsites;
    uint32_t words;
    uint64_t* out;     // per block, words each
    uint8_t* visited;
    uint32_t* act;     // active list scratch (nsites)
    uint64_t* tmp;     // words
};

// Simulates block b on its IN set for scheme (0 = A, 1 = B). When classify, counts loads.
// Returns the active count; act holds the OUT set.
typedef struct CenBlockCtx CenBlockCtx;
struct CenBlockCtx
{
    const WfOptFunc* fn;
    CenWork* w;
    const CenSite* sites;
    uint32_t* site_of_inst;
    uint32_t n_alloca;
};

static uint32_t cen_sim_block(const CenBlockCtx* c, uint32_t b, int scheme, uint32_t* act, uint32_t n,
                              uint8_t* hit_out, uint8_t* hit_local_out, uint8_t* between_out)
{
    const WfOptFunc* const fn = c->fn;
    CenWork* const w = c->w;
    const WfOptBlock* const blk = &fn->blocks[b];
    // Block-local tracking: which active sites were generated in this block, and what lies between since.
    for (uint32_t i = blk->inst_off; i < blk->inst_off + blk->inst_count; i += 1u)
    {
        const WfOptInst* const in = &fn->insts[i];
        const uint8_t op = in->op;
        if (cen_is_load(op) && hit_out != NULL)
        {
            const uint32_t a = in->op0;
            const uint64_t size = cen_access_size(fn, i);
            uint8_t hit = 0u;
            uint8_t local = 0u;
            if (a < fn->inst_count && size != 0u && (in->flags & BUSTER_WF_IR_F_VOLATILE) == 0u)
            {
                for (uint32_t k = 0u; k < n && !hit; k += 1u)
                {
                    const CenSite* const s = &c->sites[act[k]];
                    bool match = false;
                    if (scheme == 0)
                    {
                        match = s->root == w->root[a] && s->off == w->off[a] && s->size == size;
                    }
                    else
                    {
                        match = s->obj != CEN_NONE && s->obj == w->obj[a] && w->obj_off_known[a] && s->obj_off_known &&
                                s->obj_off == w->obj_off[a] && s->size == size;
                    }
                    if (match)
                    {
                        hit = 1u;
                        local = (uint8_t)(w->inst_bb[s->inst] == b && s->inst < i);
                        if (between_out != NULL && local)
                        {
                            uint8_t bt = 0u;
                            for (uint32_t j = s->inst + 1u; j < i; j += 1u)
                            {
                                const WfOptInst* const jn = &fn->insts[j];
                                if (cen_op_is_call(jn->op) || cen_op_is_opaque_barrier(jn))
                                {
                                    bt |= 1u;
                                }
                                else if (cen_is_write(jn->op))
                                {
                                    bt |= 2u;
                                }
                            }
                            between_out[i - blk->inst_off] = bt;
                        }
                    }
                }
            }
            hit_out[i - blk->inst_off] = hit;
            if (hit_local_out != NULL)
            {
                hit_local_out[i - blk->inst_off] = local;
            }
        }
        if (scheme == 0)
        {
            if (cen_op_is_opaque_barrier(in))
            {
                n = 0u;
            }
            else if (cen_is_write(op))
            {
                const uint32_t a = in->op0;
                const uint64_t size = cen_access_size(fn, i);
                const bool known = a < fn->inst_count;
                n = cen_kill_a(act, n, c->sites, known ? w->root[a] : CEN_NONE, known ? w->off[a] : 0, size, known);
            }
        }
        else if (cen_is_write(op))
        {
            const uint32_t a = in->op0;
            if (a < fn->inst_count && w->obj[a] < CEN_CONFLICT && w->priv_idx[w->obj[a]] != CEN_NONE)
            {
                n = cen_kill_b(act, n, c->sites, w->obj[a], w->obj_off[a], cen_access_size(fn, i), w->obj_off_known[a] != 0u);
            }
        }
        const uint32_t site = c->site_of_inst[i];
        if (site != CEN_NONE && (scheme == 0 || c->sites[site].obj != CEN_NONE))
        {
            act[n] = site;
            n += 1u;
        }
    }
    return n;
}

static void cen_set_from_list(uint64_t* bits, uint32_t words, const uint32_t* act, uint32_t n)
{
    memset(bits, 0, (size_t)words * 8u);
    for (uint32_t k = 0u; k < n; k += 1u)
    {
        bits[act[k] >> 6] |= UINT64_C(1) << (act[k] & 63u);
    }
}

static uint32_t cen_list_from_set(const uint64_t* bits, uint32_t words, uint32_t* act)
{
    uint32_t n = 0u;
    for (uint32_t wd = 0u; wd < words; wd += 1u)
    {
        uint64_t x = bits[wd];
        while (x != 0u)
        {
            act[n] = wd * 64u + (uint32_t)__builtin_ctzll(x);
            n += 1u;
            x &= x - 1u;
        }
    }
    return n;
}

// IN[b] = intersection of visited preds' OUT; returns false when no pred is visited (entry or unreached so far).
static bool cen_in_set(const WfOptFunc* fn, const CenFlow* f, uint32_t b, uint64_t* in)
{
    bool any = false;
    const WfOptBlock* const blk = &fn->blocks[b];
    if (b != 0u)
    {
        for (uint32_t p = 0u; p < blk->pred_count; p += 1u)
        {
            const uint32_t pb = fn->preds[blk->pred_off + p];
            if (pb < fn->block_count && f->visited[pb])
            {
                const uint64_t* const po = f->out + (size_t)pb * f->words;
                if (!any)
                {
                    memcpy(in, po, (size_t)f->words * 8u);
                    any = true;
                }
                else
                {
                    for (uint32_t wd = 0u; wd < f->words; wd += 1u)
                    {
                        in[wd] &= po[wd];
                    }
                }
            }
        }
    }
    if (!any)
    {
        memset(in, 0, (size_t)f->words * 8u);
    }
    return any;
}

static void cen_flow_solve(const CenBlockCtx* c, CenFlow* f, int scheme, const CenWork* w)
{
    const WfOptFunc* const fn = c->fn;
    memset(f->visited, 0, fn->block_count);
    bool changed = true;
    uint32_t rounds = 0u;
    uint32_t rpo_count = 0u;
    for (uint32_t b = 0u; b < fn->block_count; b += 1u)
    {
        rpo_count += w->rpo_num[b] != UINT32_MAX ? 1u : 0u;
    }
    while (changed && rounds < 1000u)
    {
        changed = false;
        rounds += 1u;
        for (uint32_t ri = 0u; ri < rpo_count; ri += 1u)
        {
            const uint32_t b = w->rpo_order[ri];
            (void)cen_in_set(fn, f, b, f->tmp);
            uint32_t n = cen_list_from_set(f->tmp, f->words, f->act);
            n = cen_sim_block(c, b, scheme, f->act, n, NULL, NULL, NULL);
            cen_set_from_list(f->tmp, f->words, f->act, n);
            uint64_t* const o = f->out + (size_t)b * f->words;
            if (!f->visited[b] || memcmp(o, f->tmp, (size_t)f->words * 8u) != 0)
            {
                memcpy(o, f->tmp, (size_t)f->words * 8u);
                f->visited[b] = 1u;
                changed = true;
            }
        }
    }
}

static void cen_top_insert(CenTop* top, const CenTop* t)
{
    for (uint32_t k = 0u; k < CEN_TOP_N; k += 1u)
    {
        if (t->w_tier_only > top[k].w_tier_only)
        {
            memmove(&top[k + 1u], &top[k], (CEN_TOP_N - 1u - k) * sizeof(CenTop));
            top[k] = *t;
            break;
        }
    }
}

static void cen_func(const WfOptModule* mod, uint32_t fi, CenWork* w, CenStats* st, WfOptIrArena* arena, CenTop* top,
                     size_t flow_cap_bytes)
{
    const WfOptFunc* const fn = &mod->funcs[fi];
    const uint32_t ni = fn->inst_count;
    const uint32_t nb = fn->block_count;
    st->funcs += 1u;
    cen_work_reserve(w, ni + 1u, nb + 1u);
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        const WfOptBlock* const blk = &fn->blocks[b];
        for (uint32_t i = blk->inst_off; i < blk->inst_off + blk->inst_count; i += 1u)
        {
            w->inst_bb[i] = b;
        }
    }
    // Loop depth and weights, as B2 computes them.
    arena->used = 0u;
    uint32_t rpo_count = 0u;
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        w->rpo_num[b] = UINT32_MAX;
        w->depth[b] = 0u;
    }
    bool depth_ok = wf_b2_compute_rpo(arena, fn, w->rpo_order, w->rpo_num, &rpo_count);
    if (depth_ok && (fn->flags & BUSTER_WF_IR_FN_ACYCLIC) == 0u)
    {
        depth_ok = wf_b2_compute_exact_loop_depth(arena, fn, w->rpo_order, w->rpo_num, rpo_count, w->depth, NULL);
    }
    if (!depth_ok)
    {
        fprintf(stderr, "warning: loop depth failed in %s\n", wf_opt_mod_sym_name(mod, fn->sym_id));
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            w->depth[b] = 0u;
        }
    }
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        w->weight[b] = wf_b2_loop_weight(w->depth[b]);
    }
    // Number the ALLOCAs.
    uint32_t n_alloca = 0u;
    for (uint32_t i = 0u; i < ni; i += 1u)
    {
        if (fn->insts[i].op == WF_IR_OP_ALLOCA)
        {
            w->alloca_of[n_alloca] = i;
            n_alloca += 1u;
        }
    }
    cen_provenance(fn, w, n_alloca);

    // Tier classification.
    uint32_t n_private = 0u;
    uint32_t n_addressed = 0u;
    for (uint32_t k = 0u; k < n_alloca; k += 1u)
    {
        const uint32_t i = w->alloca_of[k];
        const WfOptInst* const in = &fn->insts[i];
        const uint64_t size = wf_ir_aux_lo(fn->aux[i].imm_u64);
        const bool dyn = in->op0 != BUSTER_WF_IR_VAL_NONE;
        st->allocas += 1u;
        st->allocas_dynamic += dyn ? 1u : 0u;
        uint8_t e = w->esc[k];
        if (dyn && e == ESC_NONE)
        {
            e = ESC_OFFSET_OR_SIZE;
            w->esc[k] = e;
        }
        st->esc_reason[e] += 1u;
        if (e == ESC_NONE)
        {
            w->priv_idx[k] = n_private;
            n_private += 1u;
            st->bytes_private += size;
            if (w->addressed[k])
            {
                st->private_addressed += 1u;
                st->bytes_private_addressed += size;
                n_addressed += 1u;
            }
            else if (w->agg_access[k])
            {
                st->private_whole_agg += 1u;
            }
            st->size_hist_private[cen_size_bucket(size)] += 1u;
        }
        else
        {
            w->priv_idx[k] = CEN_NONE;
            st->bytes_escaping += size;
            st->size_hist_escaping[cen_size_bucket(size)] += 1u;
        }
        if (e == ESC_NONE || (e == ESC_ICMP))
        {
            st->private_lenient += 1u;
        }
    }
    if (getenv("CEN_LIST") != NULL && n_private != 0u)
    {
        fprintf(stderr, "LIST\t%s\tprivate=%u\taddressed=%u\n", wf_opt_mod_sym_name(mod, fn->sym_id), n_private, n_addressed);
    }
    st->funcs_with_alloca += n_alloca != 0u ? 1u : 0u;
    st->funcs_with_private += n_private != 0u ? 1u : 0u;
    if (n_private > 64u)
    {
        st->funcs_private_over_64 += 1u;
        st->private_in_funcs_over_64 += n_private;
    }
    if (n_addressed > 64u)
    {
        st->funcs_addressed_over_64 += 1u;
        st->addressed_in_funcs_over_64 += n_addressed;
    }
    if (n_addressed > st->max_addressed_per_fn)
    {
        st->max_addressed_per_fn = n_addressed;
        snprintf(st->max_addressed_fn, sizeof(st->max_addressed_fn), "%s", wf_opt_mod_sym_name(mod, fn->sym_id));
    }
    if (n_private > st->max_private_per_fn)
    {
        st->max_private_per_fn = n_private;
        snprintf(st->max_private_fn, sizeof(st->max_private_fn), "%s", wf_opt_mod_sym_name(mod, fn->sym_id));
    }
    // Unused allocas.
    {
        // An ALLOCA no row names.
        uint8_t* const used = (uint8_t*)calloc(ni + 1u, 1u);
        for (uint32_t i = 0u; i < ni; i += 1u)
        {
            const WfOptInst* const in = &fn->insts[i];
            const uint8_t op = in->op;
            if (op == WF_IR_OP_PHI)
            {
                const uint32_t aoff = wf_ir_aux_lo(fn->aux[i].imm_u64);
                const uint32_t acnt = wf_ir_aux_hi(fn->aux[i].imm_u64);
                for (uint32_t k = 0u; k < acnt; k += 1u)
                {
                    const uint32_t v = fn->phi_args[aoff + k];
                    if (v < ni)
                    {
                        used[v] = 1u;
                    }
                }
            }
            else if (cen_op_is_call(op))
            {
                const uint32_t aoff = wf_ir_aux_lo(fn->aux[i].imm_u64);
                const uint32_t acnt = wf_ir_aux_hi(fn->aux[i].imm_u64);
                for (uint32_t k = 0u; k < acnt; k += 1u)
                {
                    const uint32_t v = fn->call_args[aoff + k];
                    if (v < ni)
                    {
                        used[v] = 1u;
                    }
                }
                if (op == WF_IR_OP_CALL_IND && in->op0 < ni)
                {
                    used[in->op0] = 1u;
                }
            }
            else if (op != WF_IR_OP_BR && op != WF_IR_OP_COND_BR && op != WF_IR_OP_BR_TABLE)
            {
                if (in->op0 < ni)
                {
                    used[in->op0] = 1u;
                }
                if (in->op1 < ni)
                {
                    used[in->op1] = 1u;
                }
                if (in->op2 < ni)
                {
                    used[in->op2] = 1u;
                }
            }
            else if (op == WF_IR_OP_COND_BR || op == WF_IR_OP_BR_TABLE)
            {
                if (in->op0 < ni)
                {
                    used[in->op0] = 1u;
                }
            }
        }
        for (uint32_t k = 0u; k < n_alloca; k += 1u)
        {
            st->allocas_unused += used[w->alloca_of[k]] ? 0u : 1u;
        }
        free(used);
    }

    // Store sites: every STORE/AGG_STORE with a known size.
    uint32_t nsites = 0u;
    CenSite* const sites = (CenSite*)malloc((size_t)(ni + 1u) * sizeof(CenSite));
    for (uint32_t i = 0u; i < ni; i += 1u)
    {
        w->site_of_inst[i] = CEN_NONE;
        const WfOptInst* const in = &fn->insts[i];
        if ((in->op == WF_IR_OP_STORE || in->op == WF_IR_OP_AGG_STORE) && (in->flags & BUSTER_WF_IR_F_VOLATILE) == 0u &&
            in->op0 < ni)
        {
            const uint64_t size = cen_access_size(fn, i);
            if (size != 0u)
            {
                const uint32_t a = in->op0;
                CenSite* const s = &sites[nsites];
                s->inst = i;
                s->root = w->root[a];
                s->off = w->off[a];
                s->size = size;
                s->obj = (w->obj[a] < CEN_CONFLICT && w->priv_idx[w->obj[a]] != CEN_NONE) ? w->obj[a] : CEN_NONE;
                s->obj_off = w->obj_off[a];
                s->obj_off_known = w->obj_off_known[a];
                w->site_of_inst[i] = nsites;
                nsites += 1u;
            }
        }
    }
    CenBlockCtx ctx;
    ctx.fn = fn;
    ctx.w = w;
    ctx.sites = sites;
    ctx.site_of_inst = w->site_of_inst;
    ctx.n_alloca = n_alloca;
    CenFlow flow[2];
    memset(flow, 0, sizeof(flow));
    const uint32_t words = (nsites + 63u) / 64u + 1u;
    const size_t need = (size_t)nb * words * 8u;
    const bool global_ok = need <= flow_cap_bytes;
    if (!global_ok)
    {
        st->funcs_skipped_global += 1u;
    }
    for (int s = 0; s < 2; s += 1)
    {
        flow[s].nsites = nsites;
        flow[s].words = words;
        flow[s].act = (uint32_t*)malloc((size_t)(nsites + 1u) * sizeof(uint32_t));
        flow[s].tmp = (uint64_t*)malloc((size_t)words * 8u);
        flow[s].visited = (uint8_t*)calloc(nb + 1u, 1u);
        flow[s].out = global_ok ? (uint64_t*)calloc((size_t)nb * words + 1u, 8u) : NULL;
        if (global_ok)
        {
            cen_flow_solve(&ctx, &flow[s], s, w);
        }
    }
    // Classification pass over blocks.
    uint32_t max_bi = 0u;
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        max_bi = fn->blocks[b].inst_count > max_bi ? fn->blocks[b].inst_count : max_bi;
    }
    uint8_t* const hit_a = (uint8_t*)calloc(max_bi + 1u, 1u);
    uint8_t* const loc_a = (uint8_t*)calloc(max_bi + 1u, 1u);
    uint8_t* const hit_b = (uint8_t*)calloc(max_bi + 1u, 1u);
    uint8_t* const loc_b = (uint8_t*)calloc(max_bi + 1u, 1u);
    uint8_t* const btw_b = (uint8_t*)calloc(max_bi + 1u, 1u);
    CenTop t;
    memset(&t, 0, sizeof(t));
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        if (w->rpo_num[b] == UINT32_MAX)
        {
            continue;
        }
        const WfOptBlock* const blk = &fn->blocks[b];
        const uint64_t wt = w->weight[b];
        memset(hit_a, 0, blk->inst_count + 1u);
        memset(hit_b, 0, blk->inst_count + 1u);
        memset(loc_a, 0, blk->inst_count + 1u);
        memset(loc_b, 0, blk->inst_count + 1u);
        memset(btw_b, 0, blk->inst_count + 1u);
        for (int s = 0; s < 2; s += 1)
        {
            uint32_t n = 0u;
            if (global_ok)
            {
                (void)cen_in_set(fn, &flow[s], b, flow[s].tmp);
                n = cen_list_from_set(flow[s].tmp, words, flow[s].act);
            }
            (void)cen_sim_block(&ctx, b, s, flow[s].act, n, s == 0 ? hit_a : hit_b, s == 0 ? loc_a : loc_b,
                                s == 1 ? btw_b : NULL);
        }
        for (uint32_t i = blk->inst_off; i < blk->inst_off + blk->inst_count; i += 1u)
        {
            const WfOptInst* const in = &fn->insts[i];
            const uint32_t r = i - blk->inst_off;
            if (cen_is_load(in->op))
            {
                const uint32_t a = in->op0;
                const uint32_t o = a < ni ? w->obj[a] : CEN_NONE;
                const bool priv = o < CEN_CONFLICT && w->priv_idx[o] != CEN_NONE;
                const bool escaping_alloca = (o < CEN_CONFLICT && !priv) || o == CEN_CONFLICT;
                st->loads_all[0] += 1u;
                st->loads_all[1] += wt;
                t.w_loads += wt;
                if (hit_a[r])
                {
                    st->fwd_all_plan_global[0] += 1u;
                    st->fwd_all_plan_global[1] += wt;
                    if (loc_a[r])
                    {
                        st->fwd_all_plan_local[0] += 1u;
                        st->fwd_all_plan_local[1] += wt;
                    }
                }
                if (priv)
                {
                    st->loads_private[0] += 1u;
                    st->loads_private[1] += wt;
                    if (!w->addressed[o] && !w->agg_access[o])
                    {
                        st->loads_private_whole_scalar[0] += 1u;
                        st->loads_private_whole_scalar[1] += wt;
                    }
                    if (w->addressed[o])
                    {
                        st->loads_private_addr[0] += 1u;
                        st->loads_private_addr[1] += wt;
                        if (hit_a[r])
                        {
                            st->fwd_priv_plan_addr[0] += 1u;
                            st->fwd_priv_plan_addr[1] += wt;
                        }
                        else if (hit_b[r])
                        {
                            st->fwd_priv_tier_addr[0] += 1u;
                            st->fwd_priv_tier_addr[1] += wt;
                        }
                    }
                    if (w->obj_off_known[a])
                    {
                        st->loads_private_known_off[0] += 1u;
                        st->loads_private_known_off[1] += wt;
                    }
                    if (hit_a[r])
                    {
                        st->fwd_priv_plan_global[0] += 1u;
                        st->fwd_priv_plan_global[1] += wt;
                        if (loc_a[r])
                        {
                            st->fwd_priv_plan_local[0] += 1u;
                            st->fwd_priv_plan_local[1] += wt;
                        }
                    }
                    else if (hit_b[r])
                    {
                        st->fwd_priv_tier_global[0] += 1u;
                        st->fwd_priv_tier_global[1] += wt;
                        t.w_tier_only += wt;
                        t.n_tier_only += 1u;
                        if (loc_b[r])
                        {
                            st->fwd_priv_tier_local[0] += 1u;
                            st->fwd_priv_tier_local[1] += wt;
                            if ((btw_b[r] & 1u) != 0u)
                            {
                                st->tier_only_local_call[0] += 1u;
                                st->tier_only_local_call[1] += wt;
                            }
                            else if ((btw_b[r] & 2u) != 0u)
                            {
                                st->tier_only_local_store[0] += 1u;
                                st->tier_only_local_store[1] += wt;
                            }
                        }
                    }
                }
                else if (escaping_alloca)
                {
                    st->loads_escaping[0] += 1u;
                    st->loads_escaping[1] += wt;
                }
                else
                {
                    st->loads_other[0] += 1u;
                    st->loads_other[1] += wt;
                }
            }
            else if (in->op == WF_IR_OP_STORE || in->op == WF_IR_OP_AGG_STORE)
            {
                st->stores_all[0] += 1u;
                st->stores_all[1] += wt;
            }
        }
    }
    // Dead stores to private objects: backward object liveness (reads gen, nothing kills).
    if (n_private != 0u)
    {
        const uint32_t pw = (n_private + 63u) / 64u;
        uint64_t* const live_in = (uint64_t*)calloc((size_t)nb * pw + 1u, 8u);
        uint64_t* const reads = (uint64_t*)calloc((size_t)nb * pw + 1u, 8u);
        uint64_t* const cur = (uint64_t*)calloc(pw + 1u, 8u);
        uint8_t* const obj_read = (uint8_t*)calloc(n_private + 1u, 1u);
        for (uint32_t i = 0u; i < ni; i += 1u)
        {
            const WfOptInst* const in = &fn->insts[i];
            uint32_t ra[2] = { CEN_NONE, CEN_NONE };
            if (cen_is_load(in->op))
            {
                ra[0] = in->op0;
            }
            else if (in->op == WF_IR_OP_MEMCPY || in->op == WF_IR_OP_MEMMOVE)
            {
                ra[0] = in->op1;
            }
            for (int q = 0; q < 2; q += 1)
            {
                if (ra[q] < ni && w->obj[ra[q]] < CEN_CONFLICT && w->priv_idx[w->obj[ra[q]]] != CEN_NONE)
                {
                    const uint32_t p = w->priv_idx[w->obj[ra[q]]];
                    reads[(size_t)w->inst_bb[i] * pw + p / 64u] |= UINT64_C(1) << (p & 63u);
                    obj_read[p] = 1u;
                }
            }
        }
        bool changed = true;
        while (changed)
        {
            changed = false;
            for (uint32_t ri = rpo_count; ri > 0u; ri -= 1u)
            {
                const uint32_t b = w->rpo_order[ri - 1u];
                const WfOptBlock* const blk = &fn->blocks[b];
                for (uint32_t q = 0u; q < pw; q += 1u)
                {
                    uint64_t x = reads[(size_t)b * pw + q];
                    for (uint32_t s = 0u; s < blk->succ_count; s += 1u)
                    {
                        const uint32_t sb = fn->succs[blk->succ_off + s];
                        if (sb < nb)
                        {
                            x |= live_in[(size_t)sb * pw + q];
                        }
                    }
                    if (x != live_in[(size_t)b * pw + q])
                    {
                        live_in[(size_t)b * pw + q] = x;
                        changed = true;
                    }
                }
            }
        }
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            if (w->rpo_num[b] == UINT32_MAX)
            {
                continue;
            }
            const WfOptBlock* const blk = &fn->blocks[b];
            const uint64_t wt = w->weight[b];
            memset(cur, 0, (size_t)pw * 8u);
            for (uint32_t s = 0u; s < blk->succ_count; s += 1u)
            {
                const uint32_t sb = fn->succs[blk->succ_off + s];
                if (sb < nb)
                {
                    for (uint32_t q = 0u; q < pw; q += 1u)
                    {
                        cur[q] |= live_in[(size_t)sb * pw + q];
                    }
                }
            }
            for (uint32_t i = blk->inst_off + blk->inst_count; i > blk->inst_off; i -= 1u)
            {
                const uint32_t ii = i - 1u;
                const WfOptInst* const in = &fn->insts[ii];
                if (cen_is_write(in->op) && in->op0 < ni && w->obj[in->op0] < CEN_CONFLICT &&
                    w->priv_idx[w->obj[in->op0]] != CEN_NONE)
                {
                    const uint32_t p = w->priv_idx[w->obj[in->op0]];
                    st->stores_private[0] += 1u;
                    st->stores_private[1] += wt;
                    if (((cur[p / 64u] >> (p & 63u)) & 1u) == 0u)
                    {
                        st->stores_private_dead[0] += 1u;
                        st->stores_private_dead[1] += wt;
                        if (w->addressed[w->obj[in->op0]])
                        {
                            st->stores_private_dead_addr[0] += 1u;
                            st->stores_private_dead_addr[1] += wt;
                        }
                        if (!obj_read[p])
                        {
                            st->stores_private_dead_writeonly[0] += 1u;
                            st->stores_private_dead_writeonly[1] += wt;
                        }
                    }
                }
                uint32_t rd = CEN_NONE;
                if (cen_is_load(in->op))
                {
                    rd = in->op0;
                }
                else if (in->op == WF_IR_OP_MEMCPY || in->op == WF_IR_OP_MEMMOVE)
                {
                    rd = in->op1;
                }
                if (rd < ni && w->obj[rd] < CEN_CONFLICT && w->priv_idx[w->obj[rd]] != CEN_NONE)
                {
                    const uint32_t p = w->priv_idx[w->obj[rd]];
                    cur[p / 64u] |= UINT64_C(1) << (p & 63u);
                }
            }
        }
        free(live_in);
        free(reads);
        free(cur);
        free(obj_read);
    }
    t.n_private = n_private;
    snprintf(t.name, sizeof(t.name), "%s", wf_opt_mod_sym_name(mod, fn->sym_id));
    cen_top_insert(top, &t);
    for (int s = 0; s < 2; s += 1)
    {
        free(flow[s].act);
        free(flow[s].tmp);
        free(flow[s].visited);
        free(flow[s].out);
    }
    free(hit_a);
    free(loc_a);
    free(hit_b);
    free(loc_b);
    free(btw_b);
    free(sites);
}

static uint8_t* cen_read_file(const char* path, size_t* out_len)
{
    uint8_t* buf = NULL;
    FILE* const f = fopen(path, "rb");
    if (f != NULL)
    {
        if (fseek(f, 0, SEEK_END) == 0)
        {
            const long n = ftell(f);
            if (n > 0 && fseek(f, 0, SEEK_SET) == 0)
            {
                buf = (uint8_t*)malloc((size_t)n);
                if (buf != NULL && fread(buf, 1u, (size_t)n, f) != (size_t)n)
                {
                    free(buf);
                    buf = NULL;
                }
                *out_len = (size_t)n;
            }
        }
        fclose(f);
    }
    return buf;
}

static double cen_pct(uint64_t a, uint64_t b)
{
    return b == 0u ? 0.0 : 100.0 * (double)a / (double)b;
}

static void cen_row(const char* label, const uint64_t* v, const uint64_t* denom)
{
    printf("| %s | %llu | %.2f%% | %llu | %.2f%% |\n", label, (unsigned long long)v[0], cen_pct(v[0], denom[0]),
           (unsigned long long)v[1], cen_pct(v[1], denom[1]));
}

static void cen_report(const char* name, const CenStats* st, const CenTop* top)
{
    static const char* const buckets[6] = { "<=8 B", "9-16 B", "17-64 B", "65-256 B", "257 B-4 KiB", ">4 KiB" };
    printf("\n## %s\n\n", name);
    printf("functions %llu, with an ALLOCA %llu, with a private one %llu; flow skipped (cap) in %llu\n\n",
           (unsigned long long)st->funcs, (unsigned long long)st->funcs_with_alloca,
           (unsigned long long)st->funcs_with_private, (unsigned long long)st->funcs_skipped_global);
    printf("### 1. ALLOCAs by tier\n\n");
    printf("ALLOCAs %llu (dynamic %llu, unused %llu); private (strict rule) %llu = %.2f%%; private if icmp did not escape %llu = %.2f%%\n\n",
           (unsigned long long)st->allocas, (unsigned long long)st->allocas_dynamic,
           (unsigned long long)st->allocas_unused, (unsigned long long)st->esc_reason[ESC_NONE],
           cen_pct(st->esc_reason[ESC_NONE], st->allocas), (unsigned long long)st->private_lenient,
           cen_pct(st->private_lenient, st->allocas));
    printf("| Tier / first escaping use | ALLOCAs | Share |\n| --- | ---: | ---: |\n");
    for (uint32_t e = 0u; e < ESC_COUNT; e += 1u)
    {
        printf("| %s | %llu | %.2f%% |\n", esc_names[e], (unsigned long long)st->esc_reason[e],
               cen_pct(st->esc_reason[e], st->allocas));
    }
    printf("\nprivate split: whole-object only (SSA-promotable) %llu (scalar %llu, aggregate %llu), addressed (pointer arithmetic, partial or block access) %llu = %.2f%% of ALLOCAs\n",
           (unsigned long long)(st->esc_reason[ESC_NONE] - st->private_addressed),
           (unsigned long long)(st->esc_reason[ESC_NONE] - st->private_addressed - st->private_whole_agg),
           (unsigned long long)st->private_whole_agg, (unsigned long long)st->private_addressed,
           cen_pct(st->private_addressed, st->allocas));
    printf("\nbytes: private %llu (addressed %llu), escaping %llu\n\n", (unsigned long long)st->bytes_private,
           (unsigned long long)st->bytes_private_addressed, (unsigned long long)st->bytes_escaping);
    printf("| Size | Private | Escaping |\n| --- | ---: | ---: |\n");
    for (uint32_t b = 0u; b < 6u; b += 1u)
    {
        printf("| %s | %llu | %llu |\n", buckets[b], (unsigned long long)st->size_hist_private[b],
               (unsigned long long)st->size_hist_escaping[b]);
    }
    printf("\nprivate objects per function: max %llu (%s); functions over 64: %llu, holding %llu private objects\n\n",
           (unsigned long long)st->max_private_per_fn, st->max_private_fn,
           (unsigned long long)st->funcs_private_over_64, (unsigned long long)st->private_in_funcs_over_64);
    printf("addressed private objects per function: max %llu (%s); functions over 64: %llu, holding %llu\n\n",
           (unsigned long long)st->max_addressed_per_fn, st->max_addressed_fn,
           (unsigned long long)st->funcs_addressed_over_64, (unsigned long long)st->addressed_in_funcs_over_64);
    printf("### 2./4. Loads (count, share of all loads; loop-weighted 10^min(depth,4), share)\n\n");
    printf("| Loads | Count | Share | Weighted | Share |\n| --- | ---: | ---: | ---: | ---: |\n");
    cen_row("all loads (LOAD, AGG_LOAD)", st->loads_all, st->loads_all);
    cen_row("from private objects", st->loads_private, st->loads_all);
    cen_row("  of which at a constant offset", st->loads_private_known_off, st->loads_all);
    cen_row("  of which from addressed objects", st->loads_private_addr, st->loads_all);
    cen_row("  of which from whole-object scalars (removed outright by mem2reg)", st->loads_private_whole_scalar, st->loads_all);
    cen_row("from escaping ALLOCAs", st->loads_escaping, st->loads_all);
    cen_row("from other memory", st->loads_other, st->loads_all);
    cen_row("private, forwarded by the plan as written (A)", st->fwd_priv_plan_global, st->loads_all);
    cen_row("  store in the same block", st->fwd_priv_plan_local, st->loads_all);
    cen_row("**private, forwarded only with the tier (B and not A)**", st->fwd_priv_tier_global, st->loads_all);
    cen_row("  store in the same block", st->fwd_priv_tier_local, st->loads_all);
    cen_row("    a call or opaque barrier between", st->tier_only_local_call, st->loads_all);
    cen_row("    only a foreign store between", st->tier_only_local_store, st->loads_all);
    cen_row("  **from addressed objects (the RENAME_MEMORY tier proper)**", st->fwd_priv_tier_addr, st->loads_all);
    cen_row("addressed private, forwarded by the plan as written (A)", st->fwd_priv_plan_addr, st->loads_all);
    cen_row("any load, forwarded by the plan as written (A)", st->fwd_all_plan_global, st->loads_all);
    cen_row("  store in the same block", st->fwd_all_plan_local, st->loads_all);
    printf("\n### 3./4. Stores (share of all STORE/AGG_STORE rows)\n\n");
    printf("| Stores | Count | Share | Weighted | Share |\n| --- | ---: | ---: | ---: | ---: |\n");
    cen_row("all STORE/AGG_STORE", st->stores_all, st->stores_all);
    cen_row("writes to private objects (incl. MEMSET/MEMCPY dst)", st->stores_private, st->stores_all);
    cen_row("  never read afterwards", st->stores_private_dead, st->stores_all);
    cen_row("    object never read at all", st->stores_private_dead_writeonly, st->stores_all);
    cen_row("    to addressed objects", st->stores_private_dead_addr, st->stores_all);
    printf("\n### Functions with the most loop-weighted tier-only forwarded loads\n\n");
    printf("| Function | Tier-only loads | Weighted | Weighted share of the function's loads | Private objects |\n| --- | ---: | ---: | ---: | ---: |\n");
    for (uint32_t k = 0u; k < CEN_TOP_N && top[k].w_tier_only != 0u; k += 1u)
    {
        printf("| `%s` | %llu | %llu | %.2f%% | %u |\n", top[k].name, (unsigned long long)top[k].n_tier_only,
               (unsigned long long)top[k].w_tier_only, cen_pct(top[k].w_tier_only, top[k].w_loads), top[k].n_private);
    }
}

int main(int argc, char** argv)
{
    int rc = 0;
    if (argc < 2)
    {
        fprintf(stderr, "usage: wf_private_mem_census DUMP.wfir...\n");
        rc = 2;
    }
    for (int a = 1; a < argc && rc == 0; a += 1)
    {
        size_t len = 0u;
        uint8_t* const buf = cen_read_file(argv[a], &len);
        WfOptModule mod;
        memset(&mod, 0, sizeof(mod));
        if (buf == NULL || !wf_opt_mod_init_ex(&mod, (size_t)4u << 30, 262144u, 65536u, 1u << 20, 64u << 20, 128u << 20,
                                               1u << 20) ||
            !wf_opt_load_bin(buf, len, &mod))
        {
            fprintf(stderr, "cannot load %s\n", argv[a]);
            rc = 1;
        }
        else
        {
            CenStats* const st = (CenStats*)calloc(1u, sizeof(CenStats));
            CenTop top[CEN_TOP_N + 1u];
            memset(top, 0, sizeof(top));
            CenWork w;
            memset(&w, 0, sizeof(w));
            WfOptIrArena arena;
            memset(&arena, 0, sizeof(arena));
            if (!wf_opt_ir_arena_init(&arena, (size_t)1u << 30))
            {
                fprintf(stderr, "arena\n");
                rc = 1;
            }
            for (uint32_t fi = 0u; fi < mod.func_count && rc == 0; fi += 1u)
            {
                cen_func(&mod, fi, &w, st, &arena, top, (size_t)1u << 30);
            }
            const char* base = strrchr(argv[a], '/');
            cen_report(base != NULL ? base + 1 : argv[a], st, top);
            free(st);
            wf_opt_ir_arena_destroy(&arena);
            wf_opt_mod_destroy(&mod);
        }
        free(buf);
    }
    return rc;
}
