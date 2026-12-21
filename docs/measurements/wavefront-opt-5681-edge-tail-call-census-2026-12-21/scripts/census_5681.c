// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// buster#5681 census: edge-move hoisting, post-allocation tail merging and rare-call sinking candidates on the
// physical machine ops (WfOptPhysMop) that main's B2 engine (c_wavefront_opt_b2_soa.c) allocates from a WFIRBIN1 dump.
// Counting only: nothing is transformed. Build from a buster checkout's root:
//   clang -std=c17 -O2 -march=native -fno-strict-aliasing -Wno-unused-function -Isrc -Itools/wavefront census_5681.c -o census_5681
//   ./census_5681 sqlite3.wfir [function names to report alone...]
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <buster/compiler/c_wavefront_opt_b2.h>
#include <buster/compiler/c_wavefront_opt_b2_soa.c>
#include <buster/compiler/c_wavefront_opt_b2_verify.c>

#define NONE8 BUSTER_WF_B2_REG_NONE

// ---------------------------------------------------------------------------
// Size model (an estimate: no WfOptPhysMop encoder exists on main yet, #5525)
// ---------------------------------------------------------------------------

static int is_xmm_op(const WfOptPhysMop* pm)
{
    return (pm->dst_reg != NONE8 && pm->dst_reg >= 16u && pm->dst_reg < 32u) ||
           (pm->src0_reg != NONE8 && pm->src0_reg >= 16u && pm->src0_reg < 32u);
}

static int reg_hi(uint8_t r)
{
    return r != NONE8 && r < 16u && r >= 8u;
}

static uint32_t est_bytes(const WfOptPhysMop* pm)
{
    uint32_t n = 0u;
    switch (pm->op)
    {
    case WF_MOP2_NOP:
    case WF_MOP2_MOV_UNDEF:
    case WF_MOP2_PARAM_IN:
        n = 0u;
        break;
    case WF_MOP2_MOV_RI64:
        n = 10u;
        break;
    case WF_MOP2_CALL_REL:
        n = 5u;
        break;
    case WF_MOP2_RET:
        n = 1u;
        break;
    case WF_MOP2_JMP:
        n = 5u;
        break;
    case WF_MOP2_JCC:
        n = 6u;
        break;
    case WF_MOP2_UD2:
        n = 2u;
        break;
    case WF_MOP2_MEMCPY:
    case WF_MOP2_MEMMOVE:
    case WF_MOP2_MEMSET:
        n = 8u;
        break;
    default:
    {
        if (is_xmm_op(pm))
        {
            n = 4u; // VEX2/VEX3 + opcode + modrm (average)
        }
        else
        {
            n = 2u; // opcode + modrm
            if (pm->width == 8u || reg_hi(pm->dst_reg) || reg_hi(pm->src0_reg) || reg_hi(pm->src1_reg) ||
                reg_hi(pm->idx_reg))
            {
                n += 1u; // REX
            }
            if (pm->width == 2u)
            {
                n += 1u; // 66
            }
        }
        if ((pm->flags & BUSTER_WF_PMOP_F_HAS_MEM) != 0u || pm->op == WF_MOP2_SPILL_STORE ||
            pm->op == WF_MOP2_RELOAD_LOAD || pm->op == WF_MOP2_LEA_FRAME || pm->op == WF_MOP2_LEA_RIP ||
            pm->op == WF_MOP2_MOV_FCONST)
        {
            if ((pm->flags & BUSTER_WF_PMOP_F_MEM_RIP) != 0u || pm->op == WF_MOP2_LEA_RIP || pm->op == WF_MOP2_MOV_FCONST)
            {
                n += 4u;
            }
            else if (pm->disp == 0 && (pm->flags & BUSTER_WF_PMOP_F_MEM_FRAME) == 0u && pm->op != WF_MOP2_SPILL_STORE &&
                     pm->op != WF_MOP2_RELOAD_LOAD && pm->op != WF_MOP2_LEA_FRAME)
            {
                n += 0u;
            }
            else if (pm->disp >= -128 && pm->disp <= 127)
            {
                n += 1u;
            }
            else
            {
                n += 4u;
            }
            if (pm->idx_reg != NONE8)
            {
                n += 1u;
            }
        }
        if ((pm->flags & BUSTER_WF_PMOP_F_HAS_IMM) != 0u || pm->op == WF_MOP2_MOV_RI32)
        {
            n += (pm->cc_scale & 0x40u) != 0u ? 1u : (pm->width == 2u ? 2u : 4u);
        }
        break;
    }
    }
    return n;
}

// ---------------------------------------------------------------------------
// Register effects of edge ops
// ---------------------------------------------------------------------------

static uint64_t rbit(uint8_t r)
{
    return r < 64u ? (UINT64_C(1) << r) : 0u;
}

enum EdgeOpKind
{
    EK_REG = 0,    // register-only and flag-free: mov rr, xchg rr, mov imm, lea, fp const from rodata
    EK_RELOAD = 1, // reads a spill slot into a register
    EK_STORE = 2,  // writes a spill slot
    EK_OTHER = 3,
};

static int edge_op_kind(const WfOptPhysMop* pm)
{
    int k = EK_OTHER;
    switch (pm->op)
    {
    case WF_MOP2_MOV_RR:
    case WF_MOP2_XCHG_RR:
    case WF_MOP2_MOV_RI32:
    case WF_MOP2_MOV_RI64:
    case WF_MOP2_MOV_FCONST:
    case WF_MOP2_LEA_RIP:
    case WF_MOP2_LEA_FRAME:
    case WF_MOP2_MOV_UNDEF:
        k = EK_REG;
        break;
    case WF_MOP2_RELOAD_LOAD:
        k = EK_RELOAD;
        break;
    case WF_MOP2_SPILL_STORE:
        k = EK_STORE;
        break;
    default:
        break;
    }
    return k;
}

static uint64_t op_writes(const WfOptPhysMop* pm)
{
    uint64_t w = 0u;
    if (pm->op == WF_MOP2_XCHG_RR)
    {
        w = rbit(pm->dst_reg) | rbit(pm->src0_reg);
    }
    else if (pm->op != WF_MOP2_SPILL_STORE && pm->op != WF_MOP2_MOV_UNDEF)
    {
        w = rbit(pm->dst_reg);
    }
    return w;
}

static uint64_t op_reads(const WfOptPhysMop* pm)
{
    uint64_t r = rbit(pm->src0_reg) | rbit(pm->src1_reg) | rbit(pm->idx_reg);
    if (pm->op == WF_MOP2_XCHG_RR)
    {
        r |= rbit(pm->dst_reg);
    }
    return r;
}

// ---------------------------------------------------------------------------
// Accumulators
// ---------------------------------------------------------------------------

#define NCLS 4
static const char* const cls_name[NCLS] = { "forward", "back", "loop-exit", "multiway" };

typedef struct Acc Acc;
struct Acc
{
    uint64_t funcs;
    uint64_t blocks;
    uint64_t pmops;      // as the record counts them (no MOV_UNDEF / PARAM_IN)
    uint64_t pmop_bytes; // estimate
    uint64_t edge_ops;
    uint64_t edge_bytes;
    uint64_t w_mops;
    uint64_t w_edge;
    double fw_mops; // fan-out-scaled
    double fw_edge;

    // edges with moves by placement
    uint64_t e_moves_1succ;     // moves at the end of the source block (no extra block)
    uint64_t e_moves_1pred;     // moves at the head of the target (no extra block)
    uint64_t e_crit;            // critical: a stub block (moves + jmp)
    uint64_t e_crit_ops;
    uint64_t e_crit_cond;       // ... out of a two-way branch
    uint64_t e_crit_multi;      // ... out of a multiway branch
    uint64_t w_crit;            // stub jmp weight
    double fw_crit;

    // edge ops by edge class
    uint64_t ops_by_cls[NCLS];
    uint64_t wops_by_cls[NCLS];
    double fwops_by_cls[NCLS];
    // edge ops by target fan-in
    uint64_t ops_into_join8;  // target has >= 8 preds
    uint64_t ops_in_dispatch; // source block reached through a multiway branch (fan-out scale > 1)
    double fwops_in_dispatch;
    uint64_t wops_in_dispatch;
    uint64_t ops_kind[4];

    // 1. edge hoist (critical edges out of two-way branches)
    uint64_t h_cand;          // crit edges out of a JCC block
    uint64_t h_regonly;       // all ops register-only and flag-free
    uint64_t h_regreload;     // register-only or slot reloads
    uint64_t h_ok_jcc;        // regonly + written regs dead on the other side: moves between flag setter and jcc
    uint64_t h_ok_cmp;        // ... and not read by the flag setter: moves before it (keeps cmp+jcc fusion)
    uint64_t h_ok_cmp_reload; // reg-or-reload, before the flag setter
    uint64_t h_ok_by_cls[NCLS];
    uint64_t h_ok_moves;      // ops in h_ok_cmp edges
    uint64_t h_ok_moves_hist[5]; // 1,2,3,4,5+
    uint64_t h_ok_blocks;     // blocks with at least one hoistable edge
    uint64_t h_both_crit;     // two-way blocks with both edges critical with moves
    uint64_t h_fail_live;     // regonly but a written reg is live on the other side
    uint64_t h_fail_cmp;      // ... only conflict is the flag setter's sources
    // weighted, for h_ok_cmp: saved = w(edge) (one jmp), added = moves * w(other edge)
    uint64_t h_w_saved;
    uint64_t h_w_added;
    double h_fw_saved;
    double h_fw_added;
    uint64_t h_win;           // w_saved > w_added (other side colder)
    uint64_t h_win_saved;
    uint64_t h_win_added;
    uint64_t h_tie;           // equal weights: one jmp against n movs
    uint64_t h_lose;
    uint64_t h_bytes_saved;   // stub jmp (2 or 5, take 2) per hoist, an estimate

    // 2. tail merge
    uint64_t t_blocks;        // blocks ending in jmp (one successor) or ret
    uint64_t t_groups;        // targets with >= 2 such blocks
    uint64_t t_pairs2;        // adjacent pairs in sorted order sharing >= 2 ops
    uint64_t t_ops_saved;     // sum of shared tail ops over those pairs
    uint64_t t_bytes_saved;
    uint64_t t_ops_saved_ret;
    uint64_t t_bytes_saved_ret;
    uint64_t t_ops_saved_same; // only pairs with equal loop depth
    uint64_t t_bytes_saved_same;
    uint64_t t_ops_edge;       // shared ops that are edge moves
    uint64_t t_ops_spill;      // shared ops that are spill/reload
    uint64_t t_ops_remat;      // shared ops that are constant materializations
    uint64_t t_len_hist[6];    // 2,3,4,5-8,9-16,17+
    uint64_t t_w_ops_saved;    // weighted by the deeper block's weight (static size only, no speed)

    // 3. rare-call sink
    uint64_t c_shapes;         // in-loop diamond-less triangle: B -jcc-> S (call, 1 pred, 1 succ == T), T
    uint64_t c_eq_side;        // S on the equal/zero side
    uint64_t c_cond_true;      // S on the condition-true side, any cc
    uint64_t c_w;              // weight of B for all shapes
    double c_fw;
    uint64_t c_w_eq;
    double c_fw_eq;
    uint64_t c_noret;          // in-loop: S has no successors (ret / ud2 / noreturn), reached from a jcc
    uint64_t c_w_noret;
    uint64_t c_shapes_outer;   // same triangle outside loops (for scale)
    uint64_t c_eq_outer;
    uint64_t c_s_ops;          // ops in S blocks (in-loop shapes)
    uint64_t c_s_bytes;

    // sanity
    uint64_t jcc_blocks;
    uint64_t jcc_target_ok;
    uint64_t jcc_prev_flagset;
    uint64_t one_succ_end_jmp;
    uint64_t one_succ_blocks;
};

static Acc g_tot;
static int g_show;

static double fw_of(uint64_t w, uint32_t fan)
{
    return (double)w / (double)fan;
}

typedef struct TailRec TailRec;
struct TailRec
{
    uint32_t key;     // target block, or UINT32_MAX - 1 for ret
    uint32_t len;     // ops in tail seq
    uint32_t off;     // into seq buffer
    uint32_t depth;
    uint32_t b;
};

static const WfOptPhysMop* g_seq;
static int tail_cmp(const void* pa, const void* pb)
{
    const TailRec* a = (const TailRec*)pa;
    const TailRec* b = (const TailRec*)pb;
    int r = 0;
    if (a->key != b->key)
    {
        r = a->key < b->key ? -1 : 1;
    }
    else
    {
        uint32_t i = 0u;
        while (r == 0 && i < a->len && i < b->len)
        {
            // compare from the end backwards
            const WfOptPhysMop* x = &g_seq[a->off + a->len - 1u - i];
            const WfOptPhysMop* y = &g_seq[b->off + b->len - 1u - i];
            r = memcmp(x, y, sizeof(WfOptPhysMop));
            i += 1u;
        }
        if (r == 0 && a->len != b->len)
        {
            r = a->len < b->len ? -1 : 1;
        }
        if (r == 0)
        {
            r = a->b < b->b ? -1 : (a->b > b->b ? 1 : 0);
        }
    }
    return r;
}

static int is_call(uint8_t op)
{
    return op == WF_MOP2_CALL_REL || op == WF_MOP2_CALL_IND;
}

static int is_flag_setter(uint8_t op)
{
    return op == WF_MOP2_CMP_RR || op == WF_MOP2_CMP_RI || op == WF_MOP2_CMP_RM || op == WF_MOP2_TEST_RR ||
           op == WF_MOP2_TEST_RI || op == WF_MOP2_UCOMIS_RR || op == WF_MOP2_UCOMIS_RM;
}

// Find the last real op index in a block, skipping zero-byte markers; returns UINT32_MAX if none.
static uint32_t last_real(const WfOptB2FuncOut* out, uint32_t b, uint32_t skip_from_end)
{
    uint32_t r = UINT32_MAX;
    const uint32_t off = out->bb_pmop_off[b];
    uint32_t n = out->bb_pmop_cnt[b];
    uint32_t skipped = 0u;
    while (n > 0u && r == UINT32_MAX)
    {
        n -= 1u;
        const uint8_t op = out->pmops[off + n].op;
        if (op != WF_MOP2_MOV_UNDEF && op != WF_MOP2_PARAM_IN && op != WF_MOP2_NOP)
        {
            if (skipped == skip_from_end)
            {
                r = off + n;
            }
            skipped += 1u;
        }
    }
    return r;
}

static void census_func(const WfOptFunc* fn, const WfOptB2FuncOut* out, Acc* a, WfOptIrArena* ar)
{
    const size_t saved = ar->used;
    const uint32_t nb = fn->block_count;
    const uint32_t nbz = nb == 0u ? 1u : nb;
    uint32_t* idom = (uint32_t*)wf_opt_ir_arena_alloc(ar, nbz * sizeof(uint32_t), 64u);
    uint32_t* fan = (uint32_t*)wf_opt_ir_arena_alloc(ar, nbz * sizeof(uint32_t), 64u);
    uint64_t* livein = (uint64_t*)wf_opt_ir_arena_zalloc(ar, nbz * sizeof(uint64_t), 64u);
    const uint32_t* rpo = out->rpo_order;
    const uint32_t* rn = out->rpo_num;
    const uint32_t* depth = out->loop_depth;

    a->funcs += 1u;

    // Dominators (Cooper-Harvey-Kennedy over the engine's RPO).
    for (uint32_t b = 0u; b < nb; b += 1u)
    {
        idom[b] = UINT32_MAX;
    }
    if (out->rpo_count > 0u)
    {
        idom[rpo[0]] = rpo[0];
        int changed = 1;
        while (changed)
        {
            changed = 0;
            for (uint32_t ri = 1u; ri < out->rpo_count; ri += 1u)
            {
                const uint32_t b = rpo[ri];
                const WfOptBlock* blk = &fn->blocks[b];
                uint32_t nd = UINT32_MAX;
                for (uint32_t q = 0u; q < blk->pred_count; q += 1u)
                {
                    const uint32_t p = fn->preds[blk->pred_off + q];
                    if (rn[p] == UINT32_MAX || idom[p] == UINT32_MAX)
                    {
                        continue;
                    }
                    if (nd == UINT32_MAX)
                    {
                        nd = p;
                    }
                    else
                    {
                        uint32_t x = p;
                        uint32_t y = nd;
                        while (x != y)
                        {
                            while (rn[x] > rn[y])
                            {
                                x = idom[x];
                            }
                            while (rn[y] > rn[x])
                            {
                                y = idom[y];
                            }
                        }
                        nd = x;
                    }
                }
                if (nd != idom[b])
                {
                    idom[b] = nd;
                    changed = 1;
                }
            }
        }
    }

    // Fan-out scale (#5680's proposal): a block that is a direct successor of a multiway branch it is
    // dominated by, and is not a join (<= 2 preds), runs on 1/D of the branch's executions.
    for (uint32_t ri = 0u; ri < out->rpo_count; ri += 1u)
    {
        const uint32_t b = rpo[ri];
        uint32_t f = 1u;
        if (ri > 0u)
        {
            const uint32_t p = idom[b];
            f = fan[p];
            const WfOptBlock* pb = &fn->blocks[p];
            if (pb->succ_count > 2u && fn->blocks[b].pred_count <= 2u)
            {
                int is_succ = 0;
                uint32_t distinct = 0u;
                for (uint32_t s = 0u; s < pb->succ_count; s += 1u)
                {
                    const uint32_t t = fn->succs[pb->succ_off + s];
                    int dup = 0;
                    for (uint32_t s2 = 0u; s2 < s; s2 += 1u)
                    {
                        dup |= fn->succs[pb->succ_off + s2] == t;
                    }
                    distinct += dup ? 0u : 1u;
                    is_succ |= t == b;
                }
                if (is_succ && distinct > 1u)
                {
                    f = f * distinct;
                    if (f > 1000000u)
                    {
                        f = 1000000u;
                    }
                }
            }
            if (depth[b] < depth[p])
            {
                f = 1u;
            }
        }
        fan[b] = f;
    }

    // Physical registers live at each block's entry (values in registers; rematerializable values are absent).
    for (uint32_t ri = 0u; ri < out->rpo_count; ri += 1u)
    {
        const uint32_t b = rpo[ri];
        uint64_t m = 0u;
        for (uint32_t k = 0u; k < out->bb_entry_cnt[b]; k += 1u)
        {
            const WfOptB2EntryLoc* el = &out->bb_entries[out->bb_entry_off[b] + k];
            m |= rbit(el->reg);
        }
        livein[b] = m;
    }

    // Tail records
    TailRec* tr = (TailRec*)wf_opt_ir_arena_alloc(ar, nbz * sizeof(TailRec), 64u);
    uint32_t ntr = 0u;
    WfOptPhysMop* seq = (WfOptPhysMop*)wf_opt_ir_arena_alloc(
        ar, ((size_t)out->pmop_count + (size_t)out->edge_mop_count + 64u) * sizeof(WfOptPhysMop), 64u);
    uint32_t nseq = 0u;

    for (uint32_t ri = 0u; ri < out->rpo_count; ri += 1u)
    {
        const uint32_t b = rpo[ri];
        const WfOptBlock* blk = &fn->blocks[b];
        const uint64_t w = wf_b2_loop_weight(depth[b]);
        a->blocks += 1u;
        for (uint32_t mi = 0u; mi < out->bb_pmop_cnt[b]; mi += 1u)
        {
            const WfOptPhysMop* pm = &out->pmops[out->bb_pmop_off[b] + mi];
            if (pm->op == WF_MOP2_MOV_UNDEF || pm->op == WF_MOP2_PARAM_IN)
            {
                continue;
            }
            a->pmops += 1u;
            a->pmop_bytes += est_bytes(pm);
            a->w_mops += w;
            a->fw_mops += fw_of(w, fan[b]);
        }

        // ---- edges
        for (uint32_t s = 0u; s < blk->succ_count; s += 1u)
        {
            const uint32_t e = blk->succ_off + s;
            const uint32_t ec = out->edge_mop_cnt[e];
            if (ec == 0u)
            {
                continue;
            }
            const uint32_t t = fn->succs[e];
            const uint32_t ed = depth[b] < depth[t] ? depth[b] : depth[t];
            const uint64_t ew = wf_b2_loop_weight(ed);
            const uint32_t efan = fan[b] > fan[t] ? fan[b] : fan[t];
            int cls = 0;
            if (blk->succ_count > 2u)
            {
                cls = 3;
            }
            else if (rn[t] <= rn[b])
            {
                cls = 1;
            }
            else if (depth[t] < depth[b])
            {
                cls = 2;
            }
            uint32_t real = 0u;
            for (uint32_t mi = 0u; mi < ec; mi += 1u)
            {
                const WfOptPhysMop* pm = &out->edge_mops[out->edge_mop_off[e] + mi];
                if (pm->op == WF_MOP2_MOV_UNDEF)
                {
                    continue;
                }
                real += 1u;
                a->edge_ops += 1u;
                a->edge_bytes += est_bytes(pm);
                a->ops_kind[edge_op_kind(pm)] += 1u;
            }
            a->w_edge += ew * real;
            a->w_mops += ew * real;
            a->fw_edge += fw_of(ew, efan) * real;
            a->fw_mops += fw_of(ew, efan) * real;
            a->ops_by_cls[cls] += real;
            a->wops_by_cls[cls] += ew * real;
            a->fwops_by_cls[cls] += fw_of(ew, efan) * real;
            if (fn->blocks[t].pred_count >= 8u)
            {
                a->ops_into_join8 += real;
            }
            if (fan[b] > 1u)
            {
                a->ops_in_dispatch += real;
                a->wops_in_dispatch += ew * real;
                a->fwops_in_dispatch += fw_of(ew, efan) * real;
            }
            if (blk->succ_count == 1u)
            {
                a->e_moves_1succ += 1u;
            }
            else if (fn->blocks[t].pred_count == 1u)
            {
                a->e_moves_1pred += 1u;
            }
            else
            {
                a->e_crit += 1u;
                a->e_crit_ops += real;
                a->w_crit += ew;
                a->w_edge += ew;
                a->w_mops += ew;
                a->fw_crit += fw_of(ew, efan);
                a->fw_edge += fw_of(ew, efan);
                a->fw_mops += fw_of(ew, efan);
                if (blk->succ_count == 2u)
                {
                    a->e_crit_cond += 1u;
                }
                else
                {
                    a->e_crit_multi += 1u;
                }
            }
        }

        // ---- 1. edge hoist on two-way branches
        if (blk->succ_count == 2u)
        {
            const uint32_t lj = last_real(out, b, 0u);
            const uint32_t lf = last_real(out, b, 1u);
            if (lj != UINT32_MAX && out->pmops[lj].op == WF_MOP2_JCC)
            {
                const WfOptPhysMop* jcc = &out->pmops[lj];
                const uint32_t s0 = fn->succs[blk->succ_off];
                const uint32_t s1 = fn->succs[blk->succ_off + 1u];
                a->jcc_blocks += 1u;
                if ((uint32_t)jcc->disp == s0 || (uint32_t)jcc->disp == s1)
                {
                    a->jcc_target_ok += 1u;
                }
                const WfOptPhysMop* fs = (lf != UINT32_MAX && is_flag_setter(out->pmops[lf].op)) ? &out->pmops[lf] : NULL;
                if (fs != NULL)
                {
                    a->jcc_prev_flagset += 1u;
                }
                uint32_t ncrit = 0u;
                int any_ok = 0;
                for (uint32_t s = 0u; s < 2u; s += 1u)
                {
                    const uint32_t e = blk->succ_off + s;
                    const uint32_t t = fn->succs[e];
                    const uint32_t eo = blk->succ_off + (1u - s);
                    const uint32_t o = fn->succs[eo];
                    if (out->edge_mop_cnt[e] == 0u || fn->blocks[t].pred_count <= 1u || t == o)
                    {
                        continue;
                    }
                    ncrit += 1u;
                    a->h_cand += 1u;
                    int regonly = 1;
                    int regreload = 1;
                    uint64_t wr = 0u;
                    uint32_t nm = 0u;
                    for (uint32_t mi = 0u; mi < out->edge_mop_cnt[e]; mi += 1u)
                    {
                        const WfOptPhysMop* pm = &out->edge_mops[out->edge_mop_off[e] + mi];
                        const int k = edge_op_kind(pm);
                        regonly &= k == EK_REG;
                        regreload &= k == EK_REG || k == EK_RELOAD;
                        wr |= op_writes(pm);
                        nm += pm->op != WF_MOP2_MOV_UNDEF ? 1u : 0u;
                    }
                    // what must survive on the other side: its live-in registers, and the sources its own edge ops read
                    uint64_t other = livein[o];
                    for (uint32_t mi = 0u; mi < out->edge_mop_cnt[eo]; mi += 1u)
                    {
                        other |= op_reads(&out->edge_mops[out->edge_mop_off[eo] + mi]);
                    }
                    const uint64_t fsr = fs != NULL ? op_reads(fs) : ~UINT64_C(0);
                    if (regonly)
                    {
                        a->h_regonly += 1u;
                    }
                    if (regreload)
                    {
                        a->h_regreload += 1u;
                    }
                    if (regonly && (wr & other) == 0u)
                    {
                        a->h_ok_jcc += 1u;
                    }
                    if (regreload && (wr & other) == 0u && (wr & fsr) == 0u)
                    {
                        a->h_ok_cmp_reload += 1u;
                    }
                    if (regonly && (wr & other) != 0u)
                    {
                        a->h_fail_live += 1u;
                    }
                    if (regonly && (wr & other) == 0u && (wr & fsr) != 0u)
                    {
                        a->h_fail_cmp += 1u;
                    }
                    if (regonly && (wr & other) == 0u && (wr & fsr) == 0u)
                    {
                        any_ok = 1;
                        a->h_ok_cmp += 1u;
                        a->h_ok_moves += nm;
                        a->h_ok_moves_hist[nm >= 5u ? 4u : (nm == 0u ? 0u : nm - 1u)] += 1u;
                        int cls = 0;
                        if (rn[t] <= rn[b])
                        {
                            cls = 1;
                        }
                        else if (depth[t] < depth[b])
                        {
                            cls = 2;
                        }
                        a->h_ok_by_cls[cls] += 1u;
                        const uint32_t ed = depth[b] < depth[t] ? depth[b] : depth[t];
                        const uint32_t od = depth[b] < depth[o] ? depth[b] : depth[o];
                        const uint64_t we = wf_b2_loop_weight(ed);
                        const uint64_t wo = wf_b2_loop_weight(od);
                        const uint32_t fe = fan[b] > fan[t] ? fan[b] : fan[t];
                        const uint32_t fo = fan[b] > fan[o] ? fan[b] : fan[o];
                        a->h_w_saved += we;
                        a->h_w_added += wo * nm;
                        a->h_fw_saved += fw_of(we, fe);
                        a->h_fw_added += fw_of(wo, fo) * nm;
                        if (we > wo * nm)
                        {
                            a->h_win += 1u;
                            a->h_win_saved += we;
                            a->h_win_added += wo * nm;
                        }
                        else if (we == wo)
                        {
                            a->h_tie += 1u;
                        }
                        else
                        {
                            a->h_lose += 1u;
                        }
                        a->h_bytes_saved += 2u;
                    }
                }
                if (ncrit == 2u)
                {
                    a->h_both_crit += 1u;
                }
                if (any_ok)
                {
                    a->h_ok_blocks += 1u;
                }

                // ---- 3. rare-call sink: B -jcc-> {S, T}, S: one pred, one succ == T, contains a call
                for (uint32_t s = 0u; s < 2u; s += 1u)
                {
                    const uint32_t sb = fn->succs[blk->succ_off + s];
                    const uint32_t tb = fn->succs[blk->succ_off + (1u - s)];
                    const WfOptBlock* sblk = &fn->blocks[sb];
                    if (sb == tb || sb == b || sblk->pred_count != 1u)
                    {
                        continue;
                    }
                    int has_call = 0;
                    for (uint32_t mi = 0u; mi < out->bb_pmop_cnt[sb]; mi += 1u)
                    {
                        has_call |= is_call(out->pmops[out->bb_pmop_off[sb] + mi].op);
                    }
                    const uint8_t cc = (uint8_t)(jcc->cc_scale & 0x0Fu);
                    const int s_on_true = (uint32_t)jcc->disp == sb;
                    const int eq_side = (cc == 4u && s_on_true) || (cc == 5u && !s_on_true);
                    if (sblk->succ_count == 1u && fn->succs[sblk->succ_off] == tb && has_call)
                    {
                        if (depth[b] >= 1u && depth[sb] >= depth[b])
                        {
                            const uint64_t wb = wf_b2_loop_weight(depth[b]);
                            a->c_shapes += 1u;
                            a->c_w += wb;
                            a->c_fw += fw_of(wb, fan[b]);
                            a->c_eq_side += eq_side ? 1u : 0u;
                            a->c_w_eq += eq_side ? wb : 0u;
                            a->c_fw_eq += eq_side ? fw_of(wb, fan[b]) : 0.0;
                            a->c_cond_true += s_on_true ? 1u : 0u;
                            for (uint32_t mi = 0u; mi < out->bb_pmop_cnt[sb]; mi += 1u)
                            {
                                const WfOptPhysMop* pm = &out->pmops[out->bb_pmop_off[sb] + mi];
                                if (pm->op != WF_MOP2_MOV_UNDEF && pm->op != WF_MOP2_PARAM_IN)
                                {
                                    a->c_s_ops += 1u;
                                    a->c_s_bytes += est_bytes(pm);
                                }
                            }
                        }
                        else if (depth[b] == 0u)
                        {
                            a->c_shapes_outer += 1u;
                            a->c_eq_outer += eq_side ? 1u : 0u;
                        }
                    }
                    if (sblk->succ_count == 0u && depth[b] >= 1u)
                    {
                        a->c_noret += 1u;
                        a->c_w_noret += wf_b2_loop_weight(depth[b]);
                    }
                }
            }
        }

        // ---- 2. tail records: blocks ending in jmp (one successor) or ret
        const uint32_t lj = last_real(out, b, 0u);
        if (blk->succ_count == 1u)
        {
            a->one_succ_blocks += 1u;
        }
        if (lj != UINT32_MAX &&
            ((blk->succ_count == 1u && out->pmops[lj].op == WF_MOP2_JMP) ||
             (blk->succ_count == 0u && out->pmops[lj].op == WF_MOP2_RET)))
        {
            if (blk->succ_count == 1u)
            {
                a->one_succ_end_jmp += 1u;
            }
            TailRec r;
            r.key = blk->succ_count == 1u ? fn->succs[blk->succ_off] : UINT32_MAX - 1u;
            r.off = nseq;
            r.depth = depth[b];
            r.b = b;
            const uint32_t off = out->bb_pmop_off[b];
            for (uint32_t mi = off; mi < lj; mi += 1u)
            {
                const WfOptPhysMop* pm = &out->pmops[mi];
                if (pm->op != WF_MOP2_MOV_UNDEF && pm->op != WF_MOP2_PARAM_IN && pm->op != WF_MOP2_NOP)
                {
                    seq[nseq] = *pm;
                    nseq += 1u;
                }
            }
            if (blk->succ_count == 1u)
            {
                const uint32_t e = blk->succ_off;
                for (uint32_t mi = 0u; mi < out->edge_mop_cnt[e]; mi += 1u)
                {
                    const WfOptPhysMop* pm = &out->edge_mops[out->edge_mop_off[e] + mi];
                    if (pm->op != WF_MOP2_MOV_UNDEF)
                    {
                        WfOptPhysMop q = *pm;
                        q.flags |= BUSTER_WF_PMOP_F_EDGE_MOVE; // mark for the census; equal ops compare equal anyway
                        seq[nseq] = q;
                        nseq += 1u;
                    }
                }
            }
            r.len = nseq - r.off;
            if (blk->succ_count == 0u)
            {
                // the ret itself is shared too
                seq[nseq] = out->pmops[lj];
                nseq += 1u;
                r.len += 1u;
            }
            tr[ntr] = r;
            ntr += 1u;
        }
    }

    a->t_blocks += ntr;
    g_seq = seq;
    qsort(tr, ntr, sizeof(TailRec), tail_cmp);
    for (uint32_t i = 1u; i < ntr; i += 1u)
    {
        const TailRec* x = &tr[i - 1u];
        const TailRec* y = &tr[i];
        if (x->key != y->key)
        {
            continue;
        }
        if (i < 2u || tr[i - 2u].key != x->key)
        {
            a->t_groups += 1u;
        }
        uint32_t l = 0u;
        while (l < x->len && l < y->len &&
               memcmp(&seq[x->off + x->len - 1u - l], &seq[y->off + y->len - 1u - l], sizeof(WfOptPhysMop)) == 0)
        {
            l += 1u;
        }
        if (g_show && l >= 17u)
        {
            printf("SHOW key=%u blocks %u,%u depth %u,%u shared %u of %u,%u:", x->key, x->b, y->b, x->depth, y->depth, l,
                   x->len, y->len);
            for (uint32_t k = l; k > 0u; k -= 1u)
            {
                const WfOptPhysMop* pm = &seq[y->off + y->len - k];
                printf(" %u%s", pm->op, (pm->flags & BUSTER_WF_PMOP_F_EDGE_MOVE) != 0u ? "e" : "");
            }
            printf("\n");
        }
        if (l >= 2u)
        {
            uint32_t bytes = 0u;
            for (uint32_t k = 0u; k < l; k += 1u)
            {
                const WfOptPhysMop* pm = &seq[y->off + y->len - 1u - k];
                bytes += est_bytes(pm);
                if ((pm->flags & BUSTER_WF_PMOP_F_EDGE_MOVE) != 0u)
                {
                    a->t_ops_edge += 1u;
                }
                if (pm->op == WF_MOP2_SPILL_STORE || pm->op == WF_MOP2_RELOAD_LOAD)
                {
                    a->t_ops_spill += 1u;
                }
                if (pm->op == WF_MOP2_MOV_RI32 || pm->op == WF_MOP2_MOV_RI64 || pm->op == WF_MOP2_MOV_FCONST ||
                    pm->op == WF_MOP2_LEA_RIP || pm->op == WF_MOP2_LEA_FRAME)
                {
                    a->t_ops_remat += 1u;
                }
            }
            a->t_pairs2 += 1u;
            a->t_ops_saved += l;
            a->t_bytes_saved += bytes;
            const uint32_t dd = x->depth > y->depth ? x->depth : y->depth;
            a->t_w_ops_saved += wf_b2_loop_weight(dd) * l;
            if (x->key == UINT32_MAX - 1u)
            {
                a->t_ops_saved_ret += l;
                a->t_bytes_saved_ret += bytes;
            }
            if (x->depth == y->depth)
            {
                a->t_ops_saved_same += l;
                a->t_bytes_saved_same += bytes;
            }
            a->t_len_hist[l <= 4u ? l - 2u : (l <= 8u ? 3u : (l <= 16u ? 4u : 5u))] += 1u;
        }
    }
    ar->used = saved;
}

static void acc_add(Acc* d, const Acc* s)
{
    uint64_t* dp = (uint64_t*)d;
    const uint64_t* sp = (const uint64_t*)s;
    // integers and doubles are all 8 bytes wide: add the doubles by name, the integers word by word
    _Static_assert(sizeof(Acc) % 8u == 0u, "Acc must be 8-byte fields");
#define ADD_D(f) d->f += s->f
    ADD_D(fw_mops);
    ADD_D(fw_edge);
    ADD_D(fw_crit);
    ADD_D(h_fw_saved);
    ADD_D(h_fw_added);
    ADD_D(c_fw);
    ADD_D(c_fw_eq);
    ADD_D(fwops_in_dispatch);
    for (int i = 0; i < NCLS; i += 1)
    {
        ADD_D(fwops_by_cls[i]);
    }
#undef ADD_D
    const size_t doff[] = {
        offsetof(Acc, fw_mops),           offsetof(Acc, fw_edge),    offsetof(Acc, fw_crit),
        offsetof(Acc, h_fw_saved),        offsetof(Acc, h_fw_added), offsetof(Acc, c_fw),
        offsetof(Acc, c_fw_eq),           offsetof(Acc, fwops_in_dispatch),
        offsetof(Acc, fwops_by_cls) + 0u, offsetof(Acc, fwops_by_cls) + 8u,
        offsetof(Acc, fwops_by_cls) + 16u, offsetof(Acc, fwops_by_cls) + 24u,
    };
    for (size_t i = 0u; i < sizeof(Acc) / 8u; i += 1u)
    {
        int is_d = 0;
        for (size_t k = 0u; k < sizeof(doff) / sizeof(doff[0]); k += 1u)
        {
            is_d |= doff[k] == i * 8u;
        }
        if (!is_d)
        {
            dp[i] += sp[i];
        }
    }
}

static void print_acc(const char* name, const Acc* a)
{
    printf("== %s\n", name);
    printf("funcs %lu blocks %lu pmops %lu (est %lu B) edge_ops %lu (est %lu B) w_mops %lu w_edge %lu fw_mops %.0f fw_edge %.0f\n",
           a->funcs, a->blocks, a->pmops, a->pmop_bytes, a->edge_ops, a->edge_bytes, a->w_mops, a->w_edge, a->fw_mops,
           a->fw_edge);
    printf("edges_with_moves: at_source_end %lu at_target_head %lu critical %lu (two-way %lu, multiway %lu) crit_ops %lu w_crit %lu fw_crit %.0f\n",
           a->e_moves_1succ, a->e_moves_1pred, a->e_crit, a->e_crit_cond, a->e_crit_multi, a->e_crit_ops, a->w_crit,
           a->fw_crit);
    printf("edge_op_kinds: reg %lu reload %lu store %lu other %lu\n", a->ops_kind[0], a->ops_kind[1], a->ops_kind[2],
           a->ops_kind[3]);
    for (int c = 0; c < NCLS; c += 1)
    {
        printf("edge_ops_cls %-9s %lu w %lu fw %.0f\n", cls_name[c], a->ops_by_cls[c], a->wops_by_cls[c],
               a->fwops_by_cls[c]);
    }
    printf("edge_ops_into_join8 %lu edge_ops_in_dispatch %lu (w %lu fw %.0f)\n", a->ops_into_join8, a->ops_in_dispatch,
           a->wops_in_dispatch, a->fwops_in_dispatch);
    printf("hoist: cand %lu regonly %lu reg_or_reload %lu ok_between %lu ok_before_setter %lu ok_before_setter_with_reloads %lu "
           "fail_live %lu fail_setter_only %lu both_crit_blocks %lu ok_blocks %lu\n",
           a->h_cand, a->h_regonly, a->h_regreload, a->h_ok_jcc, a->h_ok_cmp, a->h_ok_cmp_reload, a->h_fail_live,
           a->h_fail_cmp, a->h_both_crit, a->h_ok_blocks);
    printf("hoist_ok: by_cls forward %lu back %lu loop-exit %lu moves %lu hist 1:%lu 2:%lu 3:%lu 4:%lu 5+:%lu\n",
           a->h_ok_by_cls[0], a->h_ok_by_cls[1], a->h_ok_by_cls[2], a->h_ok_moves, a->h_ok_moves_hist[0],
           a->h_ok_moves_hist[1], a->h_ok_moves_hist[2], a->h_ok_moves_hist[3], a->h_ok_moves_hist[4]);
    printf("hoist_w: saved_jmps %lu added_movs %lu fw_saved %.0f fw_added %.0f win %lu (saved %lu added %lu) tie %lu lose %lu est_bytes_saved %lu\n",
           a->h_w_saved, a->h_w_added, a->h_fw_saved, a->h_fw_added, a->h_win, a->h_win_saved, a->h_win_added, a->h_tie,
           a->h_lose, a->h_bytes_saved);
    printf("tail: blocks %lu groups %lu pairs>=2 %lu ops_saved %lu est_bytes %lu (ret: ops %lu bytes %lu) same_depth: ops %lu bytes %lu "
           "w_ops %lu kinds edge %lu spill %lu remat %lu hist 2:%lu 3:%lu 4:%lu 5-8:%lu 9-16:%lu 17+:%lu\n",
           a->t_blocks, a->t_groups, a->t_pairs2, a->t_ops_saved, a->t_bytes_saved, a->t_ops_saved_ret,
           a->t_bytes_saved_ret, a->t_ops_saved_same, a->t_bytes_saved_same, a->t_w_ops_saved, a->t_ops_edge,
           a->t_ops_spill, a->t_ops_remat, a->t_len_hist[0], a->t_len_hist[1], a->t_len_hist[2], a->t_len_hist[3],
           a->t_len_hist[4], a->t_len_hist[5]);
    printf("callsink: in_loop %lu eq_side %lu cond_true_side %lu w %lu fw %.0f w_eq %lu fw_eq %.0f s_ops %lu s_bytes %lu | "
           "outside_loops %lu (eq %lu) | in_loop_noreturn_side %lu (w %lu)\n",
           a->c_shapes, a->c_eq_side, a->c_cond_true, a->c_w, a->c_fw, a->c_w_eq, a->c_fw_eq, a->c_s_ops, a->c_s_bytes,
           a->c_shapes_outer, a->c_eq_outer, a->c_noret, a->c_w_noret);
    printf("sanity: jcc_blocks %lu jcc_target_in_succs %lu jcc_after_flag_setter %lu one_succ_blocks %lu ending_jmp %lu\n",
           a->jcc_blocks, a->jcc_target_ok, a->jcc_prev_flagset, a->one_succ_blocks, a->one_succ_end_jmp);
}

static uint8_t* read_file(const char* path, size_t* len)
{
    uint8_t* buf = NULL;
    FILE* fp = fopen(path, "rb");
    if (fp != NULL)
    {
        fseek(fp, 0, SEEK_END);
        const long sz = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        buf = (uint8_t*)malloc((size_t)sz);
        if (buf != NULL && fread(buf, 1u, (size_t)sz, fp) == (size_t)sz)
        {
            *len = (size_t)sz;
        }
        fclose(fp);
    }
    return buf;
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc >= 2)
    {
        size_t len = 0u;
        uint8_t* bin = read_file(argv[1], &len);
        WfOptModule mod;
        WfOptSoAModule smod;
        WfOptB2Work work;
        WfOptIrArena ar;
        memset(&mod, 0, sizeof(mod));
        if (bin != NULL &&
            wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u,
                               32u * 1024u * 1024u, 131072u) &&
            wf_opt_load_bin(bin, len, &mod) && wf_b2_soa_build_from_mod(&mod, &smod, 512u * 1024u * 1024u) &&
            wf_b2_work_init(&work, 512u * 1024u * 1024u) && wf_opt_ir_arena_init(&ar, 512u * 1024u * 1024u))
        {
            rc = 0;
            for (uint32_t fi = 0u; fi < mod.func_count && rc == 0; fi += 1u)
            {
                const WfOptFunc* fn = &mod.funcs[fi];
                WfOptB2FuncOut out;
                memset(&out, 0, sizeof(out));
                if (!wf_b2_soa_run_func(&work, &smod.funcs[fi], fi, WF_B2_K_ALL, true, &out))
                {
                    fprintf(stderr, "run failed fn %u\n", fi);
                    rc = 1;
                    break;
                }
                Acc fa;
                memset(&fa, 0, sizeof(fa));
                const WfOptSymbol* sym0 = &mod.syms[fn->sym_id];
                g_show = getenv("CENSUS_SHOW") != NULL && strlen(getenv("CENSUS_SHOW")) == sym0->name_len &&
                         memcmp(getenv("CENSUS_SHOW"), mod.str_pool + sym0->name_off, sym0->name_len) == 0;
                census_func(fn, &out, &fa, &ar);
                acc_add(&g_tot, &fa);
                const WfOptSymbol* sym = &mod.syms[fn->sym_id];
                for (int k = 2; k < argc; k += 1)
                {
                    if (strlen(argv[k]) == sym->name_len && memcmp(argv[k], mod.str_pool + sym->name_off, sym->name_len) == 0)
                    {
                        print_acc(argv[k], &fa);
                    }
                }
            }
            if (rc == 0)
            {
                print_acc("TOTAL", &g_tot);
            }
        }
        else
        {
            fprintf(stderr, "load failed\n");
        }
    }
    return rc;
}
