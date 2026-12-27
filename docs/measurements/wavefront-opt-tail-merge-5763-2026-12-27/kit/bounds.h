// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Regroup after restrictions. Dropping inadmissible adjacent pairs from the first sort can hide a new match.
static int compare_heat(const void* lhs, const void* rhs)
{
    const Suffix* a = lhs;
    const Suffix* b = rhs;
    int order = (a->depth > b->depth) - (a->depth < b->depth);
    if (order == 0)
    {
        order = (int)a->calls - (int)b->calls;
    }
    return order == 0 ? compare_suffix(a, b) : order;
}

static uint32_t common_tail(const Suffix* a, const Suffix* b)
{
    uint32_t n = 0u;
    while (a->dest == b->dest && n < a->length && n < b->length &&
           memcmp(a->end - n - 1u, b->end - n - 1u, sizeof(WfOptPhysMop)) == 0)
    {
        n += 1u;
    }
    return n >= 2u ? n : 0u;
}

static bool same_heat(const Suffix* a, const Suffix* b)
{
    return a->depth == b->depth && a->calls == b->calls;
}

static bool same_rows(const Suffix* a, const Suffix* b)
{
    return same_heat(a, b) && a->length == b->length && common_tail(a, b) == a->length;
}

static bool incoming(const WfOptFunc* fn, const WfOptB2FuncOut* out, uint32_t b)
{
    const WfOptBlock* const block = fn->blocks + b;
    bool moves = false;
    if (block->pred_count == 1u)
    {
        const WfOptBlock* const p = fn->blocks + fn->preds[block->pred_off];
        for (uint32_t j = 0u; p->succ_count > 1u && j < p->succ_count; j += 1u)
        {
            const uint32_t edge = p->succ_off + j;
            moves |= fn->succs[edge] == b && out->edge_mop_cnt[edge] != 0u;
        }
    }
    return moves;
}

static void count_limits(const char* name, int len, const WfOptFunc* fn, const WfOptB2FuncOut* out, WfOptIrArena* arena,
                         const Suffix* tails, uint32_t n, bool protected_fn)
{
    Suffix* const v = wf_opt_ir_arena_alloc(arena, (size_t)(n + 1u) * sizeof(Suffix), 64u);
    uint32_t* const ordinal = wf_opt_ir_arena_alloc(arena, (size_t)fn->block_count * sizeof(uint32_t), 64u);
    if (v == NULL || ordinal == NULL)
    {
        abort();
    }
    uint32_t m = 0u;
    for (uint32_t i = 0u; !protected_fn && i < n; i += 1u)
    {
        if (!tails[i].dispatch)
        {
            ordinal[tails[i].block] = i;
            v[m++] = tails[i];
        }
    }
    uint32_t allowed = 0u;
    qsort(v, m, sizeof(*v), compare_suffix);
    for (uint32_t i = 1u; i < m; i += 1u)
    {
        allowed += common_tail(v + i - 1u, v + i);
    }
    uint32_t heat[2] = { 0u, 0u };
    qsort(v, m, sizeof(*v), compare_heat);
    for (uint32_t i = 1u; i < m; i += 1u)
    {
        if (same_heat(v + i - 1u, v + i))
        {
            heat[v[i].dest == UINT32_MAX] += common_tail(v + i - 1u, v + i);
        }
    }

    // The short-return rule compares unfiltered rows, with all operands including RET.
    // Count exact matches with an unlimited table. Every potential fall-in needs to remain in place.
    uint32_t p = 0u;
    for (uint32_t i = 0u; i < m; i += 1u)
    {
        const uint32_t b = v[i].block;
        const uint32_t count = out->bb_pmop_cnt[b];
        const WfOptPhysMop* const end = out->pmops + out->bb_pmop_off[b] + count;
        const uint32_t unsafe = BUSTER_WF_BB_ADDR_TAKEN | BUSTER_WF_BB_PAGE_END_GUARD | BUSTER_WF_BB_IN_CYCLE;
        if (v[i].dest == UINT32_MAX && b != out->rpo_order[0] && (fn->blocks[b].flags & unsafe) == 0u &&
            count >= 2u && end[-1].op == WF_MOP2_RET && real_mop(end[-2].op) && !incoming(fn, out, b))
        {
            v[p] = v[i];
            v[p].length = count;
            v[p].end = end;
            p += 1u;
        }
    }
    qsort(v, p, sizeof(*v), compare_heat);
    uint32_t blocks[3] = { 0u, 0u, 0u };
    uint32_t rows[3] = { 0u, 0u, 0u };
    for (uint32_t i = 0u; i < p;)
    {
        uint32_t first = i;
        uint32_t fall = 0u;
        uint32_t j = i;
        while (j < p && same_rows(v + i, v + j))
        {
            first = ordinal[v[j].block] < ordinal[v[first].block] ? j : first;
            fall += v[j].entered;
            j += 1u;
        }
        const uint32_t share = j - i - (fall == 0u ? 1u : fall);
        const uint32_t prior = j - i - fall - (v[first].entered ? 0u : 1u);
        const uint32_t size = v[i].length;
        if (size <= 4u)
        {
            blocks[0] += prior;
            rows[0] += prior * size;
            blocks[1] += share;
            rows[1] += share * size;
        }
        blocks[2] += share;
        rows[2] += share * size;
        i = j;
    }
    fprintf(stderr, "limit\t%.*s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n", len, name, allowed, heat[0], heat[1],
            blocks[0], rows[0], blocks[1], rows[1], blocks[2], rows[2]);
}
