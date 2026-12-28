// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Count structurally identical tails, before K-Emit, on a WFIR dump or in the strict driver.
// The definition is #5681's. No mutation of the edge flag or other operand.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Suffix Suffix;
struct Suffix
{
    const WfOptPhysMop* end;
    uint32_t length;
    uint32_t dest;
    uint32_t block;
    uint32_t depth;
    bool calls;
    bool falls;
    bool entered;
    bool dispatch;
};

static int compare_suffix(const void* lhs, const void* rhs)
{
    const Suffix* a = lhs;
    const Suffix* b = rhs;
    int order = (a->dest > b->dest) - (a->dest < b->dest);
    for (uint32_t i = 1u; order == 0 && i <= a->length && i <= b->length; i += 1u)
    {
        order = memcmp(a->end - i, b->end - i, sizeof(WfOptPhysMop));
    }
    if (order == 0)
    {
        order = (a->length > b->length) - (a->length < b->length);
    }
    if (order == 0)
    {
        order = (a->block > b->block) - (a->block < b->block);
    }
    return order;
}

static bool real_mop(uint8_t op)
{
    return op != WF_MOP2_MOV_UNDEF && op != WF_MOP2_PARAM_IN && op != WF_MOP2_NOP;
}

#include "bounds.h"

static void count_tails(const WfOptModule* mod, const WfOptFunc* fn, const WfOptB2FuncOut* out, WfOptIrArena* arena)
{
    const size_t mark = arena->used;
    const WfOptSymbol* sym = &mod->syms[fn->sym_id];
    const char* name = mod->str_pool + sym->name_off;
    const int len = (int)sym->name_len;
    Suffix* tails = wf_opt_ir_arena_alloc(arena, (size_t)(out->rpo_count + 1u) * sizeof(Suffix), 64u);
    WfOptPhysMop* seq = wf_opt_ir_arena_alloc(arena, ((size_t)out->pmop_count + out->edge_mop_count + 1u) * sizeof(WfOptPhysMop), 64u);
    if (tails == NULL || seq == NULL)
    {
        abort();
    }
    const bool protected_fn = (fn->flags & (BUSTER_WF_IR_FN_HAS_INDIRECT_BR | BUSTER_WF_IR_FN_HAS_ADDR_TAKEN_BB)) != 0u || fn->ind_target_count != 0u;
    uint32_t n = 0u;
    uint32_t pmops = 0u;
    uint32_t edges = 0u;
    uint32_t stubs = 0u;
    uint32_t jmps = 0u;
    uint32_t falls = 0u;
    uint32_t labels = 0u;
    uint32_t hubs = 0u;
    uint32_t paths = 0u;
    for (uint32_t ri = 0u; ri < out->rpo_count; ri += 1u)
    {
        const uint32_t b = out->layout[ri];
        const WfOptBlock* block = &fn->blocks[b];
        const WfOptPhysMop* m = out->pmops + out->bb_pmop_off[b];
        const uint32_t count = out->bb_pmop_cnt[b];
        uint32_t last = 0u;
        uint32_t calls = 0u;
        for (uint32_t i = 0u; i < count; i += 1u)
        {
            pmops += m[i].op != WF_MOP2_MOV_UNDEF && m[i].op != WF_MOP2_PARAM_IN;
            last = real_mop(m[i].op) ? i + 1u : last;
        }
        for (uint32_t i = 0u; i < out->bb_vmop_cnt[b]; i += 1u)
        {
            const uint8_t op = out->vmops[out->bb_vmop_off[b] + i].op;
            calls |= wf_b2_soa_mop_info[op].haz & UINT16_MAX;
        }
        for (uint32_t s = block->succ_off; s < block->succ_off + block->succ_count; s += 1u)
        {
            const uint32_t ec = out->edge_mop_cnt[s];
            stubs += ec != 0u && block->succ_count > 1u && fn->blocks[fn->succs[s]].pred_count > 1u;
            for (uint32_t i = 0u; i < ec; i += 1u)
            {
                edges += out->edge_mops[out->edge_mop_off[s] + i].op != WF_MOP2_MOV_UNDEF;
            }
        }
        labels += (block->flags & BUSTER_WF_BB_ADDR_TAKEN) != 0u;
        hubs += last != 0u && m[last - 1u].op == WF_MOP2_JMP_IND;
        const bool ret = block->succ_count == 0u && last != 0u && m[last - 1u].op == WF_MOP2_RET;
        const bool jump = block->succ_count == 1u && last != 0u && m[last - 1u].op == WF_MOP2_JMP;
        if (jump || ret)
        {
            const uint32_t target = ret ? UINT32_MAX : fn->succs[block->succ_off];
            const bool fall = jump && ri + 1u < out->rpo_count && out->layout[ri + 1u] == target;
            const WfOptBlock* t = ret ? NULL : &fn->blocks[target];
            const uint8_t term = ret ? WF_IR_OP_RET : fn->insts[t->inst_off + t->inst_count - 1u].op;
            // Could the previous layout block enter this block without a jump? A conservative CFG test.
            bool entered = ri == 0u;
            for (uint32_t p = 0u; ri != 0u && p < block->pred_count; p += 1u)
            {
                entered |= fn->preds[block->pred_off + p] == out->layout[ri - 1u];
            }
            const WfOptPhysMop* start = seq;
            for (uint32_t i = 0u; i < last - (uint32_t)jump; i += 1u)
            {
                if (real_mop(m[i].op))
                {
                    *seq++ = m[i];
                }
            }
            if (jump)
            {
                for (uint32_t i = 0u; i < out->edge_mop_cnt[block->succ_off]; i += 1u)
                {
                    const WfOptPhysMop* move = out->edge_mops + out->edge_mop_off[block->succ_off] + i;
                    if (move->op != WF_MOP2_MOV_UNDEF)
                    {
                        *seq++ = *move;
                    }
                }
            }
            tails[n++] = (Suffix){
                .end = seq,
                .length = (uint32_t)(seq - start),
                .dest = target,
                .block = b,
                .depth = out->loop_depth[b],
                .calls = calls != 0u,
                .falls = fall,
                .entered = entered,
                .dispatch = term == WF_IR_OP_INDIRECT_BR || term == WF_IR_OP_BR_TABLE,
            };
            jmps += jump;
            falls += fall;
            paths += term == WF_IR_OP_INDIRECT_BR;
#ifdef BUSTER_FETCH_ROWS
            // A common opcode list need not imply common physical operands. Print the complete rows on each way in.
            if (term == WF_IR_OP_INDIRECT_BR)
            {
                fprintf(stderr, "fetch\t%.*s\t%u\t%u\t%u", len, name, b, target, (uint32_t)(seq - start));
                for (const WfOptPhysMop* v = start; v < seq; v += 1u)
                {
                    fprintf(stderr, "\t%u,%u,%u,%u,%u,%u,%u,%u,%d,%d", v->op, v->width, v->cc_scale, v->flags,
                            v->dst_reg, v->src0_reg, v->src1_reg, v->idx_reg, v->disp, v->imm32);
                }
                fputc('\n', stderr);
            }
#endif
        }
    }
    count_limits(name, len, fn, out, arena, tails, n, protected_fn);
    qsort(tails, n, sizeof(*tails), compare_suffix);
    uint32_t total = 0u;
    uint32_t pairs = 0u;
    uint32_t rets = 0u;
    uint32_t edge = 0u;
    uint32_t spill = 0u;
    uint32_t remat = 0u;
    uint32_t equal_depth = 0u;
    uint32_t dispatch = 0u;
    uint32_t same = 0u;
    uint32_t full = 0u;
    for (uint32_t i = 1u; i < n; i += 1u)
    {
        const Suffix* a = tails + i - 1u;
        const Suffix* b = tails + i;
        uint32_t l = 0u;
        while (a->dest == b->dest && l < a->length && l < b->length &&
               memcmp(a->end - (l + 1u), b->end - (l + 1u), sizeof(WfOptPhysMop)) == 0)
        {
            l += 1u;
        }
        if (l >= 2u)
        {
            const bool ret = a->dest == UINT32_MAX;
            const bool equal = a->depth == b->depth && a->calls == b->calls;
            const bool exact = a->length == l && b->length == l;
            pairs += 1u;
            total += l;
            rets += ret ? l : 0u;
            equal_depth += a->depth == b->depth ? l : 0u;
            same += equal ? l : 0u;
            full += exact ? l : 0u;
            dispatch += a->dispatch ? l : 0u;
            fprintf(stderr, "pair\t%.*s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u", len, name, a->block, b->block, a->dest, ret, a->depth, b->depth, a->calls, b->calls, a->falls, b->falls, a->entered, b->entered, protected_fn, a->dispatch, a->length, b->length, l);
            for (uint32_t j = l; j > 0u; j -= 1u)
            {
                const WfOptPhysMop* op = a->end - j;
                edge += (op->flags & BUSTER_WF_PMOP_F_EDGE_MOVE) != 0u;
                spill += op->op == WF_MOP2_SPILL_STORE || op->op == WF_MOP2_RELOAD_LOAD;
                remat += op->op == WF_MOP2_MOV_RI32 || op->op == WF_MOP2_MOV_RI64 || op->op == WF_MOP2_MOV_FCONST || op->op == WF_MOP2_LEA_RIP || op->op == WF_MOP2_LEA_FRAME;
                fprintf(stderr, "%c%u", j == l ? '\t' : ',', op->op);
            }
            fputc('\n', stderr);
        }
    }
    fprintf(stderr, "fn\t%.*s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
            len, name, out->rpo_count, pmops, edges, stubs, jmps, falls, n - jmps, labels, hubs, paths, protected_fn, pairs, total, rets, edge, spill, remat, equal_depth, same, full, dispatch, fn->switch_case_count, __builtin_popcount(out->callee_saved_mask));
    arena->used = mark;
}
