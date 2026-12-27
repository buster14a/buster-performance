// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Assert the contract on every proposed merge, independently of hashing, ranks and the vector compare.
static unsigned tail_heat(const WfOptB2FuncOut* out, unsigned b)
{
    bool call = false;
    for (unsigned i = 0u; i < out->bb_vmop_cnt[b]; i += 1u)
    {
        const unsigned op = out->vmops[out->bb_vmop_off[b] + i].op;
        call |= (wf_b2_soa_mop_info[op].haz & 65535u) != 0u;
    }
    return (unsigned)wf_b2_loop_weight(out->loop_depth[b]) * (call ? 1u : 4u);
}

static void check_tail(const WfEmit* e, unsigned from, unsigned into, unsigned n, bool alias, bool extra)
{
    const WfOptFunc* const fn = e->fn;
    const WfOptB2FuncOut* const out = e->b2;
    const WfOptBlock* const a = fn->blocks + from;
    const WfOptBlock* const b = fn->blocks + into;
    const WfOptSymbol* const sym = e->mod->syms + fn->sym_id;
    const unsigned src = out->bb_pmop_cnt[from];
    const unsigned dst = out->bb_pmop_cnt[into];
    const WfOptPhysMop* const p = out->pmops + out->bb_pmop_off[from] + src;
    const WfOptPhysMop* const q = out->pmops + out->bb_pmop_off[into] + dst;
    const unsigned skip = p[-1].op == WF_MOP2_JMP;
    bool ok = n >= 2u && from != into && src >= n + skip && dst >= n + skip &&
              (skip || p[-1].op == WF_MOP2_RET) && q[-1].op == p[-1].op &&
              a->succ_count == skip && b->succ_count == skip && out->loop_depth[from] == out->loop_depth[into] &&
              tail_heat(out, from) == tail_heat(out, into) && (!extra || out->loop_depth[from] == 0u) &&
              from != out->rpo_order[0] && into != out->rpo_order[0] && fn->ind_target_count == 0u &&
              (fn->flags & (BUSTER_WF_IR_FN_HAS_ADDR_TAKEN_BB | BUSTER_WF_IR_FN_HAS_INDIRECT_BR)) == 0u &&
              ((a->flags | b->flags) & (BUSTER_WF_BB_ADDR_TAKEN | BUSTER_WF_BB_PAGE_END_GUARD)) == 0u;
    unsigned src_i = 0u;
    unsigned dst_i = 0u;
    for (unsigned i = 0u; i < out->rpo_count; i += 1u)
    {
        src_i = out->layout[i] == from ? i : src_i;
        dst_i = out->layout[i] == into ? i : dst_i;
    }
    ok = ok && src_i != 0u && dst_i != 0u;
    bool falls = false;
    if (skip)
    {
        const unsigned target = fn->succs[a->succ_off];
        const WfOptBlock* const t = fn->blocks + target;
        const unsigned term = fn->insts[t->inst_off + t->inst_count - 1u].op;
        falls = dst_i + 1u < out->rpo_count && out->layout[dst_i + 1u] == target;
        ok = ok && target == fn->succs[b->succ_off] && out->edge_mop_cnt[a->succ_off] == 0u && out->edge_mop_cnt[b->succ_off] == 0u &&
             term != WF_IR_OP_INDIRECT_BR && term != WF_IR_OP_BR_TABLE &&
             (src_i + 1u == out->rpo_count || out->layout[src_i + 1u] != target);
    }
    ok = ok && extra == (!falls && !alias);
    if (alias && ok)
    {
        ok = src == n + skip;
        for (unsigned i = 0u; i < a->pred_count; i += 1u)
        {
            const unsigned pred = fn->preds[a->pred_off + i];
            const WfOptBlock* const pred_block = fn->blocks + pred;
            ok &= pred != out->layout[src_i - 1u];
            for (unsigned j = 0u; a->pred_count == 1u && pred_block->succ_count > 1u && j < pred_block->succ_count; j += 1u)
            {
                const unsigned edge = pred_block->succ_off + j;
                ok &= fn->succs[edge] != from || out->edge_mop_cnt[edge] == 0u;
            }
        }
    }
    unsigned real = 0u;
    if (ok)
    {
        const WfOptPhysMop* const x = p - skip - n;
        const WfOptPhysMop* const y = q - skip - n;
        ok = memcmp(x, y, (size_t)n * sizeof(*p)) == 0 &&
             (src == n + skip || x[-1].op != WF_MOP2_ARG_MOV) && (dst == n + skip || y[-1].op != WF_MOP2_ARG_MOV) &&
             x[0].op != WF_MOP2_RESULT;
        for (unsigned i = 0u; i < n; i += 1u)
        {
            real += x[i].op != WF_MOP2_MOV_UNDEF && x[i].op != WF_MOP2_NOP && x[i].op != WF_MOP2_PARAM_IN;
        }
    }
    if (!ok || real < 2u)
    {
        fprintf(stderr, "bad\t%.*s\t%u\t%u\t%u\t%u\t%u\n", (int)sym->name_len, e->mod->str_pool + sym->name_off,
                from, into, n, ok, real);
        abort();
    }
}
