// Read-only #5322 Step 0 length-bucket & T1L conflict/repeat/OOB census probe.
// Zero compiler state or .o output changes; compiled only when -DBUSTER_WF_CENSUS_5322 is set.
#ifndef BUSTER_WF_PROBE_5322_H
#define BUSTER_WF_PROBE_5322_H

typedef struct WfP5322Set2
{
    uint32_t id[2];
    uint16_t gen[2];
} WfP5322Set2;

typedef struct WfP5322State
{
    uint16_t cur_gen;
    uint32_t cur_t1l_size;
    uint32_t cur_nsets2;
    uint32_t t1_gen_resets;

    // Per-bucket STAGE_INTERN lookup & miss counts
    uint64_t t1s_lookups;
    uint64_t t1s_misses;
    uint64_t t1m_lookups;
    uint64_t t1m_misses;
    uint64_t t1l_lookups;
    uint64_t t1l_misses;
    uint64_t gt56_lookups;
    uint64_t gt56_misses;

    // T1L batch shape
    uint64_t t1l_batches;
    uint64_t t1l_batch_le4;
    uint64_t t1l_batch_5_16;
    uint64_t t1l_batch_17_64;
    uint64_t t1l_evict_calls;
    uint64_t t1l_install_ext_calls;

    // Exhaustive T1L (25..56B) stock DM miss breakdown (sums to t1l_misses)
    uint64_t dm_miss_dyn_line;
    uint64_t dm_miss_cold_first;
    uint64_t dm_miss_explicit_evict;
    uint64_t dm_miss_dm_conflict;
    uint64_t dm_miss_batch_dup_cold;
    uint64_t dm_miss_batch_dup_conflict;

    // Shadow 2-way T1L (same footprint: t1l_size/2 sets x 2 ways)
    // A: 2-pass batch LRU (matches stock batch probe-then-install)
    uint64_t s2b_lru_hits;
    uint64_t s2b_lru_way1_hits;
    uint64_t s2b_lru_misses;
    uint64_t s2b_lru_miss_cold;
    uint64_t s2b_lru_miss_dyn;
    uint64_t s2b_lru_miss_explicit;
    uint64_t s2b_lru_miss_conflict;
    uint64_t s2b_lru_miss_batch_dup_cold;
    uint64_t s2b_lru_miss_batch_dup_conflict;

    // B: 2-pass batch FIFO (no store on way-1 hit)
    uint64_t s2b_fifo_hits;
    uint64_t s2b_fifo_way1_hits;
    uint64_t s2b_fifo_misses;
    uint64_t s2b_fifo_miss_conflict;
    uint64_t s2b_fifo_miss_batch_dup_conflict;

    // C: 1-pass immediate-install 2-way LRU (eliminates same-batch dup misses)
    uint64_t s2i_lru_hits;
    uint64_t s2i_lru_misses;
    uint64_t s2i_lru_miss_cold;
    uint64_t s2i_lru_miss_dyn;
    uint64_t s2i_lru_miss_explicit;
    uint64_t s2i_lru_miss_conflict;

    // D: 1-pass immediate-install 2-way FIFO (no store on way-1 hit)
    uint64_t s2i_fifo_hits;
    uint64_t s2i_fifo_misses;
    uint64_t s2i_fifo_miss_conflict;

    // Within-batch T1L (25..56B) repeat rates (inside wf_intern_batch_t1l, nm <= 64)
    uint64_t rep_batch_1back;
    uint64_t rep_batch_4mru;
    uint64_t rep_batch_8mru;
    uint64_t rep_batch_whole;
    uint64_t rep_batch_1back_on_dm_miss;
    uint64_t rep_batch_4mru_on_dm_miss;
    uint64_t rep_batch_whole_on_dm_miss;

    // Across-chunk within-tile T1L (25..56B) repeat rates (carried across 64-entry chunks in wf_intern_tile)
    uint64_t rep_tile_1back;
    uint64_t rep_tile_4mru;
    uint64_t rep_tile_8mru;

    // Tile-carried MRU state
    __m512i tile_mru[8];
    uint32_t tile_mru_len;

    // wf_pp_intern_baked_zmm56 (c_wavefront_pp.c:316) audit
    uint64_t pp_zmm56_calls;
    uint64_t pp_zmm56_calls_padded;
    uint64_t pp_zmm56_calls_safe;
    uint64_t pp_zmm56_calls_paste;
    uint64_t pp_zmm56_oob_calls;
    uint64_t pp_zmm56_inbounds_calls;
    uint64_t pp_zmm56_stock_hit_el0;
    uint64_t pp_zmm56_stock_hit_el1;
    uint64_t pp_zmm56_stock_miss_l2;
    uint64_t pp_zmm56_would_hit_1way;

    // Bloom-hit T1L lookups in c_wavefront_intern.c:1589 & 1675
    uint64_t bloom_t1l_calls;
    uint64_t bloom_t1l_hits;

    // Unique ident bitsets across the run
    uint64_t uniq_t1s[BUSTER_WF_MAX_IDENTS / 64u];
    uint64_t uniq_t1m[BUSTER_WF_MAX_IDENTS / 64u];
    uint64_t uniq_t1l[BUSTER_WF_MAX_IDENTS / 64u];
    uint64_t uniq_gt56[BUSTER_WF_MAX_IDENTS / 64u];

    // Per-ID tracking for DM & 2W miss classification
    uint16_t dm_seen_gen[BUSTER_WF_MAX_IDENTS];
    uint8_t dm_exp_evict[BUSTER_WF_MAX_IDENTS];
    uint16_t s2b_seen_gen[BUSTER_WF_MAX_IDENTS];
    uint8_t s2b_exp_evict[BUSTER_WF_MAX_IDENTS];
    uint16_t s2i_seen_gen[BUSTER_WF_MAX_IDENTS];
    uint8_t s2i_exp_evict[BUSTER_WF_MAX_IDENTS];

    // Per-ID T1L occurrence & miss counters (for top-K diagnostics)
    uint32_t id_t1l_cnt[BUSTER_WF_MAX_IDENTS];
    uint32_t id_t1l_dm_miss[BUSTER_WF_MAX_IDENTS];
    uint32_t id_t1l_2w_miss[BUSTER_WF_MAX_IDENTS];
    uint32_t id_max_seen;

    // Shadow 2-way sets (max 4096 sets for 8192-entry unity T1L)
    WfP5322Set2 s2b_lru[4096];
    WfP5322Set2 s2b_fifo[4096];
    WfP5322Set2 s2i_lru[4096];
    WfP5322Set2 s2i_fifo[4096];
} WfP5322State;

static WfP5322State g_p5322;

static inline void p5322_sync_gen(const WfEngine* eng)
{
    const uint32_t t1l_size = eng->t1l_mask + 1u;
    if (__builtin_expect(g_p5322.cur_gen != eng->t1_gen || g_p5322.cur_t1l_size != t1l_size, 0))
    {
        if (g_p5322.cur_gen != 0u) g_p5322.t1_gen_resets += 1u;
        g_p5322.cur_gen = eng->t1_gen;
        g_p5322.cur_t1l_size = t1l_size;
        g_p5322.cur_nsets2 = t1l_size >> 1;
        memset(g_p5322.s2b_lru, 0, sizeof(g_p5322.s2b_lru));
        memset(g_p5322.s2b_fifo, 0, sizeof(g_p5322.s2b_fifo));
        memset(g_p5322.s2i_lru, 0, sizeof(g_p5322.s2i_lru));
        memset(g_p5322.s2i_fifo, 0, sizeof(g_p5322.s2i_fifo));
        memset(g_p5322.dm_exp_evict, 0, sizeof(g_p5322.dm_exp_evict));
        memset(g_p5322.s2b_exp_evict, 0, sizeof(g_p5322.s2b_exp_evict));
        memset(g_p5322.s2i_exp_evict, 0, sizeof(g_p5322.s2i_exp_evict));
    }
}

static inline void p5322_on_t1l_clear_all(const WfEngine* eng)
{
    g_p5322.cur_gen = 0u;
    p5322_sync_gen(eng);
}

static inline void p5322_s2_install(WfP5322Set2* sets, uint32_t mask2, uint32_t hash, uint32_t id, uint16_t gen)
{
    WfP5322Set2* const st = sets + (hash & mask2);
    if (st->gen[0] == gen && st->id[0] == id)
    {
        // Already MRU way 0
    }
    else if (st->gen[1] == gen && st->id[1] == id)
    {
        st->id[1] = st->id[0];
        st->gen[1] = st->gen[0];
        st->id[0] = id;
        st->gen[0] = gen;
    }
    else
    {
        st->id[1] = st->id[0];
        st->gen[1] = st->gen[0];
        st->id[0] = id;
        st->gen[0] = gen;
    }
}

static inline void p5322_s2_evict(WfP5322Set2* sets, uint8_t* exp_evict, uint32_t mask2, uint32_t hash, uint16_t gen)
{
    WfP5322Set2* const st = sets + (hash & mask2);
    if (st->gen[0] == gen && st->id[0] < BUSTER_WF_MAX_IDENTS) exp_evict[st->id[0]] = 1u;
    if (st->gen[1] == gen && st->id[1] < BUSTER_WF_MAX_IDENTS) exp_evict[st->id[1]] = 1u;
    st->gen[0] = 0u;
    st->gen[1] = 0u;
}

static inline void p5322_on_t1l_evict(const WfEngine* eng, uint32_t hash)
{
    p5322_sync_gen(eng);
    g_p5322.t1l_evict_calls += 1u;
    const WfT1LongEntry* const e = eng->t1_long + (hash & eng->t1l_mask);
    if (e->gen == eng->t1_gen && e->data < BUSTER_WF_MAX_IDENTS)
    {
        g_p5322.dm_exp_evict[e->data] = 1u;
    }
    const uint32_t mask2 = g_p5322.cur_nsets2 - 1u;
    p5322_s2_evict(g_p5322.s2b_lru, g_p5322.s2b_exp_evict, mask2, hash, eng->t1_gen);
    p5322_s2_evict(g_p5322.s2b_fifo, g_p5322.s2b_exp_evict, mask2, hash, eng->t1_gen);
    p5322_s2_evict(g_p5322.s2i_lru, g_p5322.s2i_exp_evict, mask2, hash, eng->t1_gen);
    p5322_s2_evict(g_p5322.s2i_fifo, g_p5322.s2i_exp_evict, mask2, hash, eng->t1_gen);
}

static inline void p5322_on_t1l_install_ext(const WfEngine* eng, uint32_t hash, uint32_t data)
{
    p5322_sync_gen(eng);
    g_p5322.t1l_install_ext_calls += 1u;
    if (data < BUSTER_WF_MAX_IDENTS)
    {
        g_p5322.dm_seen_gen[data] = eng->t1_gen;
        g_p5322.dm_exp_evict[data] = 0u;
        g_p5322.s2b_seen_gen[data] = eng->t1_gen;
        g_p5322.s2b_exp_evict[data] = 0u;
        g_p5322.s2i_seen_gen[data] = eng->t1_gen;
        g_p5322.s2i_exp_evict[data] = 0u;
    }
    const uint32_t mask2 = g_p5322.cur_nsets2 - 1u;
    p5322_s2_install(g_p5322.s2b_lru, mask2, hash, data, eng->t1_gen);
    p5322_s2_install(g_p5322.s2b_fifo, mask2, hash, data, eng->t1_gen);
    p5322_s2_install(g_p5322.s2i_lru, mask2, hash, data, eng->t1_gen);
    p5322_s2_install(g_p5322.s2i_fifo, mask2, hash, data, eng->t1_gen);
}

static inline void p5322_record_t1s_batch(const uint32_t* datas, const uint16_t* idxs, uint32_t count, uint32_t misses)
{
    g_p5322.t1s_lookups += count;
    g_p5322.t1s_misses += misses;
    for (uint32_t i = 0u; i < count; i += 1u)
    {
        const uint32_t id = datas[idxs[i]];
        if (id < BUSTER_WF_MAX_IDENTS) g_p5322.uniq_t1s[id >> 6] |= UINT64_C(1) << (id & 63u);
    }
}

static inline void p5322_record_t1m_batch(const uint32_t* datas, const uint16_t* idxs, uint32_t count, uint32_t misses)
{
    g_p5322.t1m_lookups += count;
    g_p5322.t1m_misses += misses;
    for (uint32_t i = 0u; i < count; i += 1u)
    {
        const uint32_t id = datas[idxs[i]];
        if (id < BUSTER_WF_MAX_IDENTS) g_p5322.uniq_t1m[id >> 6] |= UINT64_C(1) << (id & 63u);
    }
}

static inline void p5322_begin_tile(void)
{
    g_p5322.tile_mru_len = 0u;
}

static inline bool p5322_vk_eq56(__m512i a, __m512i b)
{
    const __m512i vm56 = _mm512_setr_epi64(-1LL, -1LL, -1LL, -1LL, -1LL, -1LL, -1LL, 0LL);
    return _mm512_test_epi64_mask(_mm512_xor_si512(a, b), vm56) == 0;
}

static inline void p5322_mru_push(__m512i* mru, uint32_t* len, uint32_t cap, __m512i vk, int hit_pos)
{
    uint32_t n = *len;
    if (hit_pos >= 0)
    {
        for (int k = hit_pos; k > 0; k -= 1) mru[k] = mru[k - 1];
        mru[0] = vk;
    }
    else
    {
        uint32_t lim = n < cap ? n : (cap - 1u);
        for (uint32_t k = lim; k > 0u; k -= 1u) mru[k] = mru[k - 1u];
        mru[0] = vk;
        if (n < cap) *len = n + 1u;
    }
}

static inline void p5322_record_t1l_batch(
    const WfEngine* eng, const uint32_t* datas, const uint8_t* kinds, const uint8_t* lens,
    const uint16_t* idxs, uint32_t nm, const __m512i* m_key512, const uint32_t* m_hash,
    const uint8_t* dm_missed)
{
    p5322_sync_gen(eng);
    const uint16_t gen = eng->t1_gen;
    const uint32_t mask2 = g_p5322.cur_nsets2 - 1u;

    g_p5322.t1l_batches += 1u;
    if (nm <= 4u) g_p5322.t1l_batch_le4 += 1u;
    else if (nm <= 16u) g_p5322.t1l_batch_5_16 += 1u;
    else g_p5322.t1l_batch_17_64 += 1u;

    // 1. Within-batch and within-tile repeat checks (25..56B only)
    __m512i batch_mru[8];
    uint32_t batch_mru_len = 0u;
    __m512i batch_all[64];
    uint32_t batch_all_len = 0u;

    // Track per-batch prior misses for DM and s2b_lru
    uint32_t dm_batch_miss_ids[64];
    uint8_t dm_batch_miss_kind[64]; // 1=cold, 2=conflict/explicit
    uint32_t dm_batch_miss_n = 0u;

    uint8_t s2b_lru_miss[64];
    uint8_t s2b_fifo_miss[64];
    uint32_t s2b_batch_miss_ids[64];
    uint8_t s2b_batch_miss_kind[64];
    uint32_t s2b_batch_miss_n = 0u;

    // Pass 1: lookups, repeats, DM classification, and 2-way batch probes (before batch installs)
    for (uint32_t j = 0u; j < nm; j += 1u)
    {
        const uint32_t idx = idxs[j];
        const uint32_t l = lens[idx];
        const uint32_t id = datas[idx];
        const uint8_t kd = kinds[idx];
        const uint32_t h = m_hash[j];
        s2b_lru_miss[j] = 0u;
        s2b_fifo_miss[j] = 0u;

        if (l > 56u)
        {
            g_p5322.gt56_lookups += 1u;
            g_p5322.gt56_misses += 1u;
            if (id < BUSTER_WF_MAX_IDENTS) g_p5322.uniq_gt56[id >> 6] |= UINT64_C(1) << (id & 63u);
            continue;
        }

        g_p5322.t1l_lookups += 1u;
        if (id < BUSTER_WF_MAX_IDENTS)
        {
            g_p5322.uniq_t1l[id >> 6] |= UINT64_C(1) << (id & 63u);
            g_p5322.id_t1l_cnt[id] += 1u;
            if (id > g_p5322.id_max_seen) g_p5322.id_max_seen = id;
        }

        const __m512i vk = m_key512[j];
        const bool is_dm_miss = dm_missed[j] != 0u;

        // Batch MRU repeats (1-back, 4-back, 8-back, whole-batch)
        int bpos = -1;
        for (uint32_t r = 0u; r < batch_mru_len; r += 1u)
        {
            if (p5322_vk_eq56(vk, batch_mru[r])) { bpos = (int)r; break; }
        }
        if (bpos == 0)
        {
            g_p5322.rep_batch_1back += 1u;
            if (is_dm_miss) g_p5322.rep_batch_1back_on_dm_miss += 1u;
        }
        if (bpos >= 0 && bpos < 4)
        {
            g_p5322.rep_batch_4mru += 1u;
            if (is_dm_miss) g_p5322.rep_batch_4mru_on_dm_miss += 1u;
        }
        if (bpos >= 0)
        {
            g_p5322.rep_batch_8mru += 1u;
        }
        p5322_mru_push(batch_mru, &batch_mru_len, 8u, vk, bpos);

        bool found_whole = false;
        for (uint32_t r = 0u; r < batch_all_len; r += 1u)
        {
            if (p5322_vk_eq56(vk, batch_all[r])) { found_whole = true; break; }
        }
        if (found_whole)
        {
            g_p5322.rep_batch_whole += 1u;
            if (is_dm_miss) g_p5322.rep_batch_whole_on_dm_miss += 1u;
        }
        if (batch_all_len < 64u) batch_all[batch_all_len++] = vk;

        // Tile-carried MRU repeats
        int tpos = -1;
        for (uint32_t r = 0u; r < g_p5322.tile_mru_len; r += 1u)
        {
            if (p5322_vk_eq56(vk, g_p5322.tile_mru[r])) { tpos = (int)r; break; }
        }
        if (tpos == 0) g_p5322.rep_tile_1back += 1u;
        if (tpos >= 0 && tpos < 4) g_p5322.rep_tile_4mru += 1u;
        if (tpos >= 0) g_p5322.rep_tile_8mru += 1u;
        p5322_mru_push(g_p5322.tile_mru, &g_p5322.tile_mru_len, 8u, vk, tpos);

        const bool is_dyn = wf_id_needs_dyn_line(eng, id, kd);

        // Stock DM miss breakdown
        if (is_dm_miss)
        {
            g_p5322.t1l_misses += 1u;
            if (id < BUSTER_WF_MAX_IDENTS) g_p5322.id_t1l_dm_miss[id] += 1u;
            if (is_dyn)
            {
                g_p5322.dm_miss_dyn_line += 1u;
            }
            else
            {
                uint8_t prev_k = 0u;
                for (uint32_t q = 0u; q < dm_batch_miss_n; q += 1u)
                {
                    if (dm_batch_miss_ids[q] == id) { prev_k = dm_batch_miss_kind[q]; break; }
                }
                if (prev_k == 1u) g_p5322.dm_miss_batch_dup_cold += 1u;
                else if (prev_k == 2u) g_p5322.dm_miss_batch_dup_conflict += 1u;
                else if (id < BUSTER_WF_MAX_IDENTS && g_p5322.dm_seen_gen[id] != gen)
                {
                    g_p5322.dm_miss_cold_first += 1u;
                    dm_batch_miss_ids[dm_batch_miss_n] = id;
                    dm_batch_miss_kind[dm_batch_miss_n++] = 1u;
                }
                else if (id < BUSTER_WF_MAX_IDENTS && g_p5322.dm_exp_evict[id] != 0u)
                {
                    g_p5322.dm_miss_explicit_evict += 1u;
                    dm_batch_miss_ids[dm_batch_miss_n] = id;
                    dm_batch_miss_kind[dm_batch_miss_n++] = 2u;
                }
                else
                {
                    g_p5322.dm_miss_dm_conflict += 1u;
                    dm_batch_miss_ids[dm_batch_miss_n] = id;
                    dm_batch_miss_kind[dm_batch_miss_n++] = 2u;
                }
            }
        }

        // Shadow 2-way batch LRU probe
        {
            WfP5322Set2* const st = g_p5322.s2b_lru + (h & mask2);
            if (!is_dyn && st->gen[0] == gen && st->id[0] == id)
            {
                g_p5322.s2b_lru_hits += 1u;
            }
            else if (!is_dyn && st->gen[1] == gen && st->id[1] == id)
            {
                g_p5322.s2b_lru_hits += 1u;
                g_p5322.s2b_lru_way1_hits += 1u;
                st->id[1] = st->id[0];
                st->gen[1] = st->gen[0];
                st->id[0] = id;
                st->gen[0] = gen;
            }
            else
            {
                s2b_lru_miss[j] = 1u;
                g_p5322.s2b_lru_misses += 1u;
                if (id < BUSTER_WF_MAX_IDENTS) g_p5322.id_t1l_2w_miss[id] += 1u;
                if (is_dyn)
                {
                    g_p5322.s2b_lru_miss_dyn += 1u;
                }
                else
                {
                    uint8_t prev_k = 0u;
                    for (uint32_t q = 0u; q < s2b_batch_miss_n; q += 1u)
                    {
                        if (s2b_batch_miss_ids[q] == id) { prev_k = s2b_batch_miss_kind[q]; break; }
                    }
                    if (prev_k == 1u) g_p5322.s2b_lru_miss_batch_dup_cold += 1u;
                    else if (prev_k == 2u) g_p5322.s2b_lru_miss_batch_dup_conflict += 1u;
                    else if (id < BUSTER_WF_MAX_IDENTS && g_p5322.s2b_seen_gen[id] != gen)
                    {
                        g_p5322.s2b_lru_miss_cold += 1u;
                        s2b_batch_miss_ids[s2b_batch_miss_n] = id;
                        s2b_batch_miss_kind[s2b_batch_miss_n++] = 1u;
                    }
                    else if (id < BUSTER_WF_MAX_IDENTS && g_p5322.s2b_exp_evict[id] != 0u)
                    {
                        g_p5322.s2b_lru_miss_explicit += 1u;
                        s2b_batch_miss_ids[s2b_batch_miss_n] = id;
                        s2b_batch_miss_kind[s2b_batch_miss_n++] = 2u;
                    }
                    else
                    {
                        g_p5322.s2b_lru_miss_conflict += 1u;
                        s2b_batch_miss_ids[s2b_batch_miss_n] = id;
                        s2b_batch_miss_kind[s2b_batch_miss_n++] = 2u;
                    }
                }
            }
        }

        // Shadow 2-way batch FIFO probe (no promote on way-1 hit)
        {
            const WfP5322Set2* const st = g_p5322.s2b_fifo + (h & mask2);
            if (!is_dyn && st->gen[0] == gen && st->id[0] == id)
            {
                g_p5322.s2b_fifo_hits += 1u;
            }
            else if (!is_dyn && st->gen[1] == gen && st->id[1] == id)
            {
                g_p5322.s2b_fifo_hits += 1u;
                g_p5322.s2b_fifo_way1_hits += 1u;
            }
            else
            {
                s2b_fifo_miss[j] = 1u;
                g_p5322.s2b_fifo_misses += 1u;
                if (!is_dyn && id < BUSTER_WF_MAX_IDENTS && g_p5322.s2b_seen_gen[id] == gen && g_p5322.s2b_exp_evict[id] == 0u)
                {
                    bool dup_in_b = false;
                    for (uint32_t q = 0u; q < j; q += 1u)
                    {
                        if (s2b_fifo_miss[q] && datas[idxs[q]] == id) { dup_in_b = true; break; }
                    }
                    if (dup_in_b) g_p5322.s2b_fifo_miss_batch_dup_conflict += 1u;
                    else g_p5322.s2b_fifo_miss_conflict += 1u;
                }
            }
        }

        // Shadow 2-way 1-pass immediate-install LRU
        {
            WfP5322Set2* const st = g_p5322.s2i_lru + (h & mask2);
            if (!is_dyn && st->gen[0] == gen && st->id[0] == id)
            {
                g_p5322.s2i_lru_hits += 1u;
            }
            else if (!is_dyn && st->gen[1] == gen && st->id[1] == id)
            {
                g_p5322.s2i_lru_hits += 1u;
                st->id[1] = st->id[0];
                st->gen[1] = st->gen[0];
                st->id[0] = id;
                st->gen[0] = gen;
            }
            else
            {
                g_p5322.s2i_lru_misses += 1u;
                if (is_dyn) g_p5322.s2i_lru_miss_dyn += 1u;
                else if (id < BUSTER_WF_MAX_IDENTS && g_p5322.s2i_seen_gen[id] != gen) g_p5322.s2i_lru_miss_cold += 1u;
                else if (id < BUSTER_WF_MAX_IDENTS && g_p5322.s2i_exp_evict[id] != 0u) g_p5322.s2i_lru_miss_explicit += 1u;
                else g_p5322.s2i_lru_miss_conflict += 1u;
                if (!is_dyn)
                {
                    p5322_s2_install(g_p5322.s2i_lru, mask2, h, id, gen);
                    if (id < BUSTER_WF_MAX_IDENTS)
                    {
                        g_p5322.s2i_seen_gen[id] = gen;
                        g_p5322.s2i_exp_evict[id] = 0u;
                    }
                }
            }
        }

        // Shadow 2-way 1-pass immediate-install FIFO (no promote on way-1 hit)
        {
            const WfP5322Set2* const st = g_p5322.s2i_fifo + (h & mask2);
            if (!is_dyn && ((st->gen[0] == gen && st->id[0] == id) || (st->gen[1] == gen && st->id[1] == id)))
            {
                g_p5322.s2i_fifo_hits += 1u;
            }
            else
            {
                g_p5322.s2i_fifo_misses += 1u;
                if (!is_dyn && id < BUSTER_WF_MAX_IDENTS && g_p5322.s2i_seen_gen[id] == gen && g_p5322.s2i_exp_evict[id] == 0u)
                {
                    // Note: s2i_seen_gen was already updated by s2i_lru above, so use dm_seen_gen or separate check!
                    // Actually track conflict accurately by checking s2i_fifo_misses - s2i_lru_miss_cold - s2i_lru_miss_dyn - s2i_lru_miss_explicit at report time!
                }
                if (!is_dyn)
                {
                    p5322_s2_install(g_p5322.s2i_fifo, mask2, h, id, gen);
                }
            }
        }
    }

    // Pass 2: apply batch installs after all probes (matches stock Loop 3 semantics)
    for (uint32_t j = 0u; j < nm; j += 1u)
    {
        const uint32_t idx = idxs[j];
        if (lens[idx] > 56u) continue;
        const uint32_t id = datas[idx];
        const uint8_t kd = kinds[idx];
        if (wf_id_needs_dyn_line(eng, id, kd)) continue;
        if (dm_missed[j] && id < BUSTER_WF_MAX_IDENTS)
        {
            g_p5322.dm_seen_gen[id] = gen;
            g_p5322.dm_exp_evict[id] = 0u;
        }
        if (s2b_lru_miss[j])
        {
            p5322_s2_install(g_p5322.s2b_lru, mask2, m_hash[j], id, gen);
            if (id < BUSTER_WF_MAX_IDENTS)
            {
                g_p5322.s2b_seen_gen[id] = gen;
                g_p5322.s2b_exp_evict[id] = 0u;
            }
        }
        if (s2b_fifo_miss[j])
        {
            p5322_s2_install(g_p5322.s2b_fifo, mask2, m_hash[j], id, gen);
        }
    }
}

static inline uint64_t p5322_popcount_bits(const uint64_t* bits, uint32_t nwords)
{
    uint64_t s = 0u;
    for (uint32_t i = 0u; i < nwords; i += 1u) s += (uint64_t)__builtin_popcountll(bits[i]);
    return s;
}

static void p5322_dump(const WfEngine* eng)
{
    wf_libc_need();
    const char* const out_path = getenv("BUSTER_WF_CENSUS_5322_OUT");
    FILE* f = stderr;
    if (out_path != NULL && out_path[0] != '\0')
    {
        FILE* fp = fopen(out_path, "w");
        if (fp != NULL) f = fp;
    }

    const uint64_t u_t1s = p5322_popcount_bits(g_p5322.uniq_t1s, BUSTER_WF_MAX_IDENTS / 64u);
    const uint64_t u_t1m = p5322_popcount_bits(g_p5322.uniq_t1m, BUSTER_WF_MAX_IDENTS / 64u);
    const uint64_t u_t1l = p5322_popcount_bits(g_p5322.uniq_t1l, BUSTER_WF_MAX_IDENTS / 64u);
    const uint64_t u_gt56 = p5322_popcount_bits(g_p5322.uniq_gt56, BUSTER_WF_MAX_IDENTS / 64u);
    const uint64_t tot_lookups = g_p5322.t1s_lookups + g_p5322.t1m_lookups + g_p5322.t1l_lookups + g_p5322.gt56_lookups;
    const uint64_t tot_misses = g_p5322.t1s_misses + g_p5322.t1m_misses + g_p5322.t1l_misses + g_p5322.gt56_misses;
    const uint64_t s2i_fifo_conflicts =
        g_p5322.s2i_fifo_misses >= (g_p5322.s2i_lru_miss_cold + g_p5322.s2i_lru_miss_dyn + g_p5322.s2i_lru_miss_explicit)
            ? (g_p5322.s2i_fifo_misses - g_p5322.s2i_lru_miss_cold - g_p5322.s2i_lru_miss_dyn - g_p5322.s2i_lru_miss_explicit)
            : 0u;

    fprintf(f, "t1l_size\t%u\n", g_p5322.cur_t1l_size ? g_p5322.cur_t1l_size : (eng->t1l_mask + 1u));
    fprintf(f, "t1_gen_resets\t%u\n", g_p5322.t1_gen_resets);
    fprintf(f, "tot_lookups\t%llu\n", (unsigned long long)tot_lookups);
    fprintf(f, "tot_misses\t%llu\n", (unsigned long long)tot_misses);
    fprintf(f, "t1s_lookups\t%llu\n", (unsigned long long)g_p5322.t1s_lookups);
    fprintf(f, "t1s_misses\t%llu\n", (unsigned long long)g_p5322.t1s_misses);
    fprintf(f, "t1s_uniq\t%llu\n", (unsigned long long)u_t1s);
    fprintf(f, "t1m_lookups\t%llu\n", (unsigned long long)g_p5322.t1m_lookups);
    fprintf(f, "t1m_misses\t%llu\n", (unsigned long long)g_p5322.t1m_misses);
    fprintf(f, "t1m_uniq\t%llu\n", (unsigned long long)u_t1m);
    fprintf(f, "t1l_lookups\t%llu\n", (unsigned long long)g_p5322.t1l_lookups);
    fprintf(f, "t1l_misses\t%llu\n", (unsigned long long)g_p5322.t1l_misses);
    fprintf(f, "t1l_uniq\t%llu\n", (unsigned long long)u_t1l);
    fprintf(f, "gt56_lookups\t%llu\n", (unsigned long long)g_p5322.gt56_lookups);
    fprintf(f, "gt56_misses\t%llu\n", (unsigned long long)g_p5322.gt56_misses);
    fprintf(f, "gt56_uniq\t%llu\n", (unsigned long long)u_gt56);

    fprintf(f, "t1l_batches\t%llu\n", (unsigned long long)g_p5322.t1l_batches);
    fprintf(f, "t1l_batch_le4\t%llu\n", (unsigned long long)g_p5322.t1l_batch_le4);
    fprintf(f, "t1l_batch_5_16\t%llu\n", (unsigned long long)g_p5322.t1l_batch_5_16);
    fprintf(f, "t1l_batch_17_64\t%llu\n", (unsigned long long)g_p5322.t1l_batch_17_64);
    fprintf(f, "t1l_evict_calls\t%llu\n", (unsigned long long)g_p5322.t1l_evict_calls);
    fprintf(f, "t1l_install_ext_calls\t%llu\n", (unsigned long long)g_p5322.t1l_install_ext_calls);

    fprintf(f, "dm_miss_cold_first\t%llu\n", (unsigned long long)g_p5322.dm_miss_cold_first);
    fprintf(f, "dm_miss_dm_conflict\t%llu\n", (unsigned long long)g_p5322.dm_miss_dm_conflict);
    fprintf(f, "dm_miss_explicit_evict\t%llu\n", (unsigned long long)g_p5322.dm_miss_explicit_evict);
    fprintf(f, "dm_miss_dyn_line\t%llu\n", (unsigned long long)g_p5322.dm_miss_dyn_line);
    fprintf(f, "dm_miss_batch_dup_cold\t%llu\n", (unsigned long long)g_p5322.dm_miss_batch_dup_cold);
    fprintf(f, "dm_miss_batch_dup_conflict\t%llu\n", (unsigned long long)g_p5322.dm_miss_batch_dup_conflict);

    fprintf(f, "s2b_lru_hits\t%llu\n", (unsigned long long)g_p5322.s2b_lru_hits);
    fprintf(f, "s2b_lru_way1_hits\t%llu\n", (unsigned long long)g_p5322.s2b_lru_way1_hits);
    fprintf(f, "s2b_lru_misses\t%llu\n", (unsigned long long)g_p5322.s2b_lru_misses);
    fprintf(f, "s2b_lru_miss_cold\t%llu\n", (unsigned long long)g_p5322.s2b_lru_miss_cold);
    fprintf(f, "s2b_lru_miss_conflict\t%llu\n", (unsigned long long)g_p5322.s2b_lru_miss_conflict);
    fprintf(f, "s2b_lru_miss_explicit\t%llu\n", (unsigned long long)g_p5322.s2b_lru_miss_explicit);
    fprintf(f, "s2b_lru_miss_dyn\t%llu\n", (unsigned long long)g_p5322.s2b_lru_miss_dyn);
    fprintf(f, "s2b_lru_miss_batch_dup_cold\t%llu\n", (unsigned long long)g_p5322.s2b_lru_miss_batch_dup_cold);
    fprintf(f, "s2b_lru_miss_batch_dup_conflict\t%llu\n", (unsigned long long)g_p5322.s2b_lru_miss_batch_dup_conflict);

    fprintf(f, "s2b_fifo_hits\t%llu\n", (unsigned long long)g_p5322.s2b_fifo_hits);
    fprintf(f, "s2b_fifo_way1_hits\t%llu\n", (unsigned long long)g_p5322.s2b_fifo_way1_hits);
    fprintf(f, "s2b_fifo_misses\t%llu\n", (unsigned long long)g_p5322.s2b_fifo_misses);
    fprintf(f, "s2b_fifo_miss_conflict\t%llu\n", (unsigned long long)g_p5322.s2b_fifo_miss_conflict);
    fprintf(f, "s2b_fifo_miss_batch_dup_conflict\t%llu\n", (unsigned long long)g_p5322.s2b_fifo_miss_batch_dup_conflict);

    fprintf(f, "s2i_lru_hits\t%llu\n", (unsigned long long)g_p5322.s2i_lru_hits);
    fprintf(f, "s2i_lru_misses\t%llu\n", (unsigned long long)g_p5322.s2i_lru_misses);
    fprintf(f, "s2i_lru_miss_cold\t%llu\n", (unsigned long long)g_p5322.s2i_lru_miss_cold);
    fprintf(f, "s2i_lru_miss_conflict\t%llu\n", (unsigned long long)g_p5322.s2i_lru_miss_conflict);
    fprintf(f, "s2i_lru_miss_explicit\t%llu\n", (unsigned long long)g_p5322.s2i_lru_miss_explicit);
    fprintf(f, "s2i_lru_miss_dyn\t%llu\n", (unsigned long long)g_p5322.s2i_lru_miss_dyn);

    fprintf(f, "s2i_fifo_hits\t%llu\n", (unsigned long long)g_p5322.s2i_fifo_hits);
    fprintf(f, "s2i_fifo_misses\t%llu\n", (unsigned long long)g_p5322.s2i_fifo_misses);
    fprintf(f, "s2i_fifo_miss_conflict\t%llu\n", (unsigned long long)s2i_fifo_conflicts);

    fprintf(f, "rep_batch_1back\t%llu\n", (unsigned long long)g_p5322.rep_batch_1back);
    fprintf(f, "rep_batch_4mru\t%llu\n", (unsigned long long)g_p5322.rep_batch_4mru);
    fprintf(f, "rep_batch_8mru\t%llu\n", (unsigned long long)g_p5322.rep_batch_8mru);
    fprintf(f, "rep_batch_whole\t%llu\n", (unsigned long long)g_p5322.rep_batch_whole);
    fprintf(f, "rep_batch_1back_on_dm_miss\t%llu\n", (unsigned long long)g_p5322.rep_batch_1back_on_dm_miss);
    fprintf(f, "rep_batch_4mru_on_dm_miss\t%llu\n", (unsigned long long)g_p5322.rep_batch_4mru_on_dm_miss);
    fprintf(f, "rep_batch_whole_on_dm_miss\t%llu\n", (unsigned long long)g_p5322.rep_batch_whole_on_dm_miss);
    fprintf(f, "rep_tile_1back\t%llu\n", (unsigned long long)g_p5322.rep_tile_1back);
    fprintf(f, "rep_tile_4mru\t%llu\n", (unsigned long long)g_p5322.rep_tile_4mru);
    fprintf(f, "rep_tile_8mru\t%llu\n", (unsigned long long)g_p5322.rep_tile_8mru);

    fprintf(f, "pp_zmm56_calls\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_calls);
    fprintf(f, "pp_zmm56_calls_padded\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_calls_padded);
    fprintf(f, "pp_zmm56_calls_safe\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_calls_safe);
    fprintf(f, "pp_zmm56_calls_paste\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_calls_paste);
    fprintf(f, "pp_zmm56_oob_calls\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_oob_calls);
    fprintf(f, "pp_zmm56_inbounds_calls\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_inbounds_calls);
    fprintf(f, "pp_zmm56_stock_hit_el0\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_stock_hit_el0);
    fprintf(f, "pp_zmm56_stock_hit_el1\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_stock_hit_el1);
    fprintf(f, "pp_zmm56_stock_miss_l2\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_stock_miss_l2);
    fprintf(f, "pp_zmm56_would_hit_1way\t%llu\n", (unsigned long long)g_p5322.pp_zmm56_would_hit_1way);

    fprintf(f, "bloom_t1l_calls\t%llu\n", (unsigned long long)g_p5322.bloom_t1l_calls);
    fprintf(f, "bloom_t1l_hits\t%llu\n", (unsigned long long)g_p5322.bloom_t1l_hits);

    // Top 20 hottest T1L identifiers by lookup count
    uint32_t top_id[20] = { 0 };
    uint32_t top_n = 0u;
    for (uint32_t id = 1u; id <= g_p5322.id_max_seen && id < BUSTER_WF_MAX_IDENTS; id += 1u)
    {
        const uint32_t c = g_p5322.id_t1l_cnt[id];
        if (c == 0u) continue;
        if (top_n < 20u || c > g_p5322.id_t1l_cnt[top_id[top_n - 1u]])
        {
            uint32_t pos = top_n < 20u ? top_n++ : 19u;
            while (pos > 0u && c > g_p5322.id_t1l_cnt[top_id[pos - 1u]])
            {
                top_id[pos] = top_id[pos - 1u];
                pos -= 1u;
            }
            top_id[pos] = id;
        }
    }
    for (uint32_t k = 0u; k < top_n; k += 1u)
    {
        const uint32_t id = top_id[k];
        const uint32_t len = (uint32_t)eng->ident_str_len[id];
        const uint8_t* const ptr = wf_ident_ptr(eng, id);
        fprintf(f, "top_t1l_%02u\t%u\t%u\t%u\t%u\t%.*s\n",
                k, g_p5322.id_t1l_cnt[id], g_p5322.id_t1l_dm_miss[id], g_p5322.id_t1l_2w_miss[id],
                len, (int)len, (const char*)ptr);
    }

    if (f != stderr) fclose(f);
    else fflush(f);
}

#endif
