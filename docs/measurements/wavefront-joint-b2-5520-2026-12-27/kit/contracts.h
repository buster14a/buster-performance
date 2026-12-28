#pragma once

// Contract storage is linear in live edge traffic. Reject excessive fan-out before reserving
// the stream, and check every arena acquisition. Scratch for a parallel copy is per edge.
static bool joint_contracts(Joint* j)
{
    WfOptB2FuncOut* out = j->out;
    const WfOptFunc* fn = j->sf->base_fn;
    const uint32_t size = j->sf->val_pad;
    // The existing LiveDCE enumerator needs maps for its initial places. All are unknown here.
    memset(j->need, 0xff, (size_t)size * sizeof(uint32_t));
    bool ok = wf_b2_soa_record_bb_entries(j->arena, fn, out, (const uint8_t*)j->need,
                                           (const uint16_t*)(j->need + size / 2u));
    const size_t words = (size_t)fn->succ_count + 1u;
    uint32_t* off = wf_opt_ir_arena_zalloc(j->arena, words * 3u * sizeof(uint32_t), 64u);
    ok = ok && off != NULL;
    if (ok)
    {
        j->source_off = off;
        out->edge_mop_off = off + words;
        out->edge_mop_cnt = off + 2u * words;
        uint64_t count = 0u;
        for (uint32_t r = 0u; r < out->rpo_count; r += 1u)
        {
            const WfOptBlock* block = &fn->blocks[out->rpo_order[r]];
            for (uint32_t k = 0u; k < block->succ_count; k += 1u)
            {
                const uint32_t e = block->succ_off + k;
                off[e] = (uint32_t)count;
                count += out->bb_entry_cnt[fn->succs[e]];
            }
        }
        ok = count <= (UINT32_C(1) << 24);
        if (ok)
        {
            off[fn->succ_count] = (uint32_t)count;
            j->sources = wf_opt_ir_arena_alloc(j->arena, (count + 1u) * sizeof(JointSource), 64u);
            ok = j->sources != NULL;
        }
    }
    return ok;
}

static inline uint32_t joint_location(WfOptB2EntryLoc el)
{
    return el.reg != BUSTER_JOINT_NO_REG ? el.reg : el.slot == BUSTER_WF_B2_SLOT_NONE ? BUSTER_JOINT_NONE : BUSTER_JOINT_BASE + el.slot;
}

// First encounter wins. Keep a little headroom on a conditional exit: the test and the
// branch itself cannot be followed by the reload of a live-through value.
static inline uint32_t joint_request(Joint* j, uint32_t v, uint32_t want, uint32_t headroom)
{
    if (j->need[v] == BUSTER_JOINT_NONE && !wf_b2_soa_is_remat(j->sf, v))
    {
        const uint32_t free = joint_class(j, v) & ~j->occupied;
#ifndef BUSTER_JOINT_LOCAL
        want = j->lease[v] != BUSTER_JOINT_NONE ? j->lease[v] : want == BUSTER_JOINT_NONE ? joint_hint(j, v, want) : want;
        if (joint_slot(want))
        {
            (void)joint_space(j, v, want);
        }
        else
#endif
        if ((uint32_t)__builtin_popcount(free) > headroom)
        {
            joint_bind(j, v, joint_first(free, want));
        }
        else
        {
            (void)joint_space(j, v, want);
        }
    }
    return j->need[v];
}

// Requested successor value -> predecessor's phi input -> OLD source of a simultaneous
// home assignment. In particular swapping two homes is a single substitution in each direction.
static bool joint_exit(Joint* j, uint32_t b)
{
    const WfOptSoAFunc* sf = j->sf;
    const WfOptFunc* fn = sf->base_fn;
    const WfOptBlock* block = &fn->blocks[b];
    WfOptB2FuncOut* out = j->out;
    const uint32_t ni = sf->inst_count;
    bool writes = false;
    for (uint32_t k = 0u; k < block->hw_count; k += 1u)
    {
        const uint32_t h = block->hw_off + k;
        if (j->ctx->hw_live[h])
        {
            const WfOptHomeWrite hw = fn->home_writes[h];
            joint_end_lease(j, ni + hw.home);
#ifndef BUSTER_JOINT_LOCAL
            j->hint[ni + hw.home] = BUSTER_JOINT_NONE;
#endif
            j->home[hw.home] = hw.val;
            j->written[hw.home] = 1u;
            writes = true;
        }
    }
    j->row = block->inst_off + block->inst_count;
    const uint32_t room = block->succ_count > 0u && sf->op[j->row - 1u] != WF_IR_OP_BR ? 3u : 0u;
    // Two edges to one block: visit them by ordinal, so that the first request doesn't depend on
    // which side of the branch comes first.
    const uint32_t first = block->succ_off;
    const uint32_t flip = block->succ_count == 2u && fn->succs[first] == fn->succs[first + 1u] &&
                          sf->op[j->row - 1u] == WF_IR_OP_COND_BR &&
                          wf_ir_aux_lo(sf->imm_u64[j->row - 1u]) > wf_ir_aux_hi(sf->imm_u64[j->row - 1u]);
    for (uint32_t turn = 0u; turn < block->succ_count && !j->failed; turn += 1u)
    {
        const uint32_t s = turn ^ flip;
        const uint32_t e = block->succ_off + s;
        uint32_t ord;
        const uint32_t succ = wf_opt_term_succ_at(fn, b, s, &ord);
        if (succ != fn->succs[e] || ord == UINT32_MAX)
        {
            BUSTER_JOINT_FAIL(j);
            continue;
        }
        const WfOptBlock* to = &fn->blocks[succ];
        JointSource* edge = j->sources + j->source_off[e];
        BUSTER_JOINT_COUNT(back, out->rpo_num[succ] <= out->rpo_num[b]);
        for (uint32_t k = 0u; k < out->bb_entry_cnt[succ]; k += 1u)
        {
            const WfOptB2EntryLoc el = out->bb_entries[out->bb_entry_off[succ] + k];
            const bool phi = el.val - to->inst_off < to->phi_count;
            uint32_t v = phi ? wf_b2_soa_phi_arg(sf, fn, el.val, ord) : el.val;
            if (v >= ni + sf->home_count)
            {
                BUSTER_JOINT_FAIL(j);
                break;
            }
            if (v >= ni && j->written[v - ni])
            {
                v = j->home[v - ni];
            }
            const uint32_t loc = joint_request(j, v, joint_location(el), room);
            edge[k] = (JointSource){ v, loc };
        }
    }
    return writes;
}

static void joint_entry(Joint* j, uint32_t b)
{
    WfOptB2FuncOut* out = j->out;
    const WfOptFunc* fn = j->sf->base_fn;
    const WfOptBlock* block = &fn->blocks[b];
    WfOptB2EntryLoc* rows = out->bb_entries + out->bb_entry_off[b];
    const uint32_t count = out->bb_entry_cnt[b];
    for (uint32_t k = 0u; k < count; k += 1u)
    {
        // A zero-size copy can have a live IR operand that disappears at lowering.
        const uint32_t loc = joint_request(j, rows[k].val, BUSTER_JOINT_NONE, 0u);
#ifndef BUSTER_JOINT_LOCAL
        if (loc < 32u || j->hint[rows[k].val] == BUSTER_JOINT_NONE)
        {
            j->hint[rows[k].val] = loc;
        }
#endif
        rows[k].reg = loc < 32u ? (uint8_t)loc : BUSTER_JOINT_NO_REG;
        rows[k].slot = joint_slot(loc) ? (uint16_t)(loc - BUSTER_JOINT_BASE) : BUSTER_WF_B2_SLOT_NONE;
    }
    for (uint32_t k = 0u; k < count; k += 1u)
    {
        const uint32_t v = rows[k].val;
        joint_release(j, j->need[v]);
        j->need[v] = BUSTER_JOINT_NONE;
        if (v - block->inst_off < block->phi_count)
        {
            joint_end_lease(j, v);
        }
    }
    for (uint32_t k = 0u; k < block->hw_count; k += 1u)
    {
        j->written[fn->home_writes[block->hw_off + k].home] = 0u;
    }
    const __m512i lo = _mm512_loadu_si512(j->taken);
    const __m512i hi = _mm512_loadu_si512(j->taken + 8);
    if (j->occupied != 0u || _mm512_cmpneq_epi64_mask(_mm512_or_si512(lo, hi), _mm512_setzero_si512()) != 0u)
    {
        BUSTER_JOINT_FAIL(j);
    }
}

static bool joint_edges(Joint* j)
{
    const WfOptSoAFunc* sf = j->sf;
    const WfOptFunc* fn = sf->base_fn;
    WfOptB2FuncOut* out = j->out;
    const uint32_t total = j->source_off[fn->succ_count];
    const uint32_t cap = 4u * total + 32u;
    out->edge_mops = wf_opt_ir_arena_alloc(j->arena, (size_t)cap * sizeof(WfOptPhysMop), 64u);
    out->edge_certs = j->record ? wf_opt_ir_arena_alloc(j->arena, (size_t)cap * sizeof(WfOptPhysCert), 64u) : NULL;
    WfB2MopBuf buf = { .mops = out->edge_mops, .certs = out->edge_certs, .cap = cap };
    const size_t saved = j->arena->used;
    uint32_t max = 1u;
    for (uint32_t b = 0u; b < fn->block_count; b += 1u)
    {
        max = out->bb_entry_cnt[b] > max ? out->bb_entry_cnt[b] : max;
    }
    WfB2ParCopy* copies = wf_opt_ir_arena_alloc(j->arena, 2u * (size_t)max * sizeof(WfB2ParCopy), 64u);
    buf.oom = !copies || !out->edge_mops || (j->record && !out->edge_certs);
    for (uint32_t r = 0u; r < out->rpo_count && !buf.oom; r += 1u)
    {
        const WfOptBlock* block = &fn->blocks[out->rpo_order[r]];
        for (uint32_t s = 0u; s < block->succ_count && !buf.oom; s += 1u)
        {
            const uint32_t e = block->succ_off + s;
            const uint32_t succ = fn->succs[e];
            const JointSource* edge = j->sources + j->source_off[e];
            WfB2ParCopy* remats = copies + max;
            uint32_t nc = 0u;
            uint32_t nr = 0u;
            uint32_t live = 0u;
            for (uint32_t k = 0u; k < out->bb_entry_cnt[succ]; k += 1u)
            {
                const WfOptB2EntryLoc el = out->bb_entries[out->bb_entry_off[succ] + k];
                const uint32_t dst = joint_location(el);
                const uint32_t src = edge[k].loc;
                const uint32_t v = edge[k].val;
                live |= joint_bit(dst);
                if (dst != src && sf->op[v] != WF_IR_OP_UNDEF)
                {
                    const uint8_t ty = sf->ty[el.val];
                    const WfB2ParCopy copy = { dst, src, v, wf_b2_type_width(ty), wf_b2_type_rclass(ty), 0u, 0u };
                    if (src == BUSTER_JOINT_NONE)
                    {
                        remats[nr++] = copy;
                    }
                    else
                    {
                        copies[nc++] = copy;
                    }
                }
            }
            if (nc + nr != 0u)
            {
                out->edge_mop_off[e] = buf.count;
                wf_b2_resolve_parallel_edge(j->arena, &buf, fn, j->ctx->alloca_off, copies, nc, remats, nr, &j->slots, live);
                out->edge_mop_cnt[e] = buf.count - out->edge_mop_off[e];
                BUSTER_JOINT_COUNT(moved, 1u);
            }
            BUSTER_JOINT_COUNT(edges, 1u);
        }
    }
    j->arena->used = saved;
    j->touched |= (uint32_t)buf.scratch_rmask;
    out->edge_mop_count = buf.count;
    return !buf.oom;
}
