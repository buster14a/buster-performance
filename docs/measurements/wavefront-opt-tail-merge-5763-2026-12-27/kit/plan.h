// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// #5763. Research version, inserted immediately before wf_ke_block.
// BUSTER_TAIL_EXTRA=0 forbids an extra hop, =1 permits one on straight-line paths.

typedef struct WfKeTail WfKeTail;
struct WfKeTail
{
    const WfOptPhysMop* end;
    uint32_t length;
    uint32_t dest;
    uint32_t slot;
    uint32_t label;
    uint32_t shared;
    uint32_t rank;
    bool owns;
    bool alias;
};

static uint32_t wf_ke_shared(const WfOptPhysMop* a, const WfOptPhysMop* b, uint32_t cap)
{
    uint32_t matched = 0u;
    while (matched < cap)
    {
        const uint32_t n = cap - matched < 4u ? cap - matched : 4u;
        const __mmask8 k = (__mmask8)((1u << (n * 2u)) - 1u);
        const __m512i x = _mm512_maskz_loadu_epi64(k, a - matched - n);
        const __m512i y = _mm512_maskz_loadu_epi64(k, b - matched - n);
        const uint32_t diff = _mm512_cmpneq_epi64_mask(x, y);
        if (diff != 0u)
        {
            matched += n - 1u - (31u - (uint32_t)__builtin_clz(diff)) / 2u;
            break;
        }
        matched += n;
    }
    return matched;
}

// Skip placeholders. Keep a parallel argument pack with its call, including the callee of an indirect call.
// A result belongs with its preceding call. No jump introduced inside a pack or into a lowered expansion.
static uint32_t wf_ke_cut(const WfKeTail* a, const WfKeTail* b, uint32_t same)
{
    for (uint32_t i = 1u; i <= same; i += 1u)
    {
        const uint8_t op = a->end[-(int32_t)i].op;
        if (op == WF_MOP2_MOV_UNDEF || op == WF_MOP2_NOP || op == WF_MOP2_PARAM_IN || op == WF_MOP2_CALL_IND ||
            op == WF_MOP2_X86_SYS || op == WF_MOP2_WIDE)
        {
            same = i - 1u;
        }
    }
    while (same >= 2u)
    {
        const uint8_t first = a->end[-(int32_t)same].op;
        const bool pack = (a->length > same && a->end[-(int32_t)same - 1].op == WF_MOP2_ARG_MOV) ||
                          (b->length > same && b->end[-(int32_t)same - 1].op == WF_MOP2_ARG_MOV);
        if (!pack && first != WF_MOP2_RESULT)
        {
            break;
        }
        same -= 1u;
    }
    return same;
}

// Same heat test as K-RA (including implicit calls), read only for a hit.
static bool wf_ke_tail_calls(const WfOptB2FuncOut* out, uint32_t b)
{
    uint32_t calls = 0u;
    const WfOptMop* const ops = out->vmops + out->bb_vmop_off[b];
    for (uint32_t i = 0u; i < out->bb_vmop_cnt[b]; i += 1u)
    {
        calls |= wf_b2_soa_mop_info[ops[i].op].haz;
    }
    return (calls & UINT16_MAX) != 0u;
}

static bool wf_ke_moves_in(const WfEmit* e, uint32_t b)
{
    const WfOptFunc* const fn = e->fn;
    const WfOptBlock* const block = fn->blocks + b;
    bool moves = false;
    if (block->pred_count == 1u)
    {
        const WfOptBlock* const pred = fn->blocks + fn->preds[block->pred_off];
        for (uint32_t k = 0u; pred->succ_count > 1u && k < pred->succ_count; k += 1u)
        {
            const uint32_t s = pred->succ_off + k;
            moves |= fn->succs[s] == b && e->b2->edge_mop_cnt[s] != 0u;
        }
    }
    return moves;
}

static WfKeTail* wf_ke_plan(WfEmit* e, WfOptIrArena* arena)
{
    const WfOptFunc* const fn = e->fn;
    const WfOptB2FuncOut* const out = e->b2;
    WfKeTail* v = NULL;
    const uint32_t unsafe = BUSTER_WF_IR_FN_HAS_ADDR_TAKEN_BB | BUSTER_WF_IR_FN_HAS_INDIRECT_BR | BUSTER_WF_IR_FN_HAS_IRREDUCIBLE;
    if (out->rpo_count >= 3u && (fn->flags & unsafe) == 0u && fn->ind_target_count == 0u)
    {
        const uint32_t mask = (UINT32_C(1) << (32u - (uint32_t)__builtin_clz(out->rpo_count))) - 1u;
        v = wf_opt_ir_arena_zalloc(arena, sizeof(*v) * fn->block_count, 64u);
        uint32_t* const table = wf_opt_ir_arena_zalloc(arena, (size_t)(mask + 1u) * sizeof(uint32_t), 64u);
        if (v == NULL || table == NULL)
        {
            v = NULL;
        }
        // Select owners first. Prefer the one falling into the destination, then those with a possible fall-in.
        for (uint32_t i = 1u; v != NULL && i < out->rpo_count; i += 1u)
        {
            const uint32_t b = out->layout[i];
            const WfOptBlock* const block = fn->blocks + b;
            const uint32_t n = out->bb_pmop_cnt[b];
            if (n < 2u || block->succ_count > 1u || b == out->rpo_order[0] ||
                (block->flags & (BUSTER_WF_BB_ADDR_TAKEN | BUSTER_WF_BB_PAGE_END_GUARD)) != 0u)
            {
                continue;
            }
            const WfOptPhysMop* const end = out->pmops + out->bb_pmop_off[b] + n;
            const bool jump = end[-1].op == WF_MOP2_JMP && block->succ_count == 1u;
            const bool ret = end[-1].op == WF_MOP2_RET && block->succ_count == 0u;
            if (!ret && (!jump || n < 3u || out->edge_mop_cnt[block->succ_off] != 0u))
            {
                continue;
            }
            const uint32_t dest = jump ? fn->succs[block->succ_off] : UINT32_MAX;
            if (jump)
            {
                const WfOptBlock* const to = fn->blocks + dest;
                const uint8_t term = fn->insts[to->inst_off + to->inst_count - 1u].op;
                if (term == WF_IR_OP_BR_TABLE || term == WF_IR_OP_INDIRECT_BR)
                {
                    continue;
                }
            }
            bool entered = false;
            for (uint32_t p = 0u; p < block->pred_count; p += 1u)
            {
                entered |= fn->preds[block->pred_off + p] == out->layout[i - 1u];
            }
            const bool falls = jump && i + 1u < out->rpo_count && out->layout[i + 1u] == dest;
            const WfOptPhysMop* const limit = end - (uint32_t)jump;
            uint64_t word[4];
            memcpy(word, limit - 2, sizeof(word));
            const uint64_t h0 = _mm_crc32_u64(_mm_crc32_u64(dest, word[0]), word[1]);
            const uint64_t h1 = _mm_crc32_u64(_mm_crc32_u64(out->loop_depth[b], word[2]), word[3]);
            const uint32_t slot = (uint32_t)(h0 ^ (h1 * 13u)) & mask;
            v[b] = (WfKeTail){
                .end = limit,
                .length = n - (uint32_t)jump,
                .dest = dest,
                .slot = slot,
                .rank = falls ? 3u : entered ? 2u : 1u,
            };
            if (table[slot] == 0u || v[b].rank > v[table[slot] - 1u].rank)
            {
                table[slot] = b + 1u;
            }
        }
        for (uint32_t i = 1u; v != NULL && i < out->rpo_count; i += 1u)
        {
            const uint32_t b = out->layout[i];
            WfKeTail* const t = v + b;
            if (t->rank == 0u || t->rank == 3u)
            {
                continue;
            }
            const uint32_t keep = table[t->slot] - 1u;
            WfKeTail* const u = v + keep;
            if (keep == b || u->dest != t->dest || out->loop_depth[b] != out->loop_depth[keep])
            {
                continue;
            }
            const uint32_t limit = t->length < u->length ? t->length : u->length;
            const uint32_t cap = u->owns && u->shared < limit ? u->shared : limit;
            const uint32_t n = wf_ke_cut(t, u, wf_ke_shared(t->end, u->end, cap));
            if (n < 2u || (u->owns && n != u->shared) || wf_ke_tail_calls(out, b) != wf_ke_tail_calls(out, keep))
            {
                continue;
            }
            const bool alias = n == t->length && t->rank == 1u && !wf_ke_moves_in(e, b);
            const bool extra = !alias && u->rank != 3u;
            if (extra && (!BUSTER_TAIL_EXTRA || out->loop_depth[b] != 0u ||
                          ((fn->blocks[b].flags | fn->blocks[keep].flags) & BUSTER_WF_BB_IN_CYCLE) != 0u))
            {
                continue;
            }
            if (!u->owns)
            {
                u->label = wf_ke_new_label(e);
                u->owns = true;
                u->shared = n;
            }
            t->label = u->label;
            t->shared = n;
            t->alias = alias;
#ifdef BUSTER_TAIL_LOG
            const WfOptSymbol* const sym = &e->mod->syms[fn->sym_id];
            fprintf(stderr, "merge\t%.*s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
                    (int)sym->name_len, e->mod->str_pool + sym->name_off, b, keep, t->dest, n, t->length, u->length,
                    t->rank, u->rank, out->loop_depth[b], alias, extra);
#endif
        }
    }
    return v;
}
