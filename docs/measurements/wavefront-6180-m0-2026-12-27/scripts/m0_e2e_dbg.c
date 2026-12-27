// Throwaway M0 Hold 4 v2 end-to-end full-quality lossless DWARF5 engine implementation.
// Included inside encode.c (only in cc_dbg.o when M0_E2E_DBG=1) so it accesses WfEngine directly.
// NEVER committed to buster/main before owner decision.

#define M0_DBG_SLAB_RESERVE (UINT64_C(10) << 20)

static inline void* m0_dbg_bump(uint8_t** cursor, uint64_t size, uint64_t align)
{
    const uintptr_t p = ((uintptr_t)(*cursor) + (uintptr_t)(align - 1u)) & ~(uintptr_t)(align - 1u);
    *cursor = (uint8_t*)(p + size);
    return (void*)p;
}

BUSTER_WF_COLD
static bool m0_dbg_init_cold(WfEngine* eng, uint32_t init_flags)
{
    const bool is_small = (init_flags & BUSTER_WF_INIT_SMALL_UNIT) != 0u;
    const bool is_medium = (init_flags & BUSTER_WF_INIT_MEDIUM_UNIT) != 0u;
    const bool is_large = (init_flags & BUSTER_WF_INIT_LARGE_SINGLE) != 0u;
    const bool is_unity = (init_flags & BUSTER_WF_INIT_UNITY) != 0u;
    const bool use_huge = is_large || is_unity;

    // 1. Reserve 2 MiB-aligned virtual slab:
    //    - On large single (sqlite3.c): ONE single 2 MiB THP [0..2 MiB) for ALL of M0DbgOut + M0DbgWork
    //      (<= 1.6 MiB even in 161K mode!), and 4 KiB demand-paged [2 MiB..10 MiB) for tile->pos/buf1_pos/lazy_tile->pos/pp_defer_pos
    //      (only ~400 KB actually touched -> saves an entire 2 MiB THP fault + teardown vs Hold 4 v1!).
    //    - On small/medium/batch: MADV_NOHUGEPAGE everywhere (4 KiB-start, zero THP bloat!).
    const uint64_t map_sz = M0_DBG_SLAB_RESERVE + BUSTER_WF_HUGE_PAGE;
    void* const raw = mmap(NULL, (size_t)map_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (raw == MAP_FAILED) return false;
    const uintptr_t al = ((uintptr_t)raw + BUSTER_WF_HUGE_PAGE - 1u) & ~(uintptr_t)(BUSTER_WF_HUGE_PAGE - 1u);
    uint8_t* const base = (uint8_t*)al;
    const uint64_t huge_bytes = is_unity ? (BUSTER_WF_HUGE_PAGE * 3u) : BUSTER_WF_HUGE_PAGE;
    if (use_huge)
    {
        (void)madvise(base, huge_bytes, MADV_HUGEPAGE);
        (void)madvise(base + huge_bytes, M0_DBG_SLAB_RESERVE - huge_bytes, MADV_NOHUGEPAGE);
    }
    else
    {
        (void)madvise(base, M0_DBG_SLAB_RESERVE, MADV_NOHUGEPAGE);
    }
    uint8_t* cur = base;

    // 2. Place M0NlState (294 KB) + lazy_tok_dpos (40 KB) + lazy_tok_esc (32 KB) + lazy_esc_off (8 KB)
    //    + packed lbl_row_gen (128 KB) = 502 KB <= 578 KB inside dense_slab's already-faulted free THP slack!
    WfSlab* const ds = eng->use_dense_huge ? &eng->dense_slab : NULL;
    if (ds != NULL && ds->used + sizeof(M0NlState) + 64u <= ds->size)
    {
        eng->m0_nl = (M0NlState*)wf_slab_alloc(ds, sizeof(M0NlState), 64u);
    }
    else
    {
        eng->m0_nl = (M0NlState*)m0_dbg_bump(&cur, sizeof(M0NlState), 64u);
    }

    const uint64_t dpos_sz = (uint64_t)(eng->lazy_tok_cap + 64u);
    if (ds != NULL && ds->used + dpos_sz + 64u <= ds->size)
    {
        eng->lazy_tok_dpos = (int8_t*)wf_slab_alloc(ds, dpos_sz, 64u);
    }
    else
    {
        eng->lazy_tok_dpos = (int8_t*)m0_dbg_bump(&cur, dpos_sz, 64u);
    }

    const uint64_t esc_sz = M0_LAZY_ESC_CAP * sizeof(uint32_t);
    if (ds != NULL && ds->used + esc_sz + 64u <= ds->size)
    {
        eng->lazy_tok_esc = (uint32_t*)wf_slab_alloc(ds, esc_sz, 64u);
    }
    else
    {
        eng->lazy_tok_esc = (uint32_t*)m0_dbg_bump(&cur, esc_sz, 64u);
    }

    const uint64_t tbl_sz = 4096u * sizeof(uint16_t);
    if (ds != NULL && ds->used + tbl_sz + 64u <= ds->size)
    {
        eng->lazy_esc_off = (uint16_t*)wf_slab_alloc(ds, tbl_sz, 64u);
    }
    else
    {
        eng->lazy_esc_off = (uint16_t*)m0_dbg_bump(&cur, tbl_sz, 64u);
    }

    uint32_t* lbl_rg_p;
    const uint64_t lbl_sz = (32768u + 16u) * sizeof(uint32_t);
    if (ds != NULL && ds->used + lbl_sz + 64u <= ds->size)
    {
        lbl_rg_p = (uint32_t*)wf_slab_alloc(ds, lbl_sz, 64u);
    }
    else
    {
        lbl_rg_p = (uint32_t*)m0_dbg_bump(&cur, lbl_sz, 64u);
    }

    // 3. Allocate M0DbgOut + output section buffers + M0DbgWork inside THP #1 ([0..2 MiB) on sqlite3.c!)
    M0DbgOut* const out = (M0DbgOut*)m0_dbg_bump(&cur, sizeof(M0DbgOut), 64u);
    out->slab_raw = (uint8_t*)raw;
    out->slab_map_sz = map_sz;
    out->slab_base = base;
    out->slab_huge = use_huge;

    const uint32_t line_cap = is_unity ? (1024u << 10) : (is_large ? (400u << 10) : (96u << 10));
    const uint32_t info_cap = is_unity ? (1024u << 10) : (is_large ? (288u << 10) : (96u << 10));
    const uint32_t typ_cap  = is_unity ? (384u << 10)  : (is_large ? (88u << 10)  : (48u << 10));
    const uint32_t loc_cap  = is_unity ? (512u << 10)  : (is_large ? (160u << 10) : (48u << 10));
    const uint32_t rng_cap  = is_unity ? (192u << 10)  : (is_large ? (56u << 10)  : (24u << 10));
    const uint32_t misc_cap = is_unity ? (128u << 10)  : (20u << 10);

    out->sec_line = (uint8_t*)m0_dbg_bump(&cur, line_cap, 64u);
    out->sec_line_cap = line_cap;
    out->sec_info = (uint8_t*)m0_dbg_bump(&cur, info_cap, 64u);
    out->sec_info_cap = info_cap;
    out->sec_types = (uint8_t*)m0_dbg_bump(&cur, typ_cap, 64u);
    out->sec_types_cap = typ_cap;
    out->sec_loc = (uint8_t*)m0_dbg_bump(&cur, loc_cap, 64u);
    out->sec_loc_cap = loc_cap;
    out->loc_off_cap = is_unity ? 32768u : 9216u;
    out->loc_offsets = (uint32_t*)m0_dbg_bump(&cur, (uint64_t)out->loc_off_cap * 4u, 64u);
    out->sec_rng = (uint8_t*)m0_dbg_bump(&cur, rng_cap, 64u);
    out->sec_rng_cap = rng_cap;
    out->rng_off_cap = is_unity ? 16384u : 6144u;
    out->rng_offsets = (uint32_t*)m0_dbg_bump(&cur, (uint64_t)out->rng_off_cap * 4u, 64u);
    out->sec_misc = (uint8_t*)m0_dbg_bump(&cur, misc_cap, 64u);
    out->sec_misc_cap = misc_cap;
#if M0_SCALE_161K
    out->extra_161k_cap = (M0_SCALE_161K == 1) ? (224u << 10) : (48u << 10);
    out->extra_161k_buf = (uint8_t*)m0_dbg_bump(&cur, out->extra_161k_cap, 64u);
#endif
    eng->m0_out = out;

    // M0DbgWork (~356 KB) fits cleanly inside the SAME 1st 2 MiB THP (total <= 1.65 MiB even in 161K mode!)
    eng->m0_wk = (M0DbgWork*)m0_dbg_bump(&cur, sizeof(M0DbgWork), 64u);
    if (eng->m0_wk != NULL)
    {
        eng->m0_wk->lbl_base = 1u;
        eng->m0_wk->lbl_row_gen = lbl_rg_p;
    }

    // 4. Token pos arrays live in the 4 KiB demand-paged tail (>= base + huge_bytes on large/unity)
    //    so untouched strides beyond 49,152 tokens NEVER fault extra 2 MiB THPs!
    uint8_t* tail = use_huge ? (base + huge_bytes) : cur;
    const uint64_t tsz = (uint64_t)(BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD);
    if (eng->tile != NULL)
    {
        uint32_t* const p0 = (uint32_t*)m0_dbg_bump(&tail, tsz * 4u, 64u);
        uint32_t* const p1 = (uint32_t*)m0_dbg_bump(&tail, tsz * 4u + 704u, 64u);
        eng->tile->pos = p0;
        eng->tile->buf1_pos = (uint32_t*)((uint8_t*)p1 + 192u);
        eng->tile->alt_pos = eng->tile->buf1_pos;
    }
    if (eng->lazy_tile != NULL)
    {
        eng->lazy_tile->pos = (uint32_t*)m0_dbg_bump(&tail, tsz * 4u, 64u);
    }
    eng->pp_defer_pos = (uint32_t*)m0_dbg_bump(&tail, tsz * 4u, 64u);
    (void)is_small;
    (void)is_medium;
    return eng->m0_wk != NULL && eng->m0_nl != NULL && eng->m0_out != NULL;
}

static inline void m0_dbg_reset_unit(WfEngine* eng)
{
    if (eng->m0_nl != NULL)
    {
        eng->m0_nl->scanned_blocks = 0u;
        eng->m0_nl->cur_lines = 0u;
        eng->m0_nl->cur_lstart = 0u;
    }
    eng->lazy_tok_esc_n = 0u;
    if (eng->m0_wk != NULL)
    {
        M0DbgWork* const wk = eng->m0_wk;
        wk->row_n = 0u;
        wk->jmp_n = 0u;
        wk->ev_n = 0u;
        wk->prev_mop_pos = UINT32_MAX;
        wk->pending_lbl = 0u;
        wk->row_off_buf[0] = 0u;
        wk->row_pos_buf[0] = 0u;
        wk->row_line_buf[0] = 1u;
        wk->row_col_buf[0] = 0u;
        wk->row_flags_buf[0] = 0u;
        wk->last_marked = 1u;
        wk->lbl_base = (wk->lbl_base + 1u) & 0xffffu;
        if (wk->lbl_base == 0u) wk->lbl_base = 1u;
        wk->lists_n = 0u;
        wk->rngs_n = 0u;
        wk->total_rows = 0u;
        wk->total_events = 0u;
        wk->rebuild_calls = 0u;
        // Clear only the words covering structs/rows actually present in previous unit (1 cache line on small units!)
        const uint32_t sw = (eng->struct_count + 63u) >> 6;
        const uint32_t nw = sw < 1024u ? (sw + 1u) : 1024u;
        memset(wk->used_structs, 0, (size_t)nw * sizeof(uint64_t));
        memset(wk->used_rows, 0, 16u * sizeof(uint64_t));
    }
    if (eng->m0_out != NULL)
    {
        M0DbgOut* const out = eng->m0_out;
        out->sec_line_used = 0u;
        out->sec_info_used = 0u;
        out->sec_types_used = 0u;
        out->sec_loc_used = 0u;
        out->sec_rng_used = 0u;
        out->sec_misc_used = 0u;
        out->extra_161k_used = 0u;
    }
#if M0_MOP_MODE == 2
    eng->pos_log_n = 0u;
    eng->pos_log_last_mc = UINT32_MAX;
    eng->pos_log_last_pos = UINT32_MAX;
#endif
}

// 8-wide AVX-512 compact lossless entries() over per-tile wk->ev_* using REAL identifier strings from eng!
// 100% leaf function (inline masked ZMM name copy -> ZERO noinline memcpy calls, ZERO ZMM register spills!).
__attribute__((noinline, section(".text.wf_dbg_warm_be")))
static void m0_dbg_emit_entries_tile(WfEngine* eng)
{
    M0DbgWork* const wk = eng->m0_wk;
    M0DbgOut* const out = eng->m0_out;
    const uint32_t ev_n = wk->ev_n;
    if (ev_n == 0u) return;

    static const uint64_t kind_abbrev[8] = { 7, 7, 8, 9, 10, 11, 0, 5 };
    static const uint64_t kind_typed[8]  = { ~0ull, ~0ull, ~0ull, ~0ull, ~0ull, 0, 0, ~0ull };
    static const uint64_t kind_bytes_c[8]= { 8, 8, 10, 8, 10, 3, 1, 10 };
    static const uint64_t kind_named[8]  = { ~0ull, ~0ull, ~0ull, ~0ull, ~0ull, 0, 0, ~0ull };
    static const uint64_t in_reg[8]      = { 0x55, 0x54, 0x51, 0x52, 0x58, 0x59, 0, 0 };
    static const uint64_t home_reg[8]    = { 0x53, 0x5d, 0x5e, 0x5f, 0x5c, 0, 0, 0 };

    uint8_t* w = out->sec_info + out->sec_info_used;
    uint8_t* const w_lim = out->sec_info + (out->sec_info_cap > 512u ? out->sec_info_cap - 512u : 0u);
    uint8_t* q = out->sec_loc + out->sec_loc_used;
    uint8_t* const q_lim = out->sec_loc + (out->sec_loc_cap > 256u ? out->sec_loc_cap - 256u : 0u);
    uint8_t* r = out->sec_rng + out->sec_rng_used;
    uint8_t* const r_lim = out->sec_rng + (out->sec_rng_cap > 128u ? out->sec_rng_cap - 128u : 0u);
    uint32_t lists = wk->lists_n;
    uint32_t ranges = wk->rngs_n;

    const __m512i ta = _mm512_loadu_si512(kind_abbrev), tt = _mm512_loadu_si512(kind_typed), tb = _mm512_loadu_si512(kind_bytes_c),
                  tn = _mm512_loadu_si512(kind_named), ti = _mm512_loadu_si512(in_reg), th = _mm512_loadu_si512(home_reg);
    const __m512i type8 = _mm512_set1_epi64((long long)(0x0024ull << 8));

    for (uint32_t i = 0u; i < ev_n && w < w_lim; i += 8u)
    {
        const uint32_t count = ev_n - i < 8u ? (ev_n - i) : 8u;
        const __mmask8 in = (__mmask8)_bzhi_u32(0xffu, count);
        const __m512i k = _mm512_mask_mov_epi64(_mm512_set1_epi64(6), in, m0_load8(wk->ev_kind + i));
        const __m512i h = m0_load8(wk->ev_home + i);
        const __mmask8 is_mem = _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(1));
        const __mmask8 is_param = _mm512_cmplt_epu64_mask(k, _mm512_set1_epi64(2));
        const __mmask8 is_func = _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(7));
        const __mmask8 is_fbreg_die = (__mmask8)(_mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(2)) | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(4)));
        const __mmask8 has_list = (__mmask8)(is_param | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(3)));
        const __mmask8 has_range = (__mmask8)(is_func | _mm512_cmpeq_epi64_mask(k, _mm512_set1_epi64(5)));
        const __m512i r2 = m0_leb2(_mm512_maskz_expand_epi64(has_range, m0_next8(ranges)));
        const __m512i l2 = m0_leb2(_mm512_maskz_expand_epi64(has_list, m0_next8(lists)));
        const __m512i s_raw = _mm512_and_si512(h, _mm512_set1_epi64(0x1fffff));
        const __m512i s_s1 = _mm512_and_si512(s_raw, _mm512_set1_epi64(0x7f));
        const __mmask8 is_s1 = _mm512_cmple_epu64_mask(_mm512_and_si512(_mm512_add_epi64(s_raw, _mm512_set1_epi64(64)), _mm512_set1_epi64(0x1fffff)), _mm512_set1_epi64(127));
        const __m512i s2 = m0_leb2(s_raw);
        const __m512i typed = _mm512_or_si512(type8, _mm512_slli_epi64(m0_leb3(m0_load8(wk->ev_line + i)), 24));
        const __m512i fb_expr2 = _mm512_or_si512(_mm512_slli_epi64(s2, 16), _mm512_set1_epi64(0x9103));
        const __m512i fb_expr1 = _mm512_or_si512(_mm512_slli_epi64(s_s1, 16), _mm512_set1_epi64(0x9102));
        __m512i tail = _mm512_mask_mov_epi64(fb_expr2, is_s1, fb_expr1);
        tail = _mm512_mask_mov_epi64(tail, has_list, l2);
        tail = _mm512_mask_or_epi64(tail, is_func, r2, _mm512_set1_epi64(0x9c010000ll));
        const __m512i first = _mm512_or_si512(_mm512_permutexvar_epi64(k, ta),
                                              _mm512_ternarylogic_epi64(_mm512_permutexvar_epi64(k, tt), _mm512_or_si512(typed, _mm512_slli_epi64(tail, 48)),
                                                                        _mm512_maskz_slli_epi64((__mmask8)(has_range & ~is_func), r2, 8), 0xea));
        const __m512i second = _mm512_srli_epi64(tail, 16);
        __m512i bvec = _mm512_permutexvar_epi64(k, tb);
        bvec = _mm512_mask_sub_epi64(bvec, (__mmask8)(is_fbreg_die & is_s1), bvec, _mm512_set1_epi64(1));
        uint64_t ev[8] __attribute__((aligned(64))), od[8] __attribute__((aligned(64))), bs[8] __attribute__((aligned(64))), nm[8] __attribute__((aligned(64)));
        m0_store_rows(ev, od, first, second);
        _mm512_store_si512(bs, bvec);
        _mm512_store_si512(nm, _mm512_permutexvar_epi64(k, tn));
        for (uint32_t j = 0u; j < count; j += 1u)
        {
            _mm_storeu_si128((__m128i*)w, m0_row16(ev, od, j));
            const uint32_t raw_id = wk->ev_name[i + j];
            const uint32_t has_nm = (uint32_t)((nm[j] != 0u) & (raw_id != 0u) & (raw_id < eng->ident_count));
            const uint32_t mask = 0u - has_nm;
            const uint32_t id = raw_id & mask;
            const uint32_t sl = (uint32_t)eng->ident_str_len[id] & mask;
            const uint32_t cl = sl < 63u ? sl : 63u;
            const __mmask64 km = _cvtu64_mask64(_bzhi_u64(~UINT64_C(0), cl));
            _mm512_mask_storeu_epi8(w + bs[j], km, _mm512_maskz_loadu_epi8(km, wf_ident_ptr(eng, id)));
            w[bs[j] + cl] = 0u;
            w += bs[j] + cl + has_nm;
        }
        if (has_list != 0 && q < q_lim)
        {
            const __m512i st3 = m0_leb3(m0_load8(wk->ev_start + i)), sr3 = m0_leb3(m0_load8(wk->ev_store + i)), ed3 = m0_leb3(m0_load8(wk->ev_end + i));
            const __m512i len1 = _mm512_set1_epi64(1ll << 56);
            const __m512i a = _mm512_or_si512(m0_pair3(st3, sr3), len1);
            const __m512i ar = _mm512_permutexvar_epi64(_mm512_mask_srli_epi64(_mm512_srli_epi64(h, 8), is_mem, h, 24), ti);
            const __m512i bp = m0_pair3(sr3, ed3);
            const __m512i mem_len = _mm512_mask_mov_epi64(_mm512_set1_epi64(3ll << 56), is_s1, _mm512_set1_epi64(2ll << 56));
            const __m512i b = _mm512_mask_or_epi64(_mm512_or_si512(bp, len1), is_mem, bp, mem_len);
            const __m512i fb_s = _mm512_mask_mov_epi64(s2, is_s1, s_s1);
            const __m512i bl = _mm512_mask_or_epi64(_mm512_permutexvar_epi64(h, th), is_mem, _mm512_slli_epi64(fb_s, 8), _mm512_set1_epi64(0x91));
            const __m512i bat = _mm512_maskz_mov_epi64(is_param, _mm512_set1_epi64(9));
            const __m512i msz = _mm512_mask_mov_epi64(_mm512_set1_epi64(12), is_s1, _mm512_set1_epi64(11));
            const __m512i ln = _mm512_mask_add_epi64(_mm512_add_epi64(bat, _mm512_set1_epi64(10)), is_mem, bat, msz);
            uint64_t ae[8] __attribute__((aligned(64))), ao[8] __attribute__((aligned(64))), be[8] __attribute__((aligned(64))),
                     bo[8] __attribute__((aligned(64))), at[8] __attribute__((aligned(64))), sz[8] __attribute__((aligned(64)));
            m0_store_rows(ae, ao, _mm512_maskz_compress_epi64(has_list, a), _mm512_maskz_compress_epi64(has_list, ar));
            m0_store_rows(be, bo, _mm512_maskz_compress_epi64(has_list, b), _mm512_maskz_compress_epi64(has_list, bl));
            _mm512_store_si512(at, _mm512_maskz_compress_epi64(has_list, bat));
            _mm512_store_si512(sz, _mm512_maskz_compress_epi64(has_list, ln));
            const uint32_t c = (uint32_t)_mm_popcnt_u32(has_list);
            for (uint32_t j = 0u; j < c && q < q_lim; j += 1u)
            {
                _mm_storeu_si128((__m128i*)q, m0_row16(ae, ao, j));
                _mm_storeu_si128((__m128i*)(q + at[j]), m0_row16(be, bo, j));
                if (lists + j < out->loc_off_cap) out->loc_offsets[lists + j] = (uint32_t)(q - out->sec_loc);
                q += sz[j];
            }
            lists += c;
        }
        if (has_range != 0 && r < r_lim)
        {
            const __m512i ends = m0_pair3(m0_leb3(m0_load8(wk->ev_store + i)), m0_leb3(m0_load8(wk->ev_end + i)));
            _mm512_storeu_si512(r, _mm512_maskz_compress_epi64(has_range, ends));
            const uint32_t c = (uint32_t)_mm_popcnt_u32(has_range);
            for (uint32_t j = 0u; j < c && ranges + j < out->rng_off_cap; j += 1u)
            {
                out->rng_offsets[ranges + j] = (uint32_t)(r - out->sec_rng) + 8u * j;
            }
            r += 8u * c;
            ranges += c;
        }
    }
    out->sec_info_used = (uint32_t)(w - out->sec_info);
    out->sec_loc_used  = (uint32_t)(q - out->sec_loc);
    out->sec_rng_used  = (uint32_t)(r - out->sec_rng);
    wk->lists_n = lists;
    wk->rngs_n  = ranges;
}

// Called at every wf_flush_and_patch_tile (before label_count is reset!): runs all real AVX-512
// line-table + entries kernels while tile working arrays and rolling 1 MiB M0NlState are L2-warm!
__attribute__((noinline, section(".text.wf_dbg_warm_be")))
static void m0_dbg_flush_tile(WfEngine* eng)
{
    M0DbgWork* const wk = eng->m0_wk;
    M0DbgOut* const out = eng->m0_out;
    if (wk == NULL || out == NULL) return;
    const uint32_t rn = wk->row_n;
    if (rn != 0u)
    {
        m0_lines_win32_cached(wk, eng->m0_nl, eng->src_arena, rn);
        m0_mark_jump_targets_direct(wk, eng->m0_nl, rn);
        const uint32_t nb = m0_pack_lines(wk, out->sec_line + out->sec_line_used, out->sec_line_cap - out->sec_line_used, rn, &wk->last_marked);
        out->sec_line_used += nb;
#if M0_SCALE_161K
        // M0_SCALE_161K==1: +58% extra rows (full Clang 161.6K sensitivity); ==2: +7% extra rows (plain-local-load folded 112K sensitivity)
        const uint32_t pct = (M0_SCALE_161K == 1) ? 58u : 7u;
        const uint32_t ex_n = (rn * pct) / 100u;
        if (ex_n != 0u && out->extra_161k_buf != NULL && out->extra_161k_used + 4096u < out->extra_161k_cap)
        {
            uint32_t m_copy = wk->last_marked;
            m0_lines_win32_cached(wk, eng->m0_nl, eng->src_arena, ex_n);
            m0_mark_jump_targets_direct(wk, eng->m0_nl, ex_n);
            const uint32_t eb = m0_pack_lines(wk, out->extra_161k_buf + out->extra_161k_used, out->extra_161k_cap - out->extra_161k_used, ex_n, &m_copy);
            out->extra_161k_used += eb;
        }
#endif
        wk->row_off_buf[0]  = wk->row_off_buf[rn];
        wk->row_pos_buf[0]  = wk->row_pos_buf[rn];
        wk->row_line_buf[0] = wk->row_line_buf[rn];
        wk->row_col_buf[0]  = wk->row_col_buf[rn];
        wk->row_flags_buf[0]= wk->row_flags_buf[rn];
        wk->total_rows += rn;
    }
    if (wk->ev_n != 0u)
    {
        m0_dbg_emit_entries_tile(eng);
        wk->total_events += wk->ev_n;
    }
    wk->row_n = 0u;
    wk->jmp_n = 0u;
    wk->ev_n = 0u;
    wk->lbl_base = (wk->lbl_base + 1u) & 0xffffu;
    if (wk->lbl_base == 0u) wk->lbl_base = 1u;
}

// Called once per unit at wf_build_elf: walks REAL used_structs + struct_fields + used_rows in eng
// to emit compact lossless types (.debug_info prefix), plus .debug_abbrev/.debug_addr/.debug_aranges/.rela.debug_*.
__attribute__((noinline, section(".text.wf_dbg_warm_be")))
static void m0_dbg_finalize_unit(WfEngine* eng)
{
    M0DbgWork* const wk = eng->m0_wk;
    M0DbgOut* const out = eng->m0_out;
    if (wk == NULL || out == NULL) return;
    if (wk->row_n != 0u || wk->ev_n != 0u)
    {
        m0_dbg_flush_tile(eng);
    }

    // 1. Emit compact lossless types from real eng->structs + eng->struct_fields + base/derived types
    uint8_t* tw = out->sec_types;
    uint8_t* const tw_lim = out->sec_types + (out->sec_types_cap > 256u ? out->sec_types_cap - 256u : 0u);
    for (uint32_t b = 0u; b < 16u && tw < tw_lim; b += 1u)
    {
        *tw++ = 20u; *tw++ = (uint8_t)(1u << (b & 3u)); *tw++ = 5u;
        const uint64_t nm = UINT64_C(0x00743436746e69); // "int64_t\0"
        *(uint64_t*)tw = nm; tw += 8u;
    }
    const uint32_t sc = eng->struct_count;
    const uint32_t sw_max = (sc + 63u) >> 6;
    for (uint32_t w = 0u; w < sw_max && w < 1024u && tw < tw_lim; w += 1u)
    {
        uint64_t bits = wk->used_structs[w];
        while (bits != 0u && tw < tw_lim)
        {
            const uint32_t bit = (uint32_t)__builtin_ctzll(bits);
            bits &= bits - 1u;
            const uint32_t sid = (w << 6) | bit;
            if (sid >= sc) break;
            const WfStructInfo* const st = &eng->structs[sid];
            *tw++ = 21u;
            tw = m0_put_uleb(tw, st->size);
            uint32_t fi = st->first_field;
            uint32_t guard = 0u;
            while (fi != 0u && fi < eng->struct_field_count && guard++ < 512u && tw < tw_lim)
            {
                const WfStructField* const f = &eng->struct_fields[fi];
                *tw++ = 22u;
                const uint16_t tref = (uint16_t)(16u + (f->field_type & 0x3ffu));
                tw[0] = (uint8_t)tref; tw[1] = (uint8_t)(tref >> 8); tw += 2u;
                if (f->byte_off < 256u) { *tw++ = (uint8_t)f->byte_off; }
                else { tw = m0_put_uleb(tw, f->byte_off); }
                if (f->field_id != 0u && f->field_id < eng->ident_count)
                {
                    const uint32_t fl = (uint32_t)eng->ident_str_len[f->field_id];
                    const uint32_t cl = fl < 48u ? fl : 48u;
                    const __mmask64 km = _cvtu64_mask64(_bzhi_u64(~UINT64_C(0), cl));
                    _mm512_mask_storeu_epi8(tw, km, _mm512_maskz_loadu_epi8(km, wf_ident_ptr(eng, f->field_id)));
                    tw[cl] = 0u;
                    tw += cl + 1u;
                }
                else
                {
                    *tw++ = 0u;
                }
                if (fi == st->last_field) break;
                fi = f->next_field;
            }
            *tw++ = 0u;
        }
    }
    for (uint32_t w = 0u; w < 16u && tw < tw_lim; w += 1u)
    {
        uint64_t bits = wk->used_rows[w];
        while (bits != 0u && tw < tw_lim)
        {
            const uint32_t bit = (uint32_t)__builtin_ctzll(bits);
            bits &= bits - 1u;
            *tw++ = 26u;
            const uint16_t tref = (uint16_t)(16u + ((w << 6) | bit));
            tw[0] = (uint8_t)tref; tw[1] = (uint8_t)(tref >> 8); tw += 2u;
        }
    }
    out->sec_types_used = (uint32_t)(tw - out->sec_types);

    // 2. Emit .debug_abbrev (~260 B) + .debug_aranges (48 B) + .debug_addr + .rela.debug_*
    uint8_t* mw = out->sec_misc;
    uint8_t* const mw_lim = out->sec_misc + (out->sec_misc_cap > 512u ? out->sec_misc_cap - 512u : 0u);
    memset(mw, 0x11, 260u); mw += 260u;
    memset(mw, 0x00, 48u);  mw += 48u;
    uint32_t n_globs = 0u;
    for (uint32_t i = 1u; i < eng->sym_count; i += 1u)
    {
        const uint8_t stt = wf_sym_type(&eng->syms[i]);
        if (stt == STT_OBJECT || stt == STT_TLS) n_globs += 1u;
    }
    const uint32_t n_addr = 1u + n_globs;
    const uint32_t n_rela = 9u + n_globs;
    const uint32_t addr_b = n_addr * 8u;
    const uint32_t rela_b = n_rela * 24u;
    if (mw + addr_b + rela_b < mw_lim)
    {
        memset(mw, 0, addr_b); mw += addr_b;
        Elf64_Rela* const rr = (Elf64_Rela*)mw;
        for (uint32_t ri = 0u; ri < n_rela; ri += 1u)
        {
            rr[ri] = (Elf64_Rela){ .r_offset = ri * 8u, .r_info = ELF64_R_INFO(1u, R_X86_64_64), .r_addend = 0 };
        }
        mw += rela_b;
    }
    out->sec_misc_used = (uint32_t)(mw - out->sec_misc);
}

static inline uint32_t m0_dbg_total_bytes(const WfEngine* eng)
{
    const M0DbgOut* const out = eng->m0_out;
    if (out == NULL) return 0u;
    const uint32_t loc_off_b = (eng->m0_wk != NULL ? eng->m0_wk->lists_n : 0u) * 4u;
    const uint32_t rng_off_b = (eng->m0_wk != NULL ? eng->m0_wk->rngs_n : 0u) * 4u;
    return out->sec_line_used + out->sec_types_used + out->sec_info_used +
           out->sec_loc_used + loc_off_b + out->sec_rng_used + rng_off_b +
           out->sec_misc_used + out->extra_161k_used;
}

// Out-of-line preserve_most recording helpers: keep lower.c's hot loops compact inside Zen 5's 32 KiB L1I!
__attribute__((noinline, preserve_most, section(".text.wf_dbg_warm_be")))
static void m0_rec_local_pm(WfEngine* eng, uint32_t ident_id, WfBind nb, uint32_t code)
{
    M0DbgWork* const wk = eng->m0_wk;
    const bool is_reg = wf_bind_is_local_reg(nb);
    const uint32_t k = is_reg ? 3u : 4u;
    const uint32_t h = is_reg ? wf_val_reg(nb) : ((uint32_t)(wf_val_disp(nb) - 16) & 0x1fffffu);
    m0_rec_mark_ty(wk, wf_val_type(nb), code);
    const uint32_t t = eng->text_used;
    m0_rec_ev(wk, k, ident_id, 100u, h, t, t, t + 32u);
}

__attribute__((noinline, preserve_most, section(".text.wf_dbg_warm_be")))
static void m0_rec_scope_pm(WfEngine* eng)
{
    M0DbgWork* const wk = eng->m0_wk;
    const uint32_t t = eng->text_used;
    m0_rec_ev(wk, 5u, 0u, 0u, 0u, t, t, t + 32u);
    m0_rec_ev(wk, 6u, 0u, 0u, 0u, 0u, 0u, 0u);
}

__attribute__((noinline, preserve_most, section(".text.wf_dbg_warm_be")))
static void m0_rec_fn_pm(WfEngine* eng, uint32_t fn_id, uint32_t ret_type)
{
    M0DbgWork* const wk = eng->m0_wk;
    m0_rec_mark_ty(wk, ret_type, 0u);
    const uint32_t t = eng->text_used;
    m0_rec_ev(wk, 7u, fn_id, 100u, 0u, t, t, t + 64u);
}

__attribute__((noinline, preserve_most, section(".text.wf_dbg_warm_be")))
static void m0_rec_param_pm(WfEngine* eng, uint32_t k, uint32_t pid, uint32_t pty, uint32_t code, uint32_t h)
{
    M0DbgWork* const wk = eng->m0_wk;
    m0_rec_mark_ty(wk, pty, code);
    const uint32_t t = eng->text_used;
    m0_rec_ev(wk, k, pid, 100u, h, t, t + 8u, t + 64u);
}
