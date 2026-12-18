#!/usr/bin/env python3
"""Generate disposable instrumented src_a2 for #5241 Part 2 (WfMemberCache / member_l1 census).
IMPORTANT: Probes all 5 simulated caches BEFORE calling wf_member_lookup_l2 so pre-refill cache state
is observed accurately, and verifies sim_dm4096_misses == live_misses_hot + live_misses_fi!"""
import os, shutil, sys

src_root = sys.argv[1]
dst_root = sys.argv[2]
if os.path.exists(dst_root):
    shutil.rmtree(dst_root)
shutil.copytree(src_root, dst_root)

probe_h = r'''#ifndef BUSTER_WF_PROBE_A2_H
#define BUSTER_WF_PROBE_A2_H

#define A2_SEEN_CAP 131072u
#define A2_SEEN_MASK (A2_SEEN_CAP - 1u)

typedef struct {
    uint32_t key;
    uint8_t state; // 1=inserted, 2=looked_up
} A2SeenEnt;

typedef struct {
    uint64_t lookups_hot;
    uint64_t lookups_fi;
    uint64_t live_hits_hot;
    uint64_t live_misses_hot;
    uint64_t live_hits_fi;
    uint64_t live_misses_fi;

    uint64_t miss_lazy_mat;
    uint64_t miss_post_reset_compulsory;
    uint64_t miss_conflict_after_insert;
    uint64_t miss_conflict_after_lookup;
    uint64_t miss_not_found;

    uint64_t put_insert;
    uint64_t put_update;
    uint64_t put_l2;
    uint64_t put_l2_fi;
    uint64_t over_512k_puts;
    uint32_t max_byte_off;

    uint64_t reset_calls;
    uint64_t reset_skipped_empty;
    uint64_t reset_dirty_words_nz;
    uint64_t reset_dirty_bits_cleared;
    uint64_t reset_l2_sparse_sets;
    uint64_t reset_l2_full_clears;

    uint64_t distinct_keys_inserted_sum;
    uint64_t distinct_keys_looked_up_sum;
    uint32_t max_distinct_keys_looked_up;
    uint32_t max_distinct_l1_slots;
    uint32_t cur_distinct_keys_inserted;
    uint32_t cur_distinct_keys_looked_up;
    uint32_t cur_distinct_l1_slots;

    // Simulator hit/miss counts (probed PRE-lookup!)
    uint64_t sim_dm4096_hits;
    uint64_t sim_dm4096_misses;

    uint64_t sim_bij8_dm4096_hits_hot;
    uint64_t sim_bij8_dm4096_misses_hot;
    uint64_t sim_bij8_dm4096_fi_bypass;
    uint64_t sim_bij8_dm4096_over512k_miss;

    uint64_t sim_2w_1024_hits_hot;
    uint64_t sim_2w_1024_misses_hot;
    uint64_t sim_2w_1024_hits_all;
    uint64_t sim_2w_1024_misses_all;

    uint64_t sim_2w_2048_bij8_hits_hot;
    uint64_t sim_2w_2048_bij8_misses_hot;

    uint64_t sim_4w_512_hits_hot;
    uint64_t sim_4w_512_misses_hot;

    uint32_t dm4096[4096];
    uint8_t  slot_used[4096];
    uint32_t bij8_dm4096[4096];
    uint32_t w2_1024_k[1024][2];
    uint8_t  w2_1024_mru[1024];
    uint32_t w2_2048_k[2048][2];
    uint8_t  w2_2048_mru[2048];
    uint32_t w4_512_k[512][4];
    uint32_t w4_512_age[512][4];
    uint32_t lru_tick;

    A2SeenEnt seen[A2_SEEN_CAP];
    bool last_l2_found;
    uint8_t saved_prev_seen;
} WfProbeA2;

static WfProbeA2 g_a2;

static inline uint8_t a2_seen_get(uint32_t fkey) {
    uint32_t idx = (fkey * UINT32_C(0x9e3779b1)) & A2_SEEN_MASK;
    for (uint32_t i = 0u; i < 128u; i += 1u) {
        const uint32_t k = g_a2.seen[idx].key;
        if (k == fkey) return g_a2.seen[idx].state;
        if (k == 0u) return 0u;
        idx = (idx + 1u) & A2_SEEN_MASK;
    }
    return 0u;
}

static inline void a2_seen_set(uint32_t fkey, uint8_t new_state) {
    if (fkey == 0u) return;
    uint32_t idx = (fkey * UINT32_C(0x9e3779b1)) & A2_SEEN_MASK;
    for (uint32_t i = 0u; i < 128u; i += 1u) {
        const uint32_t k = g_a2.seen[idx].key;
        if (k == fkey) {
            if (new_state == 2u && g_a2.seen[idx].state != 2u) {
                g_a2.cur_distinct_keys_looked_up += 1u;
            }
            if (new_state > g_a2.seen[idx].state) {
                g_a2.seen[idx].state = new_state;
            }
            return;
        }
        if (k == 0u) {
            g_a2.seen[idx].key = fkey;
            g_a2.seen[idx].state = new_state;
            if (new_state == 1u) g_a2.cur_distinct_keys_inserted += 1u;
            else if (new_state == 2u) g_a2.cur_distinct_keys_looked_up += 1u;
            return;
        }
        idx = (idx + 1u) & A2_SEEN_MASK;
    }
}

static inline void a2_sim_put_2w_1024(uint32_t h, uint32_t fkey) {
    const uint32_t s = h >> 22;
    if (g_a2.w2_1024_k[s][0] == fkey) { g_a2.w2_1024_mru[s] = 0u; return; }
    if (g_a2.w2_1024_k[s][1] == fkey) { g_a2.w2_1024_mru[s] = 1u; return; }
    uint32_t victim;
    if (g_a2.w2_1024_k[s][0] == 0u) victim = 0u;
    else if (g_a2.w2_1024_k[s][1] == 0u) victim = 1u;
    else victim = 1u - g_a2.w2_1024_mru[s];
    g_a2.w2_1024_k[s][victim] = fkey;
    g_a2.w2_1024_mru[s] = (uint8_t)victim;
}

static inline void a2_sim_put_2w_2048(uint32_t h, uint32_t fkey) {
    const uint32_t s = h >> 21;
    if (g_a2.w2_2048_k[s][0] == fkey) { g_a2.w2_2048_mru[s] = 0u; return; }
    if (g_a2.w2_2048_k[s][1] == fkey) { g_a2.w2_2048_mru[s] = 1u; return; }
    uint32_t victim;
    if (g_a2.w2_2048_k[s][0] == 0u) victim = 0u;
    else if (g_a2.w2_2048_k[s][1] == 0u) victim = 1u;
    else victim = 1u - g_a2.w2_2048_mru[s];
    g_a2.w2_2048_k[s][victim] = fkey;
    g_a2.w2_2048_mru[s] = (uint8_t)victim;
}

static inline void a2_sim_put_4w_512(uint32_t h, uint32_t fkey) {
    const uint32_t s = h >> 23;
    const uint32_t tick = ++g_a2.lru_tick;
    for (uint32_t w = 0u; w < 4u; w += 1u) {
        if (g_a2.w4_512_k[s][w] == fkey) {
            g_a2.w4_512_age[s][w] = tick;
            return;
        }
    }
    uint32_t victim = 0u;
    uint32_t best_age = UINT32_MAX;
    for (uint32_t w = 0u; w < 4u; w += 1u) {
        if (g_a2.w4_512_k[s][w] == 0u) { victim = w; break; }
        if (g_a2.w4_512_age[s][w] < best_age) {
            best_age = g_a2.w4_512_age[s][w];
            victim = w;
        }
    }
    g_a2.w4_512_k[s][victim] = fkey;
    g_a2.w4_512_age[s][victim] = tick;
}

static inline void a2_on_put(uint32_t site, uint32_t h, uint32_t fkey, uint64_t pv) {
    if (site == 0u) g_a2.put_insert += 1u;
    else if (site == 1u) g_a2.put_update += 1u;
    else if (site == 2u) g_a2.put_l2 += 1u;
    else g_a2.put_l2_fi += 1u;

    const uint32_t byte_off = (uint32_t)(pv >> 32);
    if (byte_off > g_a2.max_byte_off) g_a2.max_byte_off = byte_off;
    const bool fits_bij8 = (byte_off < (1u << 19));
    if (!fits_bij8) g_a2.over_512k_puts += 1u;

    const uint32_t slot = h >> 20;
    if (!g_a2.slot_used[slot]) {
        g_a2.slot_used[slot] = 1u;
        g_a2.cur_distinct_l1_slots += 1u;
    }
    g_a2.dm4096[slot] = fkey;
    if (site == 0u || site == 1u) {
        a2_seen_set(fkey, 1u);
    }
    a2_sim_put_2w_1024(h, fkey);
    // Bijective 8B DM, 2-way 8B, and 4-way WfMemberL1Set bypass L1 for fi lookups (site 3).
    if (site != 3u) {
        if (fits_bij8) {
            g_a2.bij8_dm4096[slot] = fkey;
            a2_sim_put_2w_2048(h, fkey);
        }
        a2_sim_put_4w_512(h, fkey);
    }
}

// Called BEFORE calling wf_member_lookup_l2 (so simulated caches are still in pre-refill state!)
static inline void a2_on_lookup_pre(uint32_t fkey, bool is_fi, bool live_hit, uint32_t live_byte_off) {
    const uint32_t h = fkey * UINT32_C(0x9e3779b1);
    const uint32_t slot = h >> 20;
    g_a2.saved_prev_seen = a2_seen_get(fkey);

    if (is_fi) {
        g_a2.lookups_fi += 1u;
        if (live_hit) g_a2.live_hits_fi += 1u;
        else g_a2.live_misses_fi += 1u;
    } else {
        g_a2.lookups_hot += 1u;
        if (live_hit) g_a2.live_hits_hot += 1u;
        else g_a2.live_misses_hot += 1u;
    }

    // Sim 0: exact stock DM 4096 (sanity check: MUST match live_hits/misses!)
    if (g_a2.dm4096[slot] == fkey) g_a2.sim_dm4096_hits += 1u;
    else g_a2.sim_dm4096_misses += 1u;

    // Sim 2: 2-way 1024x2 (16B, 32 KiB)
    {
        const uint32_t s = h >> 22;
        bool hit = false;
        if (g_a2.w2_1024_k[s][0] == fkey) { g_a2.w2_1024_mru[s] = 0u; hit = true; }
        else if (g_a2.w2_1024_k[s][1] == fkey) { g_a2.w2_1024_mru[s] = 1u; hit = true; }
        if (hit) {
            g_a2.sim_2w_1024_hits_all += 1u;
            if (!is_fi) g_a2.sim_2w_1024_hits_hot += 1u;
        } else {
            g_a2.sim_2w_1024_misses_all += 1u;
            if (!is_fi) g_a2.sim_2w_1024_misses_hot += 1u;
            if (live_hit) {
                a2_sim_put_2w_1024(h, fkey);
            }
        }
    }

    // Hot-only designs
    if (is_fi) {
        g_a2.sim_bij8_dm4096_fi_bypass += 1u;
    } else {
        const bool fits_bij8 = !live_hit || (live_byte_off < (1u << 19));
        // Sim 1: Bijective 8B DM 4096 (32 KiB)
        if (g_a2.bij8_dm4096[slot] == fkey) {
            g_a2.sim_bij8_dm4096_hits_hot += 1u;
        } else {
            g_a2.sim_bij8_dm4096_misses_hot += 1u;
            if (live_hit) {
                if (!fits_bij8) g_a2.sim_bij8_dm4096_over512k_miss += 1u;
                else g_a2.bij8_dm4096[slot] = fkey;
            }
        }
        // Sim 3: 2-way 2048x2 bijective 8B (32 KiB)
        {
            const uint32_t s = h >> 21;
            bool hit = false;
            if (g_a2.w2_2048_k[s][0] == fkey) { g_a2.w2_2048_mru[s] = 0u; hit = true; }
            else if (g_a2.w2_2048_k[s][1] == fkey) { g_a2.w2_2048_mru[s] = 1u; hit = true; }
            if (hit) g_a2.sim_2w_2048_bij8_hits_hot += 1u;
            else {
                g_a2.sim_2w_2048_bij8_misses_hot += 1u;
                if (live_hit && fits_bij8) a2_sim_put_2w_2048(h, fkey);
            }
        }
        // Sim 4: 4-way 512x4 (32 KiB, WfMemberL1Set)
        {
            const uint32_t s = h >> 23;
            bool hit = false;
            const uint32_t tick = ++g_a2.lru_tick;
            for (uint32_t w = 0u; w < 4u; w += 1u) {
                if (g_a2.w4_512_k[s][w] == fkey) {
                    g_a2.w4_512_age[s][w] = tick;
                    hit = true;
                    break;
                }
            }
            if (hit) g_a2.sim_4w_512_hits_hot += 1u;
            else {
                g_a2.sim_4w_512_misses_hot += 1u;
                if (live_hit) a2_sim_put_4w_512(h, fkey);
            }
        }
    }
    if (live_hit) {
        a2_seen_set(fkey, 2u);
    }
}

// Called AFTER wf_member_lookup_l2 returns on a live miss
static inline void a2_on_lookup_miss_post(uint32_t fkey, bool is_fi, bool has_lazy, bool found_l2, uint32_t byte_off_res) {
    if (!is_fi && found_l2 && byte_off_res >= (1u << 19)) {
        g_a2.sim_bij8_dm4096_over512k_miss += 1u;
    }
    if (has_lazy) {
        g_a2.miss_lazy_mat += 1u;
    } else if (!found_l2) {
        g_a2.miss_not_found += 1u;
    } else if (g_a2.saved_prev_seen == 0u) {
        g_a2.miss_post_reset_compulsory += 1u;
    } else if (g_a2.saved_prev_seen == 1u) {
        g_a2.miss_conflict_after_insert += 1u;
    } else {
        g_a2.miss_conflict_after_lookup += 1u;
    }
    if (found_l2) {
        a2_seen_set(fkey, 2u);
    }
}

static inline void a2_flush_tu_hwm(void) {
    g_a2.distinct_keys_inserted_sum += g_a2.cur_distinct_keys_inserted;
    g_a2.distinct_keys_looked_up_sum += g_a2.cur_distinct_keys_looked_up;
    if (g_a2.cur_distinct_keys_looked_up > g_a2.max_distinct_keys_looked_up)
        g_a2.max_distinct_keys_looked_up = g_a2.cur_distinct_keys_looked_up;
    if (g_a2.cur_distinct_l1_slots > g_a2.max_distinct_l1_slots)
        g_a2.max_distinct_l1_slots = g_a2.cur_distinct_l1_slots;
}

static inline void a2_on_reset(bool cleared, uint64_t nz_words, uint64_t bits_cleared, uint32_t memb_dirty_cnt) {
    g_a2.reset_calls += 1u;
    a2_flush_tu_hwm();
    if (!cleared) {
        g_a2.reset_skipped_empty += 1u;
    } else {
        g_a2.reset_dirty_words_nz += nz_words;
        g_a2.reset_dirty_bits_cleared += bits_cleared;
        if (memb_dirty_cnt <= 2048u) g_a2.reset_l2_sparse_sets += memb_dirty_cnt;
        else g_a2.reset_l2_full_clears += 1u;
        memset(g_a2.dm4096, 0, sizeof(g_a2.dm4096));
        memset(g_a2.slot_used, 0, sizeof(g_a2.slot_used));
        memset(g_a2.bij8_dm4096, 0, sizeof(g_a2.bij8_dm4096));
        memset(g_a2.w2_1024_k, 0, sizeof(g_a2.w2_1024_k));
        memset(g_a2.w2_1024_mru, 0, sizeof(g_a2.w2_1024_mru));
        memset(g_a2.w2_2048_k, 0, sizeof(g_a2.w2_2048_k));
        memset(g_a2.w2_2048_mru, 0, sizeof(g_a2.w2_2048_mru));
        memset(g_a2.w4_512_k, 0, sizeof(g_a2.w4_512_k));
        memset(g_a2.w4_512_age, 0, sizeof(g_a2.w4_512_age));
        memset(g_a2.seen, 0, sizeof(g_a2.seen));
        g_a2.cur_distinct_keys_inserted = 0u;
        g_a2.cur_distinct_keys_looked_up = 0u;
        g_a2.cur_distinct_l1_slots = 0u;
    }
}

static inline void a2_print_report(void) {
    a2_flush_tu_hwm();
    wf_libc_need();
    fprintf(stderr,
        "A2_PROBE"
        " lookups_hot=%llu lookups_fi=%llu"
        " live_hits_hot=%llu live_misses_hot=%llu"
        " live_hits_fi=%llu live_misses_fi=%llu"
        " sim_dm4096_hits=%llu sim_dm4096_misses=%llu"
        " miss_lazy_mat=%llu miss_post_reset_compulsory=%llu"
        " miss_conflict_after_insert=%llu miss_conflict_after_lookup=%llu miss_not_found=%llu"
        " put_insert=%llu put_update=%llu put_l2=%llu put_l2_fi=%llu"
        " over_512k_puts=%llu max_byte_off=%u"
        " sim_bij8_dm4096_hits_hot=%llu sim_bij8_dm4096_misses_hot=%llu sim_bij8_dm4096_fi_bypass=%llu sim_bij8_dm4096_over512k_miss=%llu"
        " sim_2w_1024_hits_hot=%llu sim_2w_1024_misses_hot=%llu sim_2w_1024_hits_all=%llu sim_2w_1024_misses_all=%llu"
        " sim_2w_2048_bij8_hits_hot=%llu sim_2w_2048_bij8_misses_hot=%llu"
        " sim_4w_512_hits_hot=%llu sim_4w_512_misses_hot=%llu"
        " distinct_ins_sum=%llu distinct_lu_sum=%llu max_distinct_lu=%u max_distinct_slots=%u"
        " reset_calls=%llu reset_skipped=%llu reset_dirty_words_nz=%llu reset_dirty_bits=%llu"
        " reset_l2_sparse_sets=%llu reset_l2_full_clears=%llu\n",
        (unsigned long long)g_a2.lookups_hot, (unsigned long long)g_a2.lookups_fi,
        (unsigned long long)g_a2.live_hits_hot, (unsigned long long)g_a2.live_misses_hot,
        (unsigned long long)g_a2.live_hits_fi, (unsigned long long)g_a2.live_misses_fi,
        (unsigned long long)g_a2.sim_dm4096_hits, (unsigned long long)g_a2.sim_dm4096_misses,
        (unsigned long long)g_a2.miss_lazy_mat, (unsigned long long)g_a2.miss_post_reset_compulsory,
        (unsigned long long)g_a2.miss_conflict_after_insert, (unsigned long long)g_a2.miss_conflict_after_lookup, (unsigned long long)g_a2.miss_not_found,
        (unsigned long long)g_a2.put_insert, (unsigned long long)g_a2.put_update, (unsigned long long)g_a2.put_l2, (unsigned long long)g_a2.put_l2_fi,
        (unsigned long long)g_a2.over_512k_puts, g_a2.max_byte_off,
        (unsigned long long)g_a2.sim_bij8_dm4096_hits_hot, (unsigned long long)g_a2.sim_bij8_dm4096_misses_hot,
        (unsigned long long)g_a2.sim_bij8_dm4096_fi_bypass, (unsigned long long)g_a2.sim_bij8_dm4096_over512k_miss,
        (unsigned long long)g_a2.sim_2w_1024_hits_hot, (unsigned long long)g_a2.sim_2w_1024_misses_hot,
        (unsigned long long)g_a2.sim_2w_1024_hits_all, (unsigned long long)g_a2.sim_2w_1024_misses_all,
        (unsigned long long)g_a2.sim_2w_2048_bij8_hits_hot, (unsigned long long)g_a2.sim_2w_2048_bij8_misses_hot,
        (unsigned long long)g_a2.sim_4w_512_hits_hot, (unsigned long long)g_a2.sim_4w_512_misses_hot,
        (unsigned long long)g_a2.distinct_keys_inserted_sum, (unsigned long long)g_a2.distinct_keys_looked_up_sum,
        g_a2.max_distinct_keys_looked_up, g_a2.max_distinct_l1_slots,
        (unsigned long long)g_a2.reset_calls, (unsigned long long)g_a2.reset_skipped_empty,
        (unsigned long long)g_a2.reset_dirty_words_nz, (unsigned long long)g_a2.reset_dirty_bits_cleared,
        (unsigned long long)g_a2.reset_l2_sparse_sets, (unsigned long long)g_a2.reset_l2_full_clears);
}

#endif
'''
open(os.path.join(dst_root, "src/buster/compiler/wf_probe_a2.h"), "w").write(probe_h)

# Patch c_wavefront_lower.c
low_p = os.path.join(dst_root, "src/buster/compiler/c_wavefront_lower.c")
s = open(low_p).read()

old_put = """static inline __attribute__((always_inline)) void wf_member_l1_put(
    WfEngine* eng, uint32_t h, uint32_t fkey, WfVal pv, uint32_t fi)
{
    const uint32_t l1_idx = h >> (32u - BUSTER_WF_MEMB_L1_SHIFT);
    WfMemberCache* const l1 = eng->member_l1 + l1_idx;
    l1->full_key = fkey;
    l1->field_idx = fi;
    l1->packed_val = pv;
    eng->member_l1_dirty[l1_idx >> 6] |= UINT64_C(1) << (l1_idx & 63u);
}"""

new_put = """#include "wf_probe_a2.h"

static inline __attribute__((always_inline)) void wf_member_l1_put_site(
    WfEngine* eng, uint32_t h, uint32_t fkey, WfVal pv, uint32_t fi, uint32_t site)
{
    a2_on_put(site, h, fkey, pv);
    const uint32_t l1_idx = h >> (32u - BUSTER_WF_MEMB_L1_SHIFT);
    WfMemberCache* const l1 = eng->member_l1 + l1_idx;
    l1->full_key = fkey;
    l1->field_idx = fi;
    l1->packed_val = pv;
    eng->member_l1_dirty[l1_idx >> 6] |= UINT64_C(1) << (l1_idx & 63u);
}"""
assert old_put in s
s = s.replace(old_put, new_put, 1)

repls = [
    ("    wf_member_l1_put(eng, h, fkey, pv, fi);\n\n    uint32_t idx = h >> (32u - BUSTER_WF_MEMB_SHIFT);",
     "    wf_member_l1_put_site(eng, h, fkey, pv, fi, 0u);\n\n    uint32_t idx = h >> (32u - BUSTER_WF_MEMB_SHIFT);"),
    ("                wf_member_l1_put(eng, h, fkey, pv, fi);\n                done = true;",
     "                wf_member_l1_put_site(eng, h, fkey, pv, fi, 1u);\n                done = true;"),
    ("                wf_member_l1_put(eng, h, fkey, pv, 0u);\n                done = true;",
     "                wf_member_l1_put_site(eng, h, fkey, pv, 0u, 1u);\n                done = true;"),
    ("    if (!done)\n    {\n        wf_member_l1_put(eng, h, fkey, pv, fi);\n    }",
     "    if (!done)\n    {\n        wf_member_l1_put_site(eng, h, fkey, pv, fi, 1u);\n    }"),
    ("            wf_member_l1_put(eng, h, fkey, pv, set->field_idx[w]);",
     "            wf_member_l1_put_site(eng, h, fkey, pv, set->field_idx[w], 2u);"),
    ("            wf_member_l1_put(eng, h, fkey, pv, fi);\n            *out_fi = fi;",
     "            wf_member_l1_put_site(eng, h, fkey, pv, fi, 3u);\n            *out_fi = fi;"),
]
for a, b in repls:
    assert a in s
    s = s.replace(a, b, 1)

old_l2 = """static WfVal wf_member_lookup_l2(WfEngine* eng, uint32_t fkey)
{
    WfVal result;
    bool done = false;
    wf_ensure_struct_parsed(eng, fkey >> 19);"""
new_l2 = """static WfVal wf_member_lookup_l2(WfEngine* eng, uint32_t fkey)
{
    WfVal result;
    bool done = false;
    g_a2.last_l2_found = false;
    wf_ensure_struct_parsed(eng, fkey >> 19);"""
assert old_l2 in s
s = s.replace(old_l2, new_l2, 1)

old_l2_end = """    if (!done)
    {
        result = wf_val_pack(0u, BUSTER_WF_VAL_LVAL, wf_ty_scalar(2u, false), 0);
    }
    return result;
}"""
new_l2_end = """    g_a2.last_l2_found = done;
    if (!done)
    {
        result = wf_val_pack(0u, BUSTER_WF_VAL_LVAL, wf_ty_scalar(2u, false), 0);
    }
    return result;
}"""
assert old_l2_end in s
s = s.replace(old_l2_end, new_l2_end, 1)

old_l2_fi = """static WfVal wf_member_lookup_l2_fi(WfEngine* eng, uint32_t fkey, uint32_t* out_fi)
{
    WfVal result;
    bool done = false;
    wf_ensure_struct_parsed(eng, fkey >> 19);"""
new_l2_fi = """static WfVal wf_member_lookup_l2_fi(WfEngine* eng, uint32_t fkey, uint32_t* out_fi)
{
    WfVal result;
    bool done = false;
    g_a2.last_l2_found = false;
    wf_ensure_struct_parsed(eng, fkey >> 19);"""
assert old_l2_fi in s
s = s.replace(old_l2_fi, new_l2_fi, 1)

old_l2_fi_end = """    if (!done)
    {
        *out_fi = 0u;
        result = wf_val_pack(0u, BUSTER_WF_VAL_LVAL, wf_ty_scalar(2u, false), 0);
    }
    return result;
}"""
new_l2_fi_end = """    g_a2.last_l2_found = done;
    if (!done)
    {
        *out_fi = 0u;
        result = wf_val_pack(0u, BUSTER_WF_VAL_LVAL, wf_ty_scalar(2u, false), 0);
    }
    return result;
}"""
assert old_l2_fi_end in s
s = s.replace(old_l2_fi_end, new_l2_fi_end, 1)

old_lu = """static inline __attribute__((always_inline)) WfVal wf_member_lookup(WfEngine* eng, uint32_t struct_id, uint32_t field_id)
{
    WfVal result;
    const uint32_t fkey = ((struct_id & 0x1fffu) << 19) | (field_id & 0x7ffffu);
    const WfMemberCache* const c = eng->member_l1 + ((fkey * UINT32_C(0x9e3779b1)) >> (32u - BUSTER_WF_MEMB_L1_SHIFT));
    if (__builtin_expect(c->full_key == fkey, 1))
    {
        result = c->packed_val;
    }
    else
    {
        result = wf_member_lookup_l2(eng, fkey);
    }
    return result;
}

static inline __attribute__((always_inline)) WfVal wf_member_lookup_fi(
    WfEngine* eng, uint32_t struct_id, uint32_t field_id, uint32_t* out_fi)
{
    WfVal result;
    const uint32_t fkey = ((struct_id & 0x1fffu) << 19) | (field_id & 0x7ffffu);
    const WfMemberCache* const c = eng->member_l1 + ((fkey * UINT32_C(0x9e3779b1)) >> (32u - BUSTER_WF_MEMB_L1_SHIFT));
    if (__builtin_expect(c->full_key == fkey, 1))
    {
        *out_fi = c->field_idx;
        result = c->packed_val;
    }
    else
    {
        result = wf_member_lookup_l2_fi(eng, fkey, out_fi);
    }
    return result;
}"""

new_lu = """static inline __attribute__((always_inline)) WfVal wf_member_lookup(WfEngine* eng, uint32_t struct_id, uint32_t field_id)
{
    WfVal result;
    const uint32_t fkey = ((struct_id & 0x1fffu) << 19) | (field_id & 0x7ffffu);
    const WfMemberCache* const c = eng->member_l1 + ((fkey * UINT32_C(0x9e3779b1)) >> (32u - BUSTER_WF_MEMB_L1_SHIFT));
    const uint32_t sid = fkey >> 19;
    const bool has_lazy = (sid != 0u && sid <= eng->struct_count && eng->structs[sid].has_lazy);
    if (__builtin_expect(c->full_key == fkey, 1))
    {
        result = c->packed_val;
        a2_on_lookup_pre(fkey, false, true, (uint32_t)(result >> 32));
    }
    else
    {
        a2_on_lookup_pre(fkey, false, false, 0u);
        result = wf_member_lookup_l2(eng, fkey);
        a2_on_lookup_miss_post(fkey, false, has_lazy, g_a2.last_l2_found, (uint32_t)(result >> 32));
    }
    return result;
}

static inline __attribute__((always_inline)) WfVal wf_member_lookup_fi(
    WfEngine* eng, uint32_t struct_id, uint32_t field_id, uint32_t* out_fi)
{
    WfVal result;
    const uint32_t fkey = ((struct_id & 0x1fffu) << 19) | (field_id & 0x7ffffu);
    const WfMemberCache* const c = eng->member_l1 + ((fkey * UINT32_C(0x9e3779b1)) >> (32u - BUSTER_WF_MEMB_L1_SHIFT));
    const uint32_t sid = fkey >> 19;
    const bool has_lazy = (sid != 0u && sid <= eng->struct_count && eng->structs[sid].has_lazy);
    if (__builtin_expect(c->full_key == fkey, 1))
    {
        *out_fi = c->field_idx;
        result = c->packed_val;
        a2_on_lookup_pre(fkey, true, true, (uint32_t)(result >> 32));
    }
    else
    {
        a2_on_lookup_pre(fkey, true, false, 0u);
        result = wf_member_lookup_l2_fi(eng, fkey, out_fi);
        a2_on_lookup_miss_post(fkey, true, has_lazy, g_a2.last_l2_found, (uint32_t)(result >> 32));
    }
    return result;
}"""
assert old_lu in s
s = s.replace(old_lu, new_lu, 1)
open(low_p, "w").write(s)

# Patch c_wavefront.c reset loop
wf_p = os.path.join(dst_root, "src/buster/compiler/c_wavefront.c")
sw = open(wf_p).read()
old_rst = """    if (eng->struct_field_count != 0u || eng->memb_dirty_count != 0u)
    {
        WfMemberCache* const ml1 = eng->member_l1;
        uint64_t* const md = eng->member_l1_dirty;
        const __m512i vz = _mm512_setzero_si512();
        for (uint32_t w = 0u; w < (BUSTER_WF_MEMB_L1_SIZE / 64u); w += 8u)
        {
            const __m512i vw = _mm512_loadu_si512((const void*)(md + w));
            uint32_t nz = (uint32_t)_mm512_test_epi64_mask(vw, vw);
            if (__builtin_expect(nz != 0u, 0))
            {
                uint64_t tmp[8] __attribute__((aligned(64)));
                _mm512_store_si512((void*)tmp, vw);
                _mm512_storeu_si512((void*)(md + w), vz);
                while (nz != 0u)
                {
                    const uint32_t j = (uint32_t)__builtin_ctz(nz);
                    nz &= nz - 1u;
                    uint64_t bits = tmp[j];
                    const uint32_t base = (w + j) << 6;
                    while (bits != 0u)
                    {
                        ml1[base + (uint32_t)__builtin_ctzll(bits)].full_key = 0u;
                        bits &= bits - 1u;
                    }
                }
            }
        }
        if (eng->memb_dirty_count <= 2048u)
        {
            WfMemberSet* const ms = eng->members;
            const uint32_t nm = eng->memb_dirty_count;
            for (uint32_t i = 0u; i < nm; i += 1u)
            {
                memset(ms + eng->memb_dirty_sets[i], 0, sizeof(WfMemberSet));
            }
        }
        else
        {
            memset(eng->members, 0, (size_t)BUSTER_WF_MEMB_SETS * sizeof(WfMemberSet));
        }
        eng->memb_dirty_count = 0u;
    }"""

new_rst = """    if (eng->struct_field_count != 0u || eng->memb_dirty_count != 0u)
    {
        uint64_t a2_nz_w = 0u, a2_bits = 0u;
        WfMemberCache* const ml1 = eng->member_l1;
        uint64_t* const md = eng->member_l1_dirty;
        const __m512i vz = _mm512_setzero_si512();
        for (uint32_t w = 0u; w < (BUSTER_WF_MEMB_L1_SIZE / 64u); w += 8u)
        {
            const __m512i vw = _mm512_loadu_si512((const void*)(md + w));
            uint32_t nz = (uint32_t)_mm512_test_epi64_mask(vw, vw);
            if (__builtin_expect(nz != 0u, 0))
            {
                uint64_t tmp[8] __attribute__((aligned(64)));
                _mm512_store_si512((void*)tmp, vw);
                _mm512_storeu_si512((void*)(md + w), vz);
                while (nz != 0u)
                {
                    const uint32_t j = (uint32_t)__builtin_ctz(nz);
                    nz &= nz - 1u;
                    uint64_t bits = tmp[j];
                    a2_nz_w += 1u;
                    a2_bits += (uint64_t)__builtin_popcountll(bits);
                    const uint32_t base = (w + j) << 6;
                    while (bits != 0u)
                    {
                        ml1[base + (uint32_t)__builtin_ctzll(bits)].full_key = 0u;
                        bits &= bits - 1u;
                    }
                }
            }
        }
        a2_on_reset(true, a2_nz_w, a2_bits, eng->memb_dirty_count);
        if (eng->memb_dirty_count <= 2048u)
        {
            WfMemberSet* const ms = eng->members;
            const uint32_t nm = eng->memb_dirty_count;
            for (uint32_t i = 0u; i < nm; i += 1u)
            {
                memset(ms + eng->memb_dirty_sets[i], 0, sizeof(WfMemberSet));
            }
        }
        else
        {
            memset(eng->members, 0, (size_t)BUSTER_WF_MEMB_SETS * sizeof(WfMemberSet));
        }
        eng->memb_dirty_count = 0u;
    }
    else
    {
        a2_on_reset(false, 0u, 0u, 0u);
    }"""
assert old_rst in sw
sw = sw.replace(old_rst, new_rst, 1)
open(wf_p, "w").write(sw)

cc_p = os.path.join(dst_root, "tools/wavefront/wf_cc.c")
scc = open(cc_p).read()
scc = scc.replace("                    _exit(0);\n", "                    a2_print_report();\n                    _exit(0);\n", 1)
open(cc_p, "w").write(scc)
print("src_a2 (pre-refill fixed) generated OK")
