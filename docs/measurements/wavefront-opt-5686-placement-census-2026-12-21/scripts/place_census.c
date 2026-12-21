// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Placement-window census for buster#5686 (no engine change). Reads a WFIRBIN1 dump and, for every live pure row,
// computes its early block (deepest operand definition on the dominator tree), its late block (dominator LCA of
// its live uses, a phi use counted at the end of the matching predecessor) and the block Click's global code
// motion would choose on the dominator path late -> early under a static block frequency. Counts sinks, hoists
// and what they change. Build from a buster checkout's root:
//   clang -std=c17 -O2 -march=native -fno-strict-aliasing -Wno-unused-function -Isrc -Itools/wavefront \
//         place_census.c -o place_census -lm
#define _GNU_SOURCE

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <buster/compiler/c_wavefront_opt_b2.h>
#include <buster/compiler/c_wavefront_opt_b2_soa.c>
#include <buster/compiler/c_wavefront_opt_b2_verify.c>

enum
{
    CLS_REMAT = 0, // ICONST, FCONST, SYMADDR, BLOCKADDR, static ALLOCA (what K-RA rematerializes)
    CLS_LOAD = 1,  // non-volatile LOAD
    CLS_ALU = 2,   // integer/fp arithmetic, compare, select, cast, ptradd (division and remainder excluded)
    CLS_COUNT = 3,
};

static const char* const cls_name[CLS_COUNT] = { "remat", "load", "alu" };

typedef struct Acc Acc;
struct Acc
{
    // per class
    uint64_t cand[CLS_COUNT];          // live pure rows in reachable blocks
    uint64_t sink[CLS_COUNT];          // Click's choice is strictly below the definition block
    uint64_t sink_cold[CLS_COUNT];     // ... and the chosen block is less frequent (removes executions)
    uint64_t sink_loopexit[CLS_COUNT]; // ... and the chosen block is less deeply nested
    uint64_t sink_eq[CLS_COUNT];       // ... at the same frequency (live range only)
    double sink_wf[CLS_COUNT];         // sum f(D) - f(P), static frequency
    int64_t sink_wd[CLS_COUNT];        // sum W(dD) - W(dP), B2's 10^min(depth,4), signed
    uint64_t sink_lr[CLS_COUNT];       // rows of live range removed (layout)
    uint64_t sink_lr_neg[CLS_COUNT];   // chosen position precedes the row in layout
    uint64_t sink_xcall[CLS_COUNT];    // the removed segment contains a call
    uint64_t sink_xcall_cold[CLS_COUNT];
    uint64_t load_blocked;             // loads whose sink is blocked by a store/call/atomic on some path
    uint64_t load_blocked_cold;
    uint64_t late_below[CLS_COUNT];    // late strictly below the definition block (before frequency choice)
    uint64_t late_cond[CLS_COUNT];     // ... and late does not post-dominate the definition block
    double late_cond_wf[CLS_COUNT];
    int64_t late_cond_wd[CLS_COUNT];
    uint64_t sink_deeper[CLS_COUNT];   // chosen block more deeply nested (remat placed late inside a loop)
    uint64_t hoist_trans[CLS_COUNT];   // transitive early (pure operands at their own early) outside the innermost loop
    uint64_t hoist_trans_wd[CLS_COUNT];

    uint64_t hoist_early[CLS_COUNT];   // early outside the row's innermost loop (M3 candidates)
    uint64_t hoist_early_wd[CLS_COUNT];
    uint64_t hoist_click[CLS_COUNT];   // Click's choice strictly above the definition block (lower frequency)
    double hoist_click_wf[CLS_COUNT];
    uint64_t hoist_click_wd[CLS_COUNT];
    uint64_t hoist_not_pre[CLS_COUNT]; // ... where the chosen block is not the outermost block of the window (early)
    uint64_t hoist_xcall[CLS_COUNT];   // ... and the hoisted value would then live across a call
    uint64_t hoist_load_spec;          // load hoist candidates (need a speculation/alias proof; not moved here)

    // functions by class (proxy for #5677 region validity)
    uint64_t in_clean[CLS_COUNT];      // sinks in functions with no irreducible region, indirect br or addr-taken bb
    uint64_t hoist_in_clean[CLS_COUNT];
    double sink_cold_wf_clean;

    // ALU moves split: 0 = all-constant subtree (constant folding's), 1 = address-only (every user is a load or store
    // address: K-Match folds it), 2 = other
    uint64_t hk[3], sk[3], skc[3];
    double hk_wf[3], sk_wf[3];
    int64_t hk_wd[3], sk_wd[3];
    uint64_t hk_xcall[3];

    // totals
    uint64_t funcs, rows, live_rows, blocks;
    double live_wf;    // sum over live rows of f(block)
    uint64_t live_wd;  // sum over live rows of W(depth)
    uint64_t skipped_funcs;
};

static Acc g_acc;
static uint64_t g_hoist_other_op[WF_IR_OP_COUNT];
static uint64_t g_sink_other_op[WF_IR_OP_COUNT];

typedef struct Top Top;
struct Top
{
    double wf;
    uint32_t sym;
    uint32_t rows;
    uint32_t sinks;
};

#define TOP_N 12
static Top g_top[TOP_N];

static void top_add(double wf, uint32_t sym, uint32_t rows, uint32_t sinks)
{
    uint32_t k = TOP_N;
    for (uint32_t i = 0; i < TOP_N; i += 1)
    {
        if (wf > g_top[i].wf)
        {
            k = i;
            break;
        }
    }
    if (k < TOP_N)
    {
        memmove(&g_top[k + 1], &g_top[k], (TOP_N - 1 - k) * sizeof(Top));
        g_top[k] = (Top){ wf, sym, rows, sinks };
    }
}

static int row_class(const WfOptInst* in)
{
    int c = -1;
    switch (in->op)
    {
        case WF_IR_OP_ICONST:
        case WF_IR_OP_FCONST:
        case WF_IR_OP_SYMADDR:
        case WF_IR_OP_BLOCKADDR:
            c = CLS_REMAT;
            break;
        case WF_IR_OP_ALLOCA:
            c = in->op0 == BUSTER_WF_IR_VAL_NONE ? CLS_REMAT : -1;
            break;
        case WF_IR_OP_LOAD:
            c = (in->flags & BUSTER_WF_IR_F_VOLATILE) == 0 ? CLS_LOAD : -1;
            break;
        case WF_IR_OP_ADD: case WF_IR_OP_SUB: case WF_IR_OP_MUL:
        case WF_IR_OP_AND: case WF_IR_OP_OR: case WF_IR_OP_XOR:
        case WF_IR_OP_SHL: case WF_IR_OP_LSHR: case WF_IR_OP_ASHR:
        case WF_IR_OP_NEG: case WF_IR_OP_NOT:
        case WF_IR_OP_I128_MAKE: case WF_IR_OP_I128_LO: case WF_IR_OP_I128_HI:
        case WF_IR_OP_FADD: case WF_IR_OP_FSUB: case WF_IR_OP_FMUL: case WF_IR_OP_FDIV:
        case WF_IR_OP_FNEG: case WF_IR_OP_FMA:
        case WF_IR_OP_ICMP: case WF_IR_OP_FCMP: case WF_IR_OP_SELECT:
        case WF_IR_OP_TRUNC: case WF_IR_OP_ZEXT: case WF_IR_OP_SEXT:
        case WF_IR_OP_FPTRUNC: case WF_IR_OP_FPEXT:
        case WF_IR_OP_SITOFP: case WF_IR_OP_UITOFP: case WF_IR_OP_FPTOSI: case WF_IR_OP_FPTOUI:
        case WF_IR_OP_PTRTOINT: case WF_IR_OP_INTTOPTR: case WF_IR_OP_BITCAST:
        case WF_IR_OP_PTRADD:
        case WF_IR_OP_VBROADCAST: case WF_IR_OP_VEXTRACT_LANE: case WF_IR_OP_VINSERT_LANE:
            c = CLS_ALU;
            break;
        default:
            break;
    }
    // FP rows under FENV access read the dynamic environment: leave them where they are.
    if (c == CLS_ALU && (in->flags & BUSTER_WF_IR_F_FP_FENV) != 0)
    {
        c = -1;
    }
    return c;
}

static bool is_call(uint8_t op)
{
    return op == WF_IR_OP_CALL || op == WF_IR_OP_CALL_IND || op == WF_IR_OP_CALL_HELPER || op == WF_IR_OP_INLINE_ASM;
}

static bool is_mbar(const WfOptInst* in)
{
    return (wf_b2_soa_op_props[in->op] & BUSTER_SOA_P_MBAR) != 0 ||
           ((wf_b2_soa_op_props[in->op] & BUSTER_SOA_P_VROOT) != 0 && (in->flags & BUSTER_WF_IR_F_VOLATILE) != 0);
}

static bool is_root(const WfOptInst* in)
{
    const uint8_t p = wf_b2_soa_op_props[in->op];
    return (p & BUSTER_SOA_P_ROOT) != 0 || ((p & BUSTER_SOA_P_VROOT) != 0 && (in->flags & BUSTER_WF_IR_F_VOLATILE) != 0);
}

// Enumerate (value, use_block) pairs of row i. A phi's operand k is used at the end of predecessor k.
typedef void (*UseFn)(void* ctx, uint32_t v, uint32_t use_bb, uint32_t use_row);

static void for_each_use(const WfOptFunc* fn, const uint32_t* inst_bb, uint32_t i, UseFn f, void* ctx)
{
    const WfOptInst* const in = &fn->insts[i];
    const uint8_t um = wf_b2_soa_op_uses[in->op];
    const uint32_t b = inst_bb[i];
    if ((um & 0x08u) == 0u)
    {
        if (um & 1u) f(ctx, in->op0, b, i);
        if (um & 2u) f(ctx, in->op1, b, i);
        if (um & 4u) f(ctx, in->op2, b, i);
    }
    else if (in->op == WF_IR_OP_PHI2)
    {
        const WfOptBlock* const blk = &fn->blocks[b];
        const uint32_t p0 = fn->preds[blk->pred_off + 0u];
        const uint32_t p1 = fn->preds[blk->pred_off + 1u];
        const WfOptBlock* const b0 = &fn->blocks[p0];
        const WfOptBlock* const b1 = &fn->blocks[p1];
        f(ctx, in->op0, p0, b0->inst_off + b0->inst_count - 1u);
        f(ctx, in->op1, p1, b1->inst_off + b1->inst_count - 1u);
    }
    else if (in->op == WF_IR_OP_PHI)
    {
        const WfOptBlock* const blk = &fn->blocks[b];
        const uint32_t off = wf_ir_aux_lo(fn->aux[i].imm_u64);
        const uint32_t cnt = wf_ir_aux_hi(fn->aux[i].imm_u64);
        for (uint32_t a = 0; a < cnt; a += 1)
        {
            const uint32_t p = fn->preds[blk->pred_off + a];
            const WfOptBlock* const pb = &fn->blocks[p];
            f(ctx, fn->phi_args[off + a], p, pb->inst_off + pb->inst_count - 1u);
        }
    }
    else
    {
        if (in->op == WF_IR_OP_CALL_IND) f(ctx, in->op0, b, i);
        const uint32_t off = wf_ir_aux_lo(fn->aux[i].imm_u64);
        const uint32_t cnt = wf_ir_aux_hi(fn->aux[i].imm_u64);
        for (uint32_t a = 0; a < cnt; a += 1) f(ctx, fn->call_args[off + a], b, i);
    }
}

typedef struct Fx Fx;
struct Fx
{
    const WfOptFunc* fn;
    uint32_t ni, nb;
    uint32_t* inst_bb;
    uint8_t* live;
    uint32_t* wl;
    uint32_t wl_top;
    const uint32_t* idom;
    uint32_t* ddepth;   // dominator-tree depth
    uint32_t* late;     // per row: LCA of use blocks (NONE = no live use)
    uint32_t* min_use;  // per row: min use row in layout
    uint32_t* max_use;
    const uint32_t* rpo_num;
    uint8_t* reach;
};

static uint32_t lca(const Fx* x, uint32_t a, uint32_t b)
{
    while (a != b)
    {
        if (x->ddepth[a] > x->ddepth[b]) a = x->idom[a];
        else if (x->ddepth[b] > x->ddepth[a]) b = x->idom[b];
        else { a = x->idom[a]; b = x->idom[b]; }
    }
    return a;
}

static void mark_use(void* ctx, uint32_t v, uint32_t use_bb, uint32_t use_row)
{
    Fx* const x = (Fx*)ctx;
    (void)use_row;
    if (v < x->ni && x->reach[use_bb] && !x->live[v])
    {
        x->live[v] = 1;
        x->wl[x->wl_top++] = v;
    }
}

static void late_use(void* ctx, uint32_t v, uint32_t use_bb, uint32_t use_row)
{
    Fx* const x = (Fx*)ctx;
    if (v < x->ni && x->reach[use_bb])
    {
        x->late[v] = x->late[v] == BUSTER_WF_IR_BB_NONE ? use_bb : lca(x, x->late[v], use_bb);
        if (use_row < x->min_use[v]) x->min_use[v] = use_row;
        if (x->max_use[v] == UINT32_MAX || use_row > x->max_use[v]) x->max_use[v] = use_row;
    }
}

typedef struct FirstUseCtx FirstUseCtx;
struct FirstUseCtx
{
    uint32_t target;   // value
    uint32_t bb;       // block of interest
    uint32_t first;    // min use row inside bb
};

static void first_use_in(void* ctx, uint32_t v, uint32_t use_bb, uint32_t use_row)
{
    FirstUseCtx* const c = (FirstUseCtx*)ctx;
    if (v == c->target && use_bb == c->bb && use_row < c->first) c->first = use_row;
}

static bool p_debug_name(const WfOptModule* mod, const WfOptFunc* fn)
{
    const char* const want = getenv("PC_DEBUG");
    const WfOptSymbol* const sy = &mod->syms[fn->sym_id];
    return want && strlen(want) == sy->name_len && memcmp(want, mod->str_pool + sy->name_off, sy->name_len) == 0;
}

typedef struct UseCsr UseCsr;
struct UseCsr
{
    uint32_t* cnt;
    uint32_t* off;
    uint32_t* user;
    uint32_t* pbb;
    uint32_t ni;
    uint32_t cur;
    int pass;
};

static void csr_use(void* ctx, uint32_t v, uint32_t use_bb, uint32_t use_row)
{
    UseCsr* const u = (UseCsr*)ctx;
    if (v < u->ni)
    {
        if (u->pass == 0)
        {
            u->cnt[v] += 1;
        }
        else
        {
            const uint32_t k = u->off[v] + u->cnt[v];
            u->cnt[v] += 1;
            u->user[k] = u->cur;
            u->pbb[k] = use_row != u->cur ? use_bb : BUSTER_WF_IR_BB_NONE; // phi use: at its predecessor
        }
    }
}

static bool in_loop(uint32_t b, uint32_t h, const uint32_t* hdr_of, const uint32_t* loop_parent)
{
    bool in = false;
    for (uint32_t k = hdr_of[b]; k != BUSTER_WF_IR_BB_NONE && !in; k = loop_parent[k]) in = (k == h);
    return in;
}

// Share of block u's mass on its edge to v: equal split, except that an edge leaving u's innermost loop weighs
// 0.1 against 1 for an edge staying in it (a loop runs about ten times per entry, as the 10^depth factor says).
static double edge_share(const WfOptFunc* fn, uint32_t u, uint32_t v, const uint32_t* hdr_of, const uint32_t* loop_parent)
{
    const WfOptBlock* const ub = &fn->blocks[u];
    const uint32_t h = hdr_of[u];
    double tot = 0.0, mine = 0.0;
    bool seen = false;
    for (uint32_t q = 0; q < ub->succ_count; q += 1)
    {
        const uint32_t w = fn->succs[ub->succ_off + q];
        const double wt = (h != BUSTER_WF_IR_BB_NONE && !in_loop(w, h, hdr_of, loop_parent)) ? 0.1 : 1.0;
        tot += wt;
        if (w == v && !seen) { mine = wt; seen = true; }
    }
    return tot > 0.0 ? mine / tot : 0.0;
}

static double wpow(uint32_t d)
{
    return (double)wf_b2_loop_weight(d);
}

static void census_func(const WfOptModule* mod, const WfOptFunc* fn, WfOptIrArena* scratch, WfOptIrArena* b2s)
{
    const uint32_t nb = fn->block_count;
    const uint32_t ni = fn->inst_count;
    g_acc.funcs += 1;
    g_acc.rows += ni;
    g_acc.blocks += nb;
    const size_t s0 = scratch->used;
    const size_t s1 = b2s->used;
    WfOptDomTree dt;
    if (nb == 0 || !wf_opt_compute_doms(scratch, fn, &dt))
    {
        g_acc.skipped_funcs += 1;
        scratch->used = s0;
        return;
    }
    uint32_t* const rpo_order = (uint32_t*)wf_opt_ir_arena_alloc(b2s, (size_t)nb * 4u + 64u, 64u);
    uint32_t* const rpo_num = (uint32_t*)wf_opt_ir_arena_alloc(b2s, (size_t)nb * 4u + 64u, 64u);
    uint32_t* const depth = (uint32_t*)wf_opt_ir_arena_alloc(b2s, (size_t)nb * 4u + 64u, 64u);
    uint32_t rpo_count = 0;
    if (!wf_b2_compute_rpo(b2s, fn, rpo_order, rpo_num, &rpo_count) ||
        !wf_b2_compute_exact_loop_depth(b2s, fn, rpo_order, rpo_num, rpo_count, depth, NULL))
    {
        g_acc.skipped_funcs += 1;
        scratch->used = s0;
        b2s->used = s1;
        return;
    }

    Fx x;
    memset(&x, 0, sizeof(x));
    x.fn = fn;
    x.ni = ni;
    x.nb = nb;
    x.inst_bb = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    x.live = (uint8_t*)calloc(ni + 1u, 1u);
    x.wl = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    x.idom = dt.idom;
    x.ddepth = (uint32_t*)calloc(nb, 4u);
    x.late = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    x.min_use = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    x.max_use = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    x.rpo_num = dt.rpo_num;
    x.reach = (uint8_t*)calloc(nb, 1u);

    for (uint32_t b = 0; b < nb; b += 1)
    {
        x.reach[b] = dt.rpo_num[b] != UINT32_MAX;
        const WfOptBlock* const blk = &fn->blocks[b];
        for (uint32_t i = blk->inst_off; i < blk->inst_off + blk->inst_count; i += 1) x.inst_bb[i] = b;
    }
    for (uint32_t r = 1; r < dt.rpo_count; r += 1)
    {
        const uint32_t b = dt.rpo_order[r];
        x.ddepth[b] = x.ddepth[dt.idom[b]] + 1u;
    }

    // Liveness from roots, as K-LiveDCE: dead rows are DCE's, not placement's.
    for (uint32_t i = 0; i < ni; i += 1)
    {
        if (x.reach[x.inst_bb[i]] && is_root(&fn->insts[i]))
        {
            x.live[i] = 1;
            x.wl[x.wl_top++] = i;
        }
    }
    while (x.wl_top > 0)
    {
        const uint32_t i = x.wl[--x.wl_top];
        for_each_use(fn, x.inst_bb, i, mark_use, &x);
    }

    // Late block and use interval per row, over live uses only.
    for (uint32_t i = 0; i < ni; i += 1)
    {
        x.late[i] = BUSTER_WF_IR_BB_NONE;
        x.min_use[i] = UINT32_MAX;
        x.max_use[i] = UINT32_MAX;
    }
    for (uint32_t i = 0; i < ni; i += 1)
    {
        if (x.live[i]) for_each_use(fn, x.inst_bb, i, late_use, &x);
    }

    // Natural loops (back edge u -> h with h dominating u), innermost header per block, loop parents and exits.
    uint32_t* const hdr_of = (uint32_t*)malloc((size_t)nb * 4u);
    uint32_t* const loop_parent = (uint32_t*)malloc((size_t)nb * 4u);
    uint32_t* const body_size = (uint32_t*)calloc(nb, 4u);
    uint8_t* const is_hdr = (uint8_t*)calloc(nb, 1u);
    uint32_t* const stack = (uint32_t*)malloc((size_t)nb * 4u + 4u);
    uint32_t* const mark = (uint32_t*)calloc(nb, 4u);
    uint32_t* const hdr_list = (uint32_t*)malloc((size_t)nb * 4u + 4u);
    uint32_t n_hdr = 0;
    for (uint32_t b = 0; b < nb; b += 1)
    {
        hdr_of[b] = BUSTER_WF_IR_BB_NONE;
        loop_parent[b] = BUSTER_WF_IR_BB_NONE;
    }
    for (uint32_t h = 0; h < nb; h += 1)
    {
        if (!x.reach[h]) continue;
        const WfOptBlock* const hb = &fn->blocks[h];
        for (uint32_t k = 0; k < hb->pred_count; k += 1)
        {
            const uint32_t u = fn->preds[hb->pred_off + k];
            if (x.reach[u] && wf_opt_dom_dominates(&dt, h, u)) is_hdr[h] = 1;
        }
        if (is_hdr[h]) hdr_list[n_hdr++] = h;
    }
    // body sizes (backward walk from latches, stopping at h)
    uint32_t stamp = 0;
    for (uint32_t li = 0; li < n_hdr; li += 1)
    {
        const uint32_t h = hdr_list[li];
        stamp += 1;
        uint32_t top = 0, size = 1;
        mark[h] = stamp;
        const WfOptBlock* const hb = &fn->blocks[h];
        for (uint32_t k = 0; k < hb->pred_count; k += 1)
        {
            const uint32_t u = fn->preds[hb->pred_off + k];
            if (x.reach[u] && wf_opt_dom_dominates(&dt, h, u) && mark[u] != stamp)
            {
                mark[u] = stamp;
                stack[top++] = u;
                size += 1;
            }
        }
        while (top > 0)
        {
            const uint32_t v = stack[--top];
            const WfOptBlock* const vb = &fn->blocks[v];
            for (uint32_t k = 0; k < vb->pred_count; k += 1)
            {
                const uint32_t p = fn->preds[vb->pred_off + k];
                if (x.reach[p] && mark[p] != stamp)
                {
                    mark[p] = stamp;
                    stack[top++] = p;
                    size += 1;
                }
            }
        }
        body_size[h] = size;
    }
    // assign innermost header: process loops by descending size
    for (uint32_t a = 1; a < n_hdr; a += 1)
    {
        const uint32_t h = hdr_list[a];
        uint32_t j = a;
        while (j > 0 && body_size[hdr_list[j - 1]] < body_size[h])
        {
            hdr_list[j] = hdr_list[j - 1];
            j -= 1;
        }
        hdr_list[j] = h;
    }
    for (uint32_t li = 0; li < n_hdr; li += 1)
    {
        const uint32_t h = hdr_list[li];
        loop_parent[h] = hdr_of[h];
        stamp += 1;
        uint32_t top = 0;
        mark[h] = stamp;
        hdr_of[h] = h;
        const WfOptBlock* const hb = &fn->blocks[h];
        for (uint32_t k = 0; k < hb->pred_count; k += 1)
        {
            const uint32_t u = fn->preds[hb->pred_off + k];
            if (x.reach[u] && wf_opt_dom_dominates(&dt, h, u) && mark[u] != stamp)
            {
                mark[u] = stamp;
                stack[top++] = u;
            }
        }
        while (top > 0)
        {
            const uint32_t v = stack[--top];
            hdr_of[v] = h;
            const WfOptBlock* const vb = &fn->blocks[v];
            for (uint32_t k = 0; k < vb->pred_count; k += 1)
            {
                const uint32_t p = fn->preds[vb->pred_off + k];
                if (x.reach[p] && mark[p] != stamp)
                {
                    mark[p] = stamp;
                    stack[top++] = p;
                }
            }
        }
    }

    // Static frequency: f(b) = 10^min(depth,4) * g(b); g(header) = mass entering the loop, equal split over a
    // block's successor edges, back edges drop out, and a loop's exit edges share the loop's entry mass in
    // proportion to their within-iteration mass. Irreducible cycles get no loop factor.
    double* const g = (double*)calloc(nb, sizeof(double));
    double* const f = (double*)calloc(nb, sizeof(double));
    double* const exit_sum = (double*)calloc(nb, sizeof(double));
    uint8_t* const exit_done = (uint8_t*)calloc(nb, 1u);
    for (uint32_t r = 0; r < dt.rpo_count; r += 1)
    {
        const uint32_t v = dt.rpo_order[r];
        double m = r == 0 ? 1.0 : 0.0;
        const WfOptBlock* const vb = &fn->blocks[v];
        for (uint32_t k = 0; k < vb->pred_count; k += 1)
        {
            const uint32_t p = fn->preds[vb->pred_off + k];
            if (!x.reach[p] || dt.rpo_num[p] >= dt.rpo_num[v]) continue; // back or retreating edge
            const double raw = g[p] * edge_share(fn, p, v, hdr_of, loop_parent);
            // outermost loop containing p but not v
            uint32_t lo = BUSTER_WF_IR_BB_NONE;
            for (uint32_t h = hdr_of[p]; h != BUSTER_WF_IR_BB_NONE; h = loop_parent[h])
            {
                bool contains_v = false;
                for (uint32_t hv = hdr_of[v]; hv != BUSTER_WF_IR_BB_NONE; hv = loop_parent[hv])
                {
                    if (hv == h) { contains_v = true; break; }
                }
                if (contains_v) break;
                lo = h;
            }
            if (lo == BUSTER_WF_IR_BB_NONE)
            {
                m += raw;
            }
            else
            {
                if (!exit_done[lo])
                {
                    // sum of raw masses on all edges leaving loop lo (all its blocks precede v in RPO)
                    double s = 0.0;
                    for (uint32_t u = 0; u < nb; u += 1)
                    {
                        if (!x.reach[u]) continue;
                        bool in_lo = false;
                        for (uint32_t h = hdr_of[u]; h != BUSTER_WF_IR_BB_NONE; h = loop_parent[h])
                        {
                            if (h == lo) { in_lo = true; break; }
                        }
                        if (!in_lo) continue;
                        const WfOptBlock* const ub = &fn->blocks[u];
                        for (uint32_t q = 0; q < ub->succ_count; q += 1)
                        {
                            const uint32_t w = fn->succs[ub->succ_off + q];
                            bool w_in = false;
                            for (uint32_t h = hdr_of[w]; h != BUSTER_WF_IR_BB_NONE; h = loop_parent[h])
                            {
                                if (h == lo) { w_in = true; break; }
                            }
                            if (!w_in) s += g[u] * edge_share(fn, u, w, hdr_of, loop_parent);
                        }
                    }
                    exit_sum[lo] = s;
                    exit_done[lo] = 1;
                }
                m += exit_sum[lo] > 0.0 ? g[lo] * raw / exit_sum[lo] : 0.0;
            }
        }
        g[v] = m;
        f[v] = wpow(depth[v]) * m;
    }

    // call prefix over layout rows
    uint32_t* const call_pre = (uint32_t*)malloc(((size_t)ni + 1u) * 4u);
    call_pre[0] = 0;
    for (uint32_t i = 0; i < ni; i += 1) call_pre[i + 1] = call_pre[i] + (is_call(fn->insts[i].op) ? 1u : 0u);
    // barrier prefix per row and per-block barrier flag
    uint32_t* const bar_pre = (uint32_t*)malloc(((size_t)ni + 1u) * 4u);
    bar_pre[0] = 0;
    for (uint32_t i = 0; i < ni; i += 1) bar_pre[i + 1] = bar_pre[i] + (is_mbar(&fn->insts[i]) ? 1u : 0u);

    const bool clean = (fn->flags & (BUSTER_WF_IR_FN_HAS_IRREDUCIBLE | BUSTER_WF_IR_FN_HAS_INDIRECT_BR |
                                     BUSTER_WF_IR_FN_HAS_ADDR_TAKEN_BB)) == 0;
    double fn_sink_wf = 0.0;
    uint32_t fn_sinks = 0;


    // Transitive early, as Click's early pass (operands at their own early). etr_all lets loads hoist (M3's upper
    // bound); etr keeps a load at its own block, which is what the placement below may use.
    uint32_t* const etr = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    uint32_t* const etr_all = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    for (uint32_t r = 0; r < dt.rpo_count; r += 1)
    {
        const WfOptBlock* const blk = &fn->blocks[dt.rpo_order[r]];
        for (uint32_t i = blk->inst_off; i < blk->inst_off + blk->inst_count; i += 1)
        {
            const WfOptInst* const in = &fn->insts[i];
            const int c = row_class(in);
            etr[i] = x.inst_bb[i];
            etr_all[i] = x.inst_bb[i];
            if (c >= 0)
            {
                uint32_t e = 0, ea = 0;
                const uint8_t um = wf_b2_soa_op_uses[in->op];
                const uint32_t ops[3] = { in->op0, in->op1, in->op2 };
                for (uint32_t k = 0; k < 3; k += 1)
                {
                    if ((um & (1u << k)) && ops[k] < ni)
                    {
                        if (x.ddepth[etr[ops[k]]] > x.ddepth[e]) e = etr[ops[k]];
                        if (x.ddepth[etr_all[ops[k]]] > x.ddepth[ea]) ea = etr_all[ops[k]];
                    }
                }
                etr[i] = c == CLS_LOAD ? x.inst_bb[i] : e;
                etr_all[i] = ea;
            }
        }
    }

    // User lists of live rows (CSR): user row, and for a phi use the predecessor block.
    UseCsr uc;
    uc.cnt = (uint32_t*)calloc((size_t)ni + 1u, 4u);
    uc.ni = ni;
    uc.pass = 0;
    for (uint32_t u = 0; u < ni; u += 1)
    {
        if (x.live[u] && x.reach[x.inst_bb[u]]) { uc.cur = u; for_each_use(fn, x.inst_bb, u, csr_use, &uc); }
    }
    uc.off = (uint32_t*)malloc(((size_t)ni + 1u) * 4u);
    uint32_t tot = 0;
    for (uint32_t v = 0; v < ni; v += 1) { uc.off[v] = tot; tot += uc.cnt[v]; uc.cnt[v] = 0; }
    uc.off[ni] = tot;
    uc.user = (uint32_t*)malloc((size_t)tot * 4u + 4u);
    uc.pbb = (uint32_t*)malloc((size_t)tot * 4u + 4u);
    uc.pass = 1;
    for (uint32_t u = 0; u < ni; u += 1)
    {
        if (x.live[u] && x.reach[x.inst_bb[u]]) { uc.cur = u; for_each_use(fn, x.inst_bb, u, csr_use, &uc); }
    }

    // Click's late pass: users before definitions (reverse RPO, rows backwards). late = LCA of the users' chosen
    // blocks (a phi use at its predecessor); choice = least frequent block on the dominator path late -> early,
    // ties keep the later block; remat rows go to late; loads only sink, and only with no barrier on the way.
    uint32_t* const P = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    uint32_t* const pos = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    uint32_t* const lateT = (uint32_t*)malloc((size_t)ni * 4u + 4u);
    uint8_t* const blocked_load = (uint8_t*)calloc(ni + 1u, 1u);
    uint8_t* const load_hoist = (uint8_t*)calloc(ni + 1u, 1u);
    for (uint32_t i = 0; i < ni; i += 1) { P[i] = x.inst_bb[i]; pos[i] = i; lateT[i] = BUSTER_WF_IR_BB_NONE; }
    for (uint32_t r = dt.rpo_count; r-- > 0;)
    {
        const uint32_t d = dt.rpo_order[r];
        const WfOptBlock* const db = &fn->blocks[d];
        for (uint32_t i = db->inst_off + db->inst_count; i-- > db->inst_off;)
        {
            if (!x.live[i]) continue;
            const int c = row_class(&fn->insts[i]);
            if (c < 0) continue;
            uint32_t l = BUSTER_WF_IR_BB_NONE;
            for (uint32_t k = uc.off[i]; k < uc.off[i + 1]; k += 1)
            {
                const uint32_t ub = uc.pbb[k] != BUSTER_WF_IR_BB_NONE ? uc.pbb[k] : P[uc.user[k]];
                l = l == BUSTER_WF_IR_BB_NONE ? ub : lca(&x, l, ub);
            }
            if (l == BUSTER_WF_IR_BB_NONE) continue;
            lateT[i] = l;
            uint32_t p = l;
            if (c != CLS_REMAT)
            {
                const uint32_t e = etr[i];
                uint32_t cur = l;
                while (cur != e)
                {
                    cur = dt.idom[cur];
                    if (f[cur] < f[p]) p = cur;
                }
                if (c == CLS_LOAD)
                {
                    uint32_t cur2 = l, pa = l;
                    while (cur2 != etr_all[i]) { cur2 = dt.idom[cur2]; if (f[cur2] < f[pa]) pa = cur2; }
                    if (pa != d && wf_opt_dom_dominates(&dt, pa, d)) load_hoist[i] = 1;
                }
            }
            uint32_t ps = i;
            if (p != d)
            {
                const WfOptBlock* const pb = &fn->blocks[p];
                ps = pb->inst_off + pb->inst_count - 1u;
                for (uint32_t k = uc.off[i]; k < uc.off[i + 1]; k += 1)
                {
                    const uint32_t u = uc.user[k];
                    if (uc.pbb[k] == BUSTER_WF_IR_BB_NONE && P[u] == p && pos[u] < ps) ps = pos[u];
                }
                if (ps < pb->inst_off + pb->phi_count) ps = pb->inst_off + pb->phi_count;
            }
            if (c == CLS_LOAD && p != d)
            {
                // no barrier after the load in D, before the placement in P, nor in any block on a path D -> P
                const WfOptBlock* const pb = &fn->blocks[p];
                bool blocked = bar_pre[db->inst_off + db->inst_count] - bar_pre[i + 1] != 0 ||
                               bar_pre[ps] - bar_pre[pb->inst_off] != 0;
                if (!blocked)
                {
                    stamp += 1;
                    uint32_t top = 0;
                    mark[p] = stamp;
                    mark[d] = stamp;
                    for (uint32_t k = 0; k < pb->pred_count; k += 1)
                    {
                        const uint32_t q = fn->preds[pb->pred_off + k];
                        if (x.reach[q] && mark[q] != stamp) { mark[q] = stamp; stack[top++] = q; }
                    }
                    while (top > 0 && !blocked)
                    {
                        const uint32_t v = stack[--top];
                        const WfOptBlock* const vb = &fn->blocks[v];
                        if (bar_pre[vb->inst_off + vb->inst_count] - bar_pre[vb->inst_off] != 0) blocked = true;
                        for (uint32_t k = 0; k < vb->pred_count; k += 1)
                        {
                            const uint32_t q = fn->preds[vb->pred_off + k];
                            if (x.reach[q] && mark[q] != stamp) { mark[q] = stamp; stack[top++] = q; }
                        }
                    }
                }
                if (blocked)
                {
                    blocked_load[i] = 1;
                    if (f[p] < f[d]) blocked_load[i] = 2;
                    p = d;
                    ps = i;
                }
            }
            P[i] = p;
            pos[i] = ps;
        }
    }

    // all-constant subtrees and address-only arithmetic
    uint8_t* const konst = (uint8_t*)calloc(ni + 1u, 1u);
    for (uint32_t r = 0; r < dt.rpo_count; r += 1)
    {
        const WfOptBlock* const blk = &fn->blocks[dt.rpo_order[r]];
        for (uint32_t i = blk->inst_off; i < blk->inst_off + blk->inst_count; i += 1)
        {
            const WfOptInst* const in = &fn->insts[i];
            if (in->op == WF_IR_OP_ICONST || in->op == WF_IR_OP_FCONST) konst[i] = 1;
            else if (row_class(in) == CLS_ALU)
            {
                const uint8_t um = wf_b2_soa_op_uses[in->op];
                const uint32_t ops[3] = { in->op0, in->op1, in->op2 };
                bool all = um != 0;
                for (uint32_t k = 0; k < 3; k += 1)
                {
                    if ((um & (1u << k)) && (ops[k] >= ni || !konst[ops[k]])) all = false;
                }
                konst[i] = all;
            }
        }
    }
    for (uint32_t i = 0; i < ni; i += 1)
    {
        const uint32_t d = x.inst_bb[i];
        if (!x.reach[d] || !x.live[i]) continue;
        g_acc.live_rows += 1;
        g_acc.live_wf += f[d];
        g_acc.live_wd += wf_b2_loop_weight(depth[d]);
        const WfOptInst* const in = &fn->insts[i];
        const int c = row_class(in);
        if (c < 0 || lateT[i] == BUSTER_WF_IR_BB_NONE) continue;
        g_acc.cand[c] += 1;
        // direct early: deepest operand definition block (operands where they are today)
        uint32_t e = 0;
        {
            const uint8_t um = wf_b2_soa_op_uses[in->op];
            const uint32_t ops[3] = { in->op0, in->op1, in->op2 };
            for (uint32_t k = 0; k < 3; k += 1)
            {
                if ((um & (1u << k)) && ops[k] < ni && x.ddepth[x.inst_bb[ops[k]]] > x.ddepth[e]) e = x.inst_bb[ops[k]];
            }
        }
        const uint32_t l = lateT[i];
        if (l != d && wf_opt_dom_dominates(&dt, d, l))
        {
            g_acc.late_below[c] += 1;
            if (f[l] < f[d])
            {
                g_acc.late_cond[c] += 1;
                g_acc.late_cond_wf[c] += f[d] - f[l];
                g_acc.late_cond_wd[c] += (int64_t)wf_b2_loop_weight(depth[d]) - (int64_t)wf_b2_loop_weight(depth[l]);
            }
        }
        if (depth[e] < depth[d]) { g_acc.hoist_early[c] += 1; g_acc.hoist_early_wd[c] += wf_b2_loop_weight(depth[d]); }
        if (depth[etr_all[i]] < depth[d]) { g_acc.hoist_trans[c] += 1; g_acc.hoist_trans_wd[c] += wf_b2_loop_weight(depth[d]); }
        if (load_hoist[i]) g_acc.hoist_load_spec += 1;
        if (blocked_load[i]) { g_acc.load_blocked += 1; if (blocked_load[i] == 2) g_acc.load_blocked_cold += 1; }
        int kind = 2;
        if (c == CLS_ALU)
        {
            if (konst[i]) kind = 0;
            else
            {
                bool ao = uc.off[i + 1] > uc.off[i];
                for (uint32_t k = uc.off[i]; k < uc.off[i + 1]; k += 1)
                {
                    const WfOptInst* const us = &fn->insts[uc.user[k]];
                    const bool ok = uc.pbb[k] == BUSTER_WF_IR_BB_NONE &&
                                    ((us->op == WF_IR_OP_LOAD && us->op0 == i) ||
                                     (us->op == WF_IR_OP_STORE && us->op0 == i && us->op1 != i));
                    if (!ok) ao = false;
                }
                if (ao) kind = 1;
            }
        }
        const uint32_t p = P[i];
        if (getenv("PC_DEBUG") && p_debug_name(mod, fn))
        {
            printf("DBG row %u op %u cls %s D=%u(f=%.3f,d=%u) E=%u Et=%u L=%u(f=%.3f) P=%u(f=%.3f,d=%u) pos=%u\n", i, in->op,
                   cls_name[c], d, f[d], depth[d], e, etr[i], l, f[l], p, f[p], depth[p], pos[i]);
        }
        if (p != d && wf_opt_dom_dominates(&dt, d, p))
        {
            g_acc.sink[c] += 1;
            fn_sinks += 1;
            if (c == CLS_ALU)
            {
                g_acc.sk[kind] += 1;
                if (kind == 2) g_sink_other_op[in->op] += 1;
                if (f[p] < f[d]) { g_acc.skc[kind] += 1; g_acc.sk_wf[kind] += f[d] - f[p]; }
                g_acc.sk_wd[kind] += (int64_t)wf_b2_loop_weight(depth[d]) - (int64_t)wf_b2_loop_weight(depth[p]);
            }
            if (clean) g_acc.in_clean[c] += 1;
            if (f[p] < f[d])
            {
                g_acc.sink_cold[c] += 1;
                g_acc.sink_wf[c] += f[d] - f[p];
                if (c != CLS_REMAT) fn_sink_wf += f[d] - f[p];
                if (clean && c != CLS_REMAT) g_acc.sink_cold_wf_clean += f[d] - f[p];
            }
            else if (f[p] == f[d])
            {
                g_acc.sink_eq[c] += 1;
            }
            if (depth[p] < depth[d]) g_acc.sink_loopexit[c] += 1;
            if (depth[p] > depth[d]) g_acc.sink_deeper[c] += 1;
            g_acc.sink_wd[c] += (int64_t)wf_b2_loop_weight(depth[d]) - (int64_t)wf_b2_loop_weight(depth[p]);
            if (pos[i] > i)
            {
                g_acc.sink_lr[c] += pos[i] - i;
                if (call_pre[pos[i]] - call_pre[i + 1] != 0)
                {
                    g_acc.sink_xcall[c] += 1;
                    if (f[p] < f[d]) g_acc.sink_xcall_cold[c] += 1;
                }
            }
            else
            {
                g_acc.sink_lr_neg[c] += 1;
            }
        }
        else if (p != d && wf_opt_dom_dominates(&dt, p, d))
        {
            g_acc.hoist_click[c] += 1;
            if (c == CLS_ALU)
            {
                g_acc.hk[kind] += 1;
                if (kind == 2) g_hoist_other_op[in->op] += 1;
                g_acc.hk_wf[kind] += f[d] - f[p];
                g_acc.hk_wd[kind] += (int64_t)wf_b2_loop_weight(depth[d]) - (int64_t)wf_b2_loop_weight(depth[p]);
            }
            g_acc.hoist_click_wf[c] += f[d] - f[p];
            g_acc.hoist_click_wd[c] += wf_b2_loop_weight(depth[d]) - wf_b2_loop_weight(depth[p]);
            if (p != etr[i]) g_acc.hoist_not_pre[c] += 1;
            if (clean) g_acc.hoist_in_clean[c] += 1;
            const WfOptBlock* const pb = &fn->blocks[p];
            const uint32_t from = pb->inst_off + pb->inst_count;
            if (x.max_use[i] != UINT32_MAX && x.max_use[i] > from && call_pre[x.max_use[i]] - call_pre[from] != 0)
            {
                g_acc.hoist_xcall[c] += 1;
                if (c == CLS_ALU) g_acc.hk_xcall[kind] += 1;
            }
        }
    }
    free(etr_all); free(uc.cnt); free(uc.off); free(uc.user); free(uc.pbb); free(P); free(pos); free(lateT);
    free(blocked_load); free(load_hoist); free(konst);
    if (fn_sink_wf > 0.0) top_add(fn_sink_wf, fn->sym_id, ni, fn_sinks);
    (void)mod;

    free(x.inst_bb); free(x.live); free(x.wl); free(x.ddepth); free(x.late); free(x.min_use); free(x.max_use);
    free(x.reach); free(hdr_of); free(loop_parent); free(body_size); free(is_hdr); free(stack); free(mark);
    free(hdr_list); free(g); free(f); free(exit_sum); free(exit_done); free(call_pre); free(bar_pre); free(etr);
    scratch->used = s0;
    b2s->used = s1;
}

static uint8_t* read_file(const char* path, size_t* len)
{
    uint8_t* buf = NULL;
    FILE* const fp = fopen(path, "rb");
    if (fp)
    {
        fseek(fp, 0, SEEK_END);
        const long sz = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        buf = (uint8_t*)malloc((size_t)sz);
        if (buf && fread(buf, 1, (size_t)sz, fp) == (size_t)sz) *len = (size_t)sz;
        else { free(buf); buf = NULL; }
        fclose(fp);
    }
    return buf;
}

static uint64_t sum3(const uint64_t* a)
{
    return a[0] + a[1] + a[2];
}

static double sum3d(const double* a)
{
    return a[0] + a[1] + a[2];
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: place_census FILE.wfir [W_MOPS]\n");
        return 2;
    }
    const double w_mops = argc > 2 ? atof(argv[2]) : 0.0;
    size_t len = 0;
    uint8_t* const buf = read_file(argv[1], &len);
    WfOptModule mod;
    memset(&mod, 0, sizeof(mod));
    if (!buf || !wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u,
                                     32u * 1024u * 1024u, 131072u) ||
        !wf_opt_load_bin(buf, len, &mod))
    {
        fprintf(stderr, "place_census: cannot load %s\n", argv[1]);
        return 1;
    }
    WfOptIrArena scratch, b2s;
    memset(&scratch, 0, sizeof(scratch));
    memset(&b2s, 0, sizeof(b2s));
    wf_opt_ir_arena_init(&scratch, 1024u * 1024u * 1024u);
    wf_opt_ir_arena_init(&b2s, 1024u * 1024u * 1024u);
    for (uint32_t fi = 0; fi < mod.func_count; fi += 1) census_func(&mod, &mod.funcs[fi], &scratch, &b2s);

    const Acc* const a = &g_acc;
    printf("file %s\n", argv[1]);
    printf("funcs %lu skipped %lu blocks %lu rows %lu live_rows %lu live_wf %.1f live_wd %lu w_mops %.0f\n",
           (unsigned long)a->funcs, (unsigned long)a->skipped_funcs, (unsigned long)a->blocks, (unsigned long)a->rows,
           (unsigned long)a->live_rows, a->live_wf, (unsigned long)a->live_wd, w_mops);
    printf("%-6s %9s %9s %9s %9s %9s %9s %12s %12s %10s %9s %9s %9s\n", "class", "cand", "late<D", "lateCold", "sink",
           "sinkCold", "sinkLoopX", "sink_wf", "sink_wd", "lr_rows", "lr_neg", "xcall", "xcallCold", "deeper");
    for (int c = 0; c < CLS_COUNT; c += 1)
    {
        printf("%-6s %9lu %9lu %9lu %9lu %9lu %9lu %12.1f %12ld %10lu %9lu %9lu %9lu %9lu\n", cls_name[c],
               (unsigned long)a->cand[c], (unsigned long)a->late_below[c], (unsigned long)a->late_cond[c],
               (unsigned long)a->sink[c], (unsigned long)a->sink_cold[c], (unsigned long)a->sink_loopexit[c],
               a->sink_wf[c], (long)a->sink_wd[c], (unsigned long)a->sink_lr[c],
               (unsigned long)a->sink_lr_neg[c], (unsigned long)a->sink_xcall[c], (unsigned long)a->sink_xcall_cold[c],
               (unsigned long)a->sink_deeper[c]);
    }
    printf("late_cond_wf alu+load %.1f remat %.1f late_cond_wd alu+load %ld\n", a->late_cond_wf[1] + a->late_cond_wf[2],
           a->late_cond_wf[0], (long)(a->late_cond_wd[1] + a->late_cond_wd[2]));
    printf("load_sinks_blocked_by_barrier %lu (to a colder block %lu)\n", (unsigned long)a->load_blocked,
           (unsigned long)a->load_blocked_cold);
    printf("%-6s %9s %12s %9s %12s %12s %9s %9s\n", "class", "hoistE", "hoistE_wd", "hoistCk", "hoistCk_wf",
           "hoistCk_wd", "notEarly", "xcall", "hoistT", "hoistT_wd");
    for (int c = 0; c < CLS_COUNT; c += 1)
    {
        printf("%-6s %9lu %12lu %9lu %12.1f %12lu %9lu %9lu %9lu %12lu\n", cls_name[c], (unsigned long)a->hoist_early[c],
               (unsigned long)a->hoist_early_wd[c], (unsigned long)a->hoist_click[c], a->hoist_click_wf[c],
               (unsigned long)a->hoist_click_wd[c], (unsigned long)a->hoist_not_pre[c],
               (unsigned long)a->hoist_xcall[c], (unsigned long)a->hoist_trans[c], (unsigned long)a->hoist_trans_wd[c]);
    }
    printf("load_hoist_candidates_not_moved %lu\n", (unsigned long)a->hoist_load_spec);
    printf("in_clean_funcs sinks %lu/%lu hoists %lu/%lu sink_cold_wf %.1f/%.1f\n", (unsigned long)sum3(a->in_clean),
           (unsigned long)sum3(a->sink), (unsigned long)sum3(a->hoist_in_clean), (unsigned long)sum3(a->hoist_click),
           a->sink_cold_wf_clean, a->sink_wf[1] + a->sink_wf[2]);
    const double swf = a->sink_wf[1] + a->sink_wf[2];
    const double swd = (double)(a->sink_wd[1] + a->sink_wd[2]);
    printf("SUMMARY alu+load: sinks %lu (cold %lu) sink_wf/live_wf %.4f%% sink_wd/live_wd %.4f%% sink_wd/w_mops %.4f%% "
           "lr_rows %lu xcall %lu\n",
           (unsigned long)(a->sink[1] + a->sink[2]), (unsigned long)(a->sink_cold[1] + a->sink_cold[2]), 100.0 * swf / a->live_wf,
           100.0 * swd / (double)a->live_wd, w_mops > 0 ? 100.0 * swd / w_mops : 0.0,
           (unsigned long)(a->sink_lr[1] + a->sink_lr[2]), (unsigned long)(a->sink_xcall[1] + a->sink_xcall[2]));
    static const char* const kname[3] = { "const", "addr", "other" };
    for (int k = 0; k < 3; k += 1)
    {
        printf("ALU %-5s sinks %lu cold %lu sink_wf %.1f sink_wd %ld | hoists %lu hoist_wf %.1f (%.3f%% of live_wf) "
               "hoist_wd %ld (%.3f%% of w_mops) xcall %lu\n",
               kname[k], (unsigned long)a->sk[k], (unsigned long)a->skc[k], a->sk_wf[k], (long)a->sk_wd[k],
               (unsigned long)a->hk[k], a->hk_wf[k], 100.0 * a->hk_wf[k] / a->live_wf, (long)a->hk_wd[k],
               w_mops > 0 ? 100.0 * (double)a->hk_wd[k] / w_mops : 0.0, (unsigned long)a->hk_xcall[k]);
    }
    printf("ALU other hoists by op:");
    for (uint32_t o = 0; o < WF_IR_OP_COUNT; o += 1) if (g_hoist_other_op[o]) printf(" %u:%lu", o, (unsigned long)g_hoist_other_op[o]);
    printf("\nALU other sinks by op:");
    for (uint32_t o = 0; o < WF_IR_OP_COUNT; o += 1) if (g_sink_other_op[o]) printf(" %u:%lu", o, (unsigned long)g_sink_other_op[o]);
    printf("\n");
    for (uint32_t k = 0; k < TOP_N && g_top[k].wf > 0.0; k += 1)
    {
        printf("TOP %.1f %.*s rows=%u sinks=%u\n", g_top[k].wf, (int)mod.syms[g_top[k].sym].name_len,
               mod.str_pool + mod.syms[g_top[k].sym].name_off, g_top[k].rows, g_top[k].sinks);
    }
    return 0;
}
