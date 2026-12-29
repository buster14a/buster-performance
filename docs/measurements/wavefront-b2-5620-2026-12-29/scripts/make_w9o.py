from pathlib import Path
import sys

p = Path(sys.argv[1])
s = p.read_text()

# Replace wf_b2_soa_push_homes with BUSTER_B2_OUTLINE + branchless keep/todo/filter + first-vector reuse
anchor = "// Which homes each block has live in, and which writes are live:"
assert anchor in s

w9o_fn = r'''// Push the union directly into the next predecessors that can consume it. A block with no
// writes whose reachable earlier predecessors all share a route contributes no transfer and
// is bypassed. Reads discovered later at a bypassed block enter needed[] behind its writer.
static BUSTER_B2_OUTLINE bool wf_b2_soa_push_homes(WfOptIrArena* arena, const WfOptSoAFunc* sf, const WfOptFunc* fn,
                                                   const WfOptB2FuncOut* out, WfB2SoaCtx* ctx, WfB2SoaXbbAcc* xacc, uint32_t* restrict wl)
{
    bool ok = false;
    const size_t saved = arena->used;
    const uint32_t nb = fn->block_count;
    const uint32_t ni = sf->inst_count;
    const uint32_t nval = sf->val_count;
    const uint32_t hwords = ((sf->home_count + 511u) >> 9) << 3;
    const uint32_t* const restrict order = out->rpo_order;
    const uint32_t* const restrict rank = out->rpo_num;
    const WfOptBlock* const restrict blocks = fn->blocks;
    uint8_t* const restrict hw_live = ctx->hw_live;
    const uint32_t words = (sf->home_count + 63u) >> 6;
    const bool retain = ctx->loops.from != NULL;
    uint64_t* const in = retain ? (uint64_t*)wf_opt_ir_arena_alloc(arena, (size_t)nb * words * sizeof(uint64_t), 64u) : NULL;
    const size_t after = arena->used;
    uint32_t* const restrict route = (uint32_t*)wf_opt_ir_arena_alloc(arena, (size_t)nb * sizeof(uint32_t), 64u);
    uint32_t* const restrict keep = (uint32_t*)wf_opt_ir_arena_alloc(arena, (size_t)nb * sizeof(uint32_t), 64u);
    uint32_t count = 0u;
    if ((!retain || in != NULL) && route != NULL && keep != NULL)
    {
        BUSTER_B2_NOVEC
        for (uint32_t ri = 0u; ri < out->rpo_count; ri += 1u)
        {
            const uint32_t b = order[ri];
            const WfOptBlock* const blk = &blocks[b];
            uint32_t dst = count;
            if (blk->hw_count == 0u && blk->pred_count != 0u)
            {
                const uint32_t p = fn->preds[blk->pred_off];
                dst = rank[p] < ri ? route[p] : count;
                BUSTER_B2_NOVEC
                for (uint32_t k = 1u; dst != count && k < blk->pred_count; k += 1u)
                {
                    const uint32_t other = fn->preds[blk->pred_off + k];
                    if (rank[other] < ri ? route[other] != dst : rank[other] != UINT32_MAX)
                    {
                        dst = count;
                    }
                }
            }
            route[b] = dst;
            keep[count] = b;
            count += dst == count ? 1u : 0u;
        }
    }
    const size_t rows = (size_t)count * hwords;
    const uint32_t todo_words = (count + 63u) >> 6;
    const uint32_t loops = retain ? ctx->loops.count : 0u;
    uint32_t* const lid = loops == 0u ? NULL : (uint32_t*)wf_opt_ir_arena_alloc(arena, (size_t)(nb + loops) * sizeof(uint32_t), 64u);
    const size_t summary = (size_t)loops * hwords;
    uint64_t* const slab = (uint64_t*)wf_opt_ir_arena_zalloc(arena, (rows * 3u + summary + hwords + todo_words) * sizeof(uint64_t), 64u);
    if (slab != NULL && count != 0u && (loops == 0u || lid != NULL))
    {
        uint32_t* const parent = loops == 0u ? NULL : lid + nb;
        uint64_t* const restrict reads = slab;
        uint64_t* const restrict writes = slab + rows;
        uint64_t* const restrict needed = slab + rows * 2u;
        uint64_t* const restrict loop_defs = slab + rows * 3u;
        uint64_t* const restrict all_ones = loop_defs + summary;
        uint64_t* const restrict todo = all_ones + hwords;
        memset(all_ones, 0xFF, (size_t)hwords * sizeof(uint64_t));
        BUSTER_B2_NOVEC
        for (uint32_t ri = 0u; ri < count; ri += 1u)
        {
            const uint32_t b = keep[ri];
            const WfOptBlock* const blk = &blocks[b];
            BUSTER_B2_NOVEC
            for (uint32_t k = blk->hw_off; k < blk->hw_off + blk->hw_count; k += 1u)
            {
                const uint32_t h = fn->home_writes[k].home;
                writes[(size_t)ri * hwords + (h >> 6)] |= UINT64_C(1) << (h & 63u);
            }
        }
        // In single-entry loops a demand sent around a back edge can only
        // wake a write of that home in the loop. Collect those writes bottom-up.
        if (loops != 0u)
        {
            BUSTER_B2_NOVEC
            for (uint32_t i = 0u; i < loops; i += 1u)
            {
                lid[ctx->loops.headers[i]] = i;
            }
            uint32_t h = loops;
            BUSTER_B2_NOVEC
            for (uint32_t end = out->rpo_count; end > 0u; end -= 1u)
            {
                const uint32_t b = out->layout[end - 1u];
                const uint32_t owner = ctx->loops.from[end - 1u];
                const bool header = h != 0u && ctx->loops.headers[h - 1u] == b;
                if (header || (owner != b && blocks[b].hw_count != 0u))
                {
                    uint64_t* const row = writes + (size_t)route[b] * hwords;
                    const uint64_t* set = row;
                    if (header)
                    {
                        h -= 1u;
                        parent[h] = owner;
                        uint64_t* const own = loop_defs + (size_t)h * hwords;
                        BUSTER_B2_NOVEC
                        for (uint32_t w = 0u; w < hwords; w += 8u)
                        {
                            _mm512_store_si512(own + w, _mm512_or_si512(_mm512_load_si512(row + w), _mm512_load_si512(own + w)));
                        }
                        set = own;
                    }
                    if (owner != b)
                    {
                        uint64_t* const up = loop_defs + (size_t)lid[owner] * hwords;
                        BUSTER_B2_NOVEC
                        for (uint32_t w = 0u; w < hwords; w += 8u)
                        {
                            _mm512_store_si512(up + w, _mm512_or_si512(_mm512_load_si512(set + w), _mm512_load_si512(up + w)));
                        }
                    }
                }
            }
        }
        uint32_t seen = 0u;
        uint32_t top_word = 0u;
        while (top_word != 0u || seen < xacc->up_cnt)
        {
            BUSTER_B2_NOVEC
            for (; seen < xacc->up_cnt; seen += 1u)
            {
                const uint32_t v = (uint32_t)xacc->up_pairs[seen];
                if (v >= ni && v < nval)
                {
                    const uint32_t at = (uint32_t)(xacc->up_pairs[seen] >> 32);
                    const uint32_t dst = route[at];
                    uint64_t* const base = at == keep[dst] ? reads : needed;
                    base[(size_t)dst * hwords + ((v - ni) >> 6)] |= UINT64_C(1) << ((v - ni) & 63u);
                    todo[dst >> 6] |= UINT64_C(1) << (dst & 63u);
                    top_word = (dst >> 6) + 1u > top_word ? (dst >> 6) + 1u : top_word;
                }
            }
            while (top_word != 0u && todo[top_word - 1u] == 0u)
            {
                top_word -= 1u;
            }
            if (top_word == 0u)
            {
                break;
            }
            const uint32_t bit = 63u - (uint32_t)__builtin_clzll(todo[top_word - 1u]);
            todo[top_word - 1u] ^= UINT64_C(1) << bit;
            const uint32_t rid = ((top_word - 1u) << 6) + bit;
            const uint32_t b = keep[rid];
            const WfOptBlock* const blk = &blocks[b];
            const size_t row = (size_t)rid * hwords;
            const uint64_t* const on = needed + row;
            uint32_t top = 0u;
            BUSTER_B2_NOVEC
            for (uint32_t k = blk->hw_off; k < blk->hw_off + blk->hw_count; k += 1u)
            {
                const WfOptHomeWrite hw = fn->home_writes[k];
                if (hw_live[k] == 0u && ((on[hw.home >> 6] >> (hw.home & 63u)) & 1u) != 0u)
                {
                    hw_live[k] = 1u;
                    wf_b2_soa_rec_wl(out->live_bits, wl, &top, ctx->use_cnt, ctx->inst_bb, xacc, b, hw.val, ni, nval);
                }
            }
            if (top != 0u)
            {
                wf_b2_soa_dce_drain_wl(sf, fn, out->live_bits, ctx->use_cnt, ctx->inst_bb, rank, xacc, wl, top);
            }
            // A self-send adds only bits already in live, so the first transfer vector holds across all predecessors.
            const __m512i first = _mm512_ternarylogic_epi64(_mm512_load_si512(reads + row),
                                                            _mm512_load_si512(on), _mm512_load_si512(writes + row), 0xF4);
            BUSTER_B2_NOVEC
            for (uint32_t k = 0u; k < blk->pred_count; k += 1u)
            {
                const uint32_t p = fn->preds[blk->pred_off + k];
                if (rank[p] != UINT32_MAX)
                {
                    const uint32_t dst = route[p];
                    uint64_t* const to = needed + (size_t)dst * hwords;
                    const uint64_t* const filter = loops != 0u && dst >= rid ? loop_defs + (size_t)lid[b] * hwords : all_ones;
                    const __m512i before = _mm512_load_si512(to);
                    const __m512i after_send = _mm512_or_si512(before, _mm512_and_si512(first, _mm512_load_si512(filter)));
                    uint32_t changed = _mm512_cmpneq_epu64_mask(after_send, before);
                    _mm512_store_si512(to, after_send);
                    BUSTER_B2_NOVEC
                    for (uint32_t w = 8u; BUSTER_UNLIKELY(w < hwords); w += 8u)
                    {
                        const __m512i read = _mm512_load_si512(reads + row + w);
                        const __m512i written = _mm512_load_si512(writes + row + w);
                        const __m512i live = _mm512_ternarylogic_epi64(read, _mm512_load_si512(on + w), written, 0xF4);
                        const __m512i old = _mm512_load_si512(to + w);
                        const __m512i homes = _mm512_or_si512(old, _mm512_and_si512(live, _mm512_load_si512(filter + w)));
                        changed |= _mm512_cmpneq_epu64_mask(homes, old);
                        _mm512_store_si512(to + w, homes);
                    }
                    const uint64_t mark = (uint64_t)(changed != 0u ? 1u : 0u);
                    todo[dst >> 6] |= mark << (dst & 63u);
                    const uint32_t next_top = changed != 0u ? (dst >> 6) + 1u : 0u;
                    top_word = next_top > top_word ? next_top : top_word;
                }
            }
        }
        // Only loop headers seed the SSA sweep. Each has a back edge and thus its own retained row.
        if (retain && xacc->up_cnt != 0u)
        {
            BUSTER_B2_NOVEC
            for (uint32_t i = 0u; i < ctx->loops.count; i += 1u)
            {
                const uint32_t b = ctx->loops.headers[i];
                const size_t row = (size_t)route[b] * hwords;
                BUSTER_B2_NOVEC
                for (uint32_t w = 0u; w < words; w += 8u)
                {
                    const __m512i read = _mm512_load_si512(reads + row + w);
                    const __m512i written = _mm512_load_si512(writes + row + w);
                    const __m512i live = _mm512_ternarylogic_epi64(read, _mm512_load_si512(needed + row + w), written, 0xF4);
                    const __mmask8 part = w + 8u < words ? 0xFFu : (__mmask8)(0xFFu >> (hwords - words));
                    // Restore invariant demand at nested headers for the SSA sweep.
                    const uint32_t up = parent[i];
                    const __m512i inherit = up == b ? _mm512_setzero_si512() :
                        _mm512_andnot_si512(_mm512_load_si512(loop_defs + (size_t)lid[up] * hwords + w),
                                            _mm512_maskz_loadu_epi64(part, in + (size_t)up * words + w));
                    _mm512_mask_storeu_epi64(in + (size_t)b * words + w, part, _mm512_or_si512(live, inherit));
                }
            }
            ctx->home_in = in;
        }
        ok = true;
    }
    arena->used = ctx->home_in != NULL ? after : saved;
    return ok;
}

'''

s = s.replace(anchor, w9o_fn + anchor, 1)
old_disp = """    const bool phis = wf_b2_soa_phis_take_homes(sf, fn, ctx);
    const size_t rows = (size_t)nb * (size_t)hwords;"""
new_disp = """    const bool phis = wf_b2_soa_phis_take_homes(sf, fn, ctx);
    if (hwords > 1u && !phis && wf_b2_soa_push_homes(arena, sf, fn, out, ctx, xacc, wl))
    {
        ok = true;
    }
    else
    {
    const size_t rows = (size_t)nb * (size_t)hwords;"""
assert old_disp in s
s = s.replace(old_disp, new_disp, 1)
old_end = """    arena->used = ctx->home_in != NULL ? (size_t)((const uint8_t*)(ctx->home_in + rows) - arena->base) : saved;
    return ok;"""
new_end = """    arena->used = ctx->home_in != NULL ? (size_t)((const uint8_t*)(ctx->home_in + rows) - arena->base) : saved;
    }
    return ok;"""
assert old_end in s
s = s.replace(old_end, new_end, 1)
p.write_text(s)
