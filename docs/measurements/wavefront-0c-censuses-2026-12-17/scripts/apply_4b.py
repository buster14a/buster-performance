#!/usr/bin/env python3
"""
Apply disposable Sub-Census 4B (#5215 + #5220) 2x2 T1M runtime control patch to a repo copy.
Zero production changes; supports:
  - --t1m-unity-shift <15|16> (4 MiB vs 2 MiB unity T1M, saving one 2 MiB huge page)
  - --t1m-dedup <0|1> (OFF vs ON within-block 24-group 3-VPCONFLICTD double-buffered leader dedup,
                       preserving 100% exact miss and promotion order)
  - --unity (in wf_driver.c --perf-stages so unity corpora actually use BUSTER_WF_INIT_UNITY!)
  - Pass 4 in wf_driver.c --perf-stages: Zen 5 L2D access, L2D miss, SWPF L1D hit, SWPF MAB match
  - Optional -DBUSTER_WF_4B_STATS build for exact accounting (growth, initial misses, home evictions,
    repeat hits/misses, bucket false collisions, hot_slab size/used) with zero overhead in timed builds.
"""
import os, sys

repo = sys.argv[1]

def patch_file(rel, replacements):
    path = os.path.join(repo, rel)
    with open(path, "r") as f:
        text = f.read()
    for old, new in replacements:
        if old not in text:
            raise RuntimeError(f"Anchor not found in {rel}:\n{old[:200]}")
        if text.count(old) != 1:
            raise RuntimeError(f"Anchor matched {text.count(old)} times in {rel}:\n{old[:200]}")
        text = text.replace(old, new, 1)
    with open(path, "w") as f:
        f.write(text)
    print(f"patched {rel}")

# 1. c_wavefront_base.h: runtime toggles + optional stats counters
BASE_ANCHOR = "#define BUSTER_WF_T1_GROW_PCT 70u\n"
BASE_NEW = """#define BUSTER_WF_T1_GROW_PCT 70u

// Disposable Sub-Census 4B (#5215 + #5220) runtime toggles (zero WfEngine layout change):
static uint32_t g_wf_4b_t1_unity_shift = 0u;
static uint32_t g_wf_4b_t1_dedup = 0u;
#ifdef BUSTER_WF_4B_STATS
static uint64_t g_wf_4b_t1_lookups = 0u;
static uint64_t g_wf_4b_t1_groups = 0u;
static uint64_t g_wf_4b_t1_leaders = 0u;
static uint64_t g_wf_4b_t1_rep_hits = 0u;
static uint64_t g_wf_4b_t1_rep_misses = 0u;
static uint64_t g_wf_4b_t1_bucket_false_col = 0u;
static uint64_t g_wf_4b_t1_init_misses = 0u;
static uint64_t g_wf_4b_t1_grows = 0u;
static uint64_t g_wf_4b_t1_home_evictions = 0u;
static uint64_t g_wf_4b_t1_inserts = 0u;
static uint64_t g_wf_4b_t1_overflow_inserts = 0u;
static uint64_t g_wf_4b_t1_dyn_line_misses = 0u;
static uint64_t g_wf_4b_t1_probe_steps = 0u;
static uint64_t g_wf_4b_hot_slab_bytes = 0u;
static uint64_t g_wf_4b_hot_slab_used = 0u;
static uint32_t g_wf_4b_init_shift = 0u;
static uint32_t g_wf_4b_is_unity = 0u;
#endif
"""
patch_file("src/buster/compiler/c_wavefront_base.h", [(BASE_ANCHOR, BASE_NEW)])

# 2. c_wavefront.c: runtime unity T1M shift selection + stats capture
CW_OLD_1 = """    const uint32_t t1_shift = is_small ? 9u : (is_medium ? 11u : (is_unity ? BUSTER_WF_T1_UNITY_SHIFT : BUSTER_WF_T1_DEFAULT_SHIFT));"""
CW_NEW_1 = """    const uint32_t unity_t1_shift = (g_wf_4b_t1_unity_shift != 0u) ? g_wf_4b_t1_unity_shift : BUSTER_WF_T1_UNITY_SHIFT;
    const uint32_t t1_shift = is_small ? 9u : (is_medium ? 11u : (is_unity ? unity_t1_shift : BUSTER_WF_T1_DEFAULT_SHIFT));"""

CW_OLD_2 = """        eng->t1_long = (WfT1LongEntry*)wf_slab_alloc(is_unity ? hs : med_ws, t1l_bytes, 64u);"""
CW_NEW_2 = """        eng->t1_long = (WfT1LongEntry*)wf_slab_alloc(is_unity ? hs : med_ws, t1l_bytes, 64u);
#ifdef BUSTER_WF_4B_STATS
        g_wf_4b_hot_slab_bytes = hot_slab_bytes;
        g_wf_4b_hot_slab_used = hs->used;
        g_wf_4b_init_shift = t1_shift;
        g_wf_4b_is_unity = is_unity ? 1u : 0u;
#endif"""
patch_file("src/buster/compiler/c_wavefront.c", [(CW_OLD_1, CW_NEW_1), (CW_OLD_2, CW_NEW_2)])

# 3. c_wavefront_intern.c: stats hooks (under #ifdef BUSTER_WF_4B_STATS) + double-buffered 3-VPCONFLICTD dedup
INT_GROW_OLD = """static void wf_t1_grow_cold(WfEngine* eng)
{
    const uint32_t old_shift = eng->t1_shift;"""
INT_GROW_NEW = """static void wf_t1_grow_cold(WfEngine* eng)
{
#ifdef BUSTER_WF_4B_STATS
    g_wf_4b_t1_grows += 1u;
#endif
    const uint32_t old_shift = eng->t1_shift;"""

INT_MISS_OLD = """        for (uint32_t probe = 0u; probe <= mask; probe += 1u)
        {
            WfT1Set* const st = sets + sidx;
            const __m512i vset = _mm512_load_si512((const void*)st);
            const uint32_t m = (uint32_t)_mm512_test_epi64_mask(_mm512_xor_si512(vset, vk2), vmask24_gen15);
            const uint32_t m0 = m & 0x0fu;
            const uint32_t m1 = m >> 4;
            if (__builtin_expect(((m0 - 1u) >= 7u) || ((m1 - 1u) >= 7u), 1))
            {
                if ((m0 & 8u) != 0u) empty_slot = &st->w[0];
                else if (m0 == 0u) hit = &st->w[0];
                else if ((m1 & 8u) != 0u) empty_slot = &st->w[1];
                else hit = &st->w[1];
                break;
            }
            sidx = (sidx + 1u) & mask;
        }
        if (hit != NULL)
        {
            datas[idx] = hit->data;
            kinds[idx] = hit->kind;
            if (__builtin_expect((hit->gen & 0x8000u) != 0u, 0))
            {
                wf_tile_record_dyn_line_cold(eng, seg_base + idx, src_off);
            }
            else if (__builtin_expect(sidx != home_sidx, 1))
            {
                WfT1Set* const home_st = sets + home_sidx;
                const __m256i v_hit = _mm256_load_si256((const __m256i*)hit);
                const __m256i v_w0 = _mm256_load_si256((const __m256i*)&home_st->w[0]);
                const __m256i v_w1 = _mm256_load_si256((const __m256i*)&home_st->w[1]);
                _mm256_store_si256((__m256i*)&home_st->w[0], v_hit);
                _mm256_store_si256((__m256i*)&home_st->w[1], v_w0);
                _mm256_store_si256((__m256i*)hit, v_w1);
            }
            break;
        }"""

INT_MISS_NEW = """        for (uint32_t probe = 0u; probe <= mask; probe += 1u)
        {
            WfT1Set* const st = sets + sidx;
            const __m512i vset = _mm512_load_si512((const void*)st);
            const uint32_t m = (uint32_t)_mm512_test_epi64_mask(_mm512_xor_si512(vset, vk2), vmask24_gen15);
            const uint32_t m0 = m & 0x0fu;
            const uint32_t m1 = m >> 4;
            if (__builtin_expect(((m0 - 1u) >= 7u) || ((m1 - 1u) >= 7u), 1))
            {
                if ((m0 & 8u) != 0u) empty_slot = &st->w[0];
                else if (m0 == 0u) hit = &st->w[0];
                else if ((m1 & 8u) != 0u) empty_slot = &st->w[1];
                else hit = &st->w[1];
#ifdef BUSTER_WF_4B_STATS
                g_wf_4b_t1_probe_steps += probe;
#endif
                break;
            }
            sidx = (sidx + 1u) & mask;
        }
        if (hit != NULL)
        {
            datas[idx] = hit->data;
            kinds[idx] = hit->kind;
            if (__builtin_expect((hit->gen & 0x8000u) != 0u, 0))
            {
#ifdef BUSTER_WF_4B_STATS
                g_wf_4b_t1_dyn_line_misses += 1u;
#endif
                wf_tile_record_dyn_line_cold(eng, seg_base + idx, src_off);
            }
            else if (__builtin_expect(sidx != home_sidx, 1))
            {
#ifdef BUSTER_WF_4B_STATS
                g_wf_4b_t1_home_evictions += 1u;
#endif
                WfT1Set* const home_st = sets + home_sidx;
                const __m256i v_hit = _mm256_load_si256((const __m256i*)hit);
                const __m256i v_w0 = _mm256_load_si256((const __m256i*)&home_st->w[0]);
                const __m256i v_w1 = _mm256_load_si256((const __m256i*)&home_st->w[1]);
                _mm256_store_si256((__m256i*)&home_st->w[0], v_hit);
                _mm256_store_si256((__m256i*)&home_st->w[1], v_w0);
                _mm256_store_si256((__m256i*)hit, v_w1);
            }
            break;
        }"""

INT_INS_OLD = """        eng->t1_used += 1u;
        datas[idx] = id;"""
INT_INS_NEW = """        eng->t1_used += 1u;
#ifdef BUSTER_WF_4B_STATS
        g_wf_4b_t1_inserts += 1u;
        if (sidx != home_sidx) g_wf_4b_t1_overflow_inserts += 1u;
#endif
        datas[idx] = id;"""

INT_RES_OLD = """    mctx->total_misses += (uint32_t)__builtin_popcount(miss_mask);"""
INT_RES_NEW = """    const uint32_t nm_pop = (uint32_t)__builtin_popcount(miss_mask);
    mctx->total_misses += nm_pop;
#ifdef BUSTER_WF_4B_STATS
    g_wf_4b_t1_init_misses += nm_pop;
#endif"""

DEDUP_FUNC = """
// Sub-Census 4B (#5220): within-block 24-entry 3-VPCONFLICTD double-buffered leader dedup.
// Zero STLI (keeps 6 x 128-bit bucket offset vectors in registers into 3 x VPCONFLICTD),
// exact 32-byte key verification via vpcmpeqq, leader-only prefetches pipelined 1 group ahead,
// and 100% exact miss_mask & promotion order identical to stock wf_intern_batch_t1_2w.
typedef struct WfT1DedupGrp WfT1DedupGrp;
struct WfT1DedupGrp
{
    __m256i b_vk[BUSTER_WF_T1_MINI];
    uint32_t b_boff[BUSTER_WF_T1_MINI];
    uint32_t b_off[BUSTER_WF_T1_MINI];
    uint8_t rep_lead[BUSTER_WF_T1_MINI];
    uint32_t base;
    uint32_t n;
    uint32_t lead_mask;
    uint32_t rep_mask;
} __attribute__((aligned(64)));

static inline __attribute__((always_inline)) void wf_t1_dedup_prep_grp(
    WfT1DedupGrp* restrict g, const uint8_t* restrict src, const uint8_t* restrict lens,
    const uint32_t* restrict datas, const uint16_t* restrict idxs, uint32_t base, uint32_t n,
    __m256i vgen, __m512i vgen512, __m512i vseed512, __m512i vidx048c, __m128i vmask128,
    uint32_t t1_mask, const uint8_t* restrict t1_bytes)
{
    g->base = base;
    g->n = n;
    const uint16_t* const restrict ic = idxs + base;
    __m128i vb[6];
    // Distinct odd sentinels (never equal to any valid 64-byte-aligned b_boff or each other).
    vb[0] = _mm_setr_epi32(1, 3, 5, 7);
    vb[1] = _mm_setr_epi32(9, 11, 13, 15);
    vb[2] = _mm_setr_epi32(17, 19, 21, 23);
    vb[3] = _mm_setr_epi32(25, 27, 29, 31);
    vb[4] = _mm_setr_epi32(33, 35, 37, 39);
    vb[5] = _mm_setr_epi32(41, 43, 45, 47);

    uint32_t j = 0u;
    uint32_t vbi = 0u;
#pragma clang loop vectorize(disable) unroll(disable)
    for (; j + 4u <= n; j += 4u, vbi += 1u)
    {
        const uint32_t i0 = ic[j];
        const uint32_t i1 = ic[j + 1u];
        const uint32_t i2 = ic[j + 2u];
        const uint32_t i3 = ic[j + 3u];
        const uint32_t o0 = datas[i0];
        const uint32_t o1 = datas[i1];
        const uint32_t o2 = datas[i2];
        const uint32_t o3 = datas[i3];
        g->b_off[j] = o0;
        g->b_off[j + 1u] = o1;
        g->b_off[j + 2u] = o2;
        g->b_off[j + 3u] = o3;
        const __m256i vk0 = wf_load_key24_src(src + o0, lens[i0]);
        const __m256i vk1 = wf_load_key24_src(src + o1, lens[i1]);
        const __m256i vk2 = wf_load_key24_src(src + o2, lens[i2]);
        const __m256i vk3 = wf_load_key24_src(src + o3, lens[i3]);
        const __m512i z01 = _mm512_inserti64x4(_mm512_castsi256_si512(vk0), vk1, 1);
        const __m512i z23 = _mm512_inserti64x4(_mm512_castsi256_si512(vk2), vk3, 1);
        _mm512_store_si512((void*)(g->b_vk + j), _mm512_or_si512(z01, vgen512));
        _mm512_store_si512((void*)(g->b_vk + j + 2u), _mm512_or_si512(z23, vgen512));
        const __m512i v_lo = _mm512_shuffle_i64x2(z01, z23, 0x88);
        const __m512i v_hi = _mm512_shuffle_i64x2(z01, z23, 0xdd);
        const __m512i v_h1 = _mm512_aesenc_epi128(_mm512_add_epi64(v_lo, v_hi), v_hi);
        const __m512i v_h2 = _mm512_aesenc_epi128(v_h1, vseed512);
        const __m128i v_h4 = _mm512_castsi512_si128(_mm512_permutexvar_epi32(vidx048c, v_h2));
        const __m128i v_b4 = _mm_slli_epi32(_mm_and_si128(v_h4, vmask128), 6);
        _mm_store_si128((__m128i*)(g->b_boff + j), v_b4);
        vb[vbi] = v_b4;
    }
    if (__builtin_expect(j < n, 0))
    {
        uint32_t tail4[4] __attribute__((aligned(16))) = {
            (j * 2u) + 1u, ((j + 1u) * 2u) + 1u, ((j + 2u) * 2u) + 1u, ((j + 3u) * 2u) + 1u
        };
        const uint32_t j0 = j;
        for (; j < n; j += 1u)
        {
            const uint32_t idx = ic[j];
            const uint32_t o = datas[idx];
            const __m256i vk = wf_load_key24_src(src + o, lens[idx]);
            const uint32_t boff = ((uint32_t)wf_t1_hash24_ymm(vk) & t1_mask) << 6;
            g->b_vk[j] = _mm256_or_si256(vk, vgen);
            g->b_boff[j] = boff;
            g->b_off[j] = o;
            tail4[j - j0] = boff;
        }
        vb[vbi] = _mm_load_si128((const __m128i*)tail4);
    }

    const __m512i z015 = _mm512_inserti32x4(
        _mm512_inserti32x4(_mm512_inserti32x4(_mm512_castsi128_si512(vb[0]), vb[1], 1), vb[2], 2), vb[3], 3);
    const __m512i z823 = _mm512_inserti32x4(
        _mm512_inserti32x4(_mm512_inserti32x4(_mm512_castsi128_si512(vb[2]), vb[3], 1), vb[4], 2), vb[5], 3);
    const __m512i z07_1623 = _mm512_inserti32x4(
        _mm512_inserti32x4(_mm512_inserti32x4(_mm512_castsi128_si512(vb[0]), vb[1], 1), vb[4], 2), vb[5], 3);

    const __m512i c0 = _mm512_conflict_epi32(z015);
    const __m512i c1 = _mm512_conflict_epi32(z823);
    const __m512i c2 = _mm512_conflict_epi32(z07_1623);
    const __m256i c1_hi = _mm512_extracti64x4_epi64(c1, 1);
    const __m256i c2_hi = _mm512_extracti64x4_epi64(c2, 1);
    const __m256i c16_23 = _mm256_or_si256(
        _mm256_and_si256(c2_hi, _mm256_set1_epi32(0xff)),
        _mm256_slli_epi32(c1_hi, 8));

    uint32_t conf[24] __attribute__((aligned(64)));
    _mm512_store_si512((void*)conf, c0);
    _mm256_store_si256((__m256i*)(conf + 16u), c16_23);

    const uint32_t valid_mask = (n == 24u) ? 0xffffffu : ((UINT32_C(1) << n) - 1u);
    uint32_t cand = ((uint32_t)_mm512_test_epi32_mask(c0, c0) |
                     ((uint32_t)_mm256_test_epi32_mask(c16_23, c16_23) << 16)) & valid_mask;
    uint32_t lead_mask = valid_mask ^ cand;
    uint32_t rep_mask = 0u;
    while (cand != 0u)
    {
        const uint32_t k = (uint32_t)__builtin_ctz(cand);
        cand &= cand - 1u;
        uint32_t cb = conf[k];
        const __m256i vkk = g->b_vk[k];
        uint32_t found = 255u;
        do
        {
            const uint32_t l = (uint32_t)__builtin_ctz(cb);
            cb &= cb - 1u;
            if (__builtin_expect(_mm256_cmpeq_epi64_mask(vkk, g->b_vk[l]) == 0xfu, 1))
            {
                found = l;
                break;
            }
        } while (cb != 0u);
        if (__builtin_expect(found != 255u, 1))
        {
            g->rep_lead[k] = (uint8_t)found;
            rep_mask |= UINT32_C(1) << k;
        }
        else
        {
#ifdef BUSTER_WF_4B_STATS
            g_wf_4b_t1_bucket_false_col += 1u;
#endif
            lead_mask |= UINT32_C(1) << k;
        }
    }
    g->lead_mask = lead_mask;
    g->rep_mask = rep_mask;

#pragma clang loop vectorize(disable) unroll(disable)
    for (uint32_t pm = lead_mask; pm != 0u; pm &= pm - 1u)
    {
        const uint32_t k = (uint32_t)__builtin_ctz(pm);
        __builtin_prefetch(t1_bytes + g->b_boff[k], 0, 3);
    }
}

BUSTER_WF_HOT_FE
static void wf_intern_batch_t1_2w_dedup(WfEngine* restrict eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t count)
{
    if (count != 0u)
    {
        WfTile* const restrict tile = eng->tile;
        uint8_t* const restrict kinds = tile->kind + seg_base;
        const uint8_t* const restrict lens = tile->tok_len + seg_base;
        uint32_t* const restrict datas = tile->data + seg_base;
        const uint8_t* const restrict src = eng->src;
        const uint64_t gen_hi = (uint64_t)eng->t1_gen << 48;
        const __m512i vmask24_gen = _mm512_setr_epi64(
            -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000),
            -1LL, -1LL, -1LL, (long long)UINT64_C(0xffff000000000000));
        const __m256i vgen = _mm256_setr_epi64x(0LL, 0LL, 0LL, (long long)gen_hi);
        const __m512i vgen512 = _mm512_setr_epi64(
            0LL, 0LL, 0LL, (long long)gen_hi,
            0LL, 0LL, 0LL, (long long)gen_hi);
        const __m512i vseed512 = _mm512_broadcast_i32x4(_mm_set_epi64x(
            (long long)UINT64_C(0x94d049bb133111eb), (long long)UINT64_C(0x9e3779b97f4a7c15)));
        const __m512i vidx048c = _mm512_setr_epi32(0, 4, 8, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

        const uint8_t* t1_bytes = (const uint8_t*)eng->t1_sets;
        uint32_t t1_mask = eng->t1_mask;
        __m128i vmask128 = _mm_set1_epi32((int)t1_mask);

        WfT1DedupGrp bufs[2];
        uint32_t cur_i = 0u;
        uint32_t total_misses = 0u;

        const uint32_t n0 = count < BUSTER_WF_T1_MINI ? count : BUSTER_WF_T1_MINI;
        wf_t1_dedup_prep_grp(&bufs[0], src, lens, datas, idxs, 0u, n0,
                             vgen, vgen512, vseed512, vidx048c, vmask128, t1_mask, t1_bytes);

        for (uint32_t base = 0u; base < count; base += BUSTER_WF_T1_MINI)
        {
            WfT1DedupGrp* const cur = &bufs[cur_i];
            const uint32_t next_base = base + BUSTER_WF_T1_MINI;
            const bool has_next = next_base < count;
            WfT1DedupGrp* const nxt = &bufs[cur_i ^ 1u];
            if (has_next)
            {
                const uint32_t nn = (count - next_base) < BUSTER_WF_T1_MINI ? (count - next_base) : BUSTER_WF_T1_MINI;
                wf_t1_dedup_prep_grp(nxt, src, lens, datas, idxs, next_base, nn,
                                     vgen, vgen512, vseed512, vidx048c, vmask128, t1_mask, t1_bytes);
            }

            const uint16_t* const restrict ic = idxs + cur->base;
            uint64_t b_dk[BUSTER_WF_T1_MINI];
            uint32_t miss_mask = 0u;
#pragma clang loop vectorize(disable) unroll(disable)
            for (uint32_t lm = cur->lead_mask; lm != 0u; lm &= lm - 1u)
            {
                const uint32_t k = (uint32_t)__builtin_ctz(lm);
                const WfT1Set* const st = (const WfT1Set*)(t1_bytes + cur->b_boff[k]);
                const __m512i vset = _mm512_load_si512((const void*)st);
                const __m512i vk2 = _mm512_broadcast_i64x4(cur->b_vk[k]);
                const uint32_t d = (uint32_t)_mm512_test_epi64_mask(_mm512_xor_si512(vset, vk2), vmask24_gen);
                const uint32_t w0_miss = (d & 0x0fu) != 0u;
                const uint32_t miss = (uint32_t)((d & (0u - w0_miss)) >= 16u);
                uint64_t dk = 0u;
                memcpy(&dk, &st->w[w0_miss].data, sizeof(dk));
                b_dk[k] = dk;
                const uint32_t idx = ic[k];
                datas[idx] = (uint32_t)dk;
                kinds[idx] = (uint8_t)(dk >> 32);
                miss_mask |= miss << k;
            }
#pragma clang loop vectorize(disable) unroll(disable)
            for (uint32_t rm = cur->rep_mask; rm != 0u; rm &= rm - 1u)
            {
                const uint32_t k = (uint32_t)__builtin_ctz(rm);
                const uint32_t l = cur->rep_lead[k];
                const uint64_t dk = b_dk[l];
                const uint32_t idx = ic[k];
                datas[idx] = (uint32_t)dk;
                kinds[idx] = (uint8_t)(dk >> 32);
                const uint32_t lmiss = (miss_mask >> l) & 1u;
                miss_mask |= lmiss << k;
#ifdef BUSTER_WF_4B_STATS
                if (lmiss != 0u) g_wf_4b_t1_rep_misses += 1u;
                else g_wf_4b_t1_rep_hits += 1u;
#endif
            }
#ifdef BUSTER_WF_4B_STATS
            g_wf_4b_t1_groups += 1u;
            g_wf_4b_t1_leaders += (uint32_t)__builtin_popcount(cur->lead_mask);
#endif
            if (__builtin_expect(miss_mask != 0u, 0))
            {
                WfT1BatchMissCtx mctx = { eng, seg_base, total_misses, cur->b_vk, cur->b_off, cur->b_boff };
                wf_intern_resolve_t1_mask_cold(&mctx, ic, miss_mask);
                total_misses = mctx.total_misses;
                if (__builtin_expect((const uint8_t*)eng->t1_sets != t1_bytes, 0))
                {
                    t1_bytes = (const uint8_t*)eng->t1_sets;
                    t1_mask = eng->t1_mask;
                    vmask128 = _mm_set1_epi32((int)t1_mask);
                    if (has_next)
                    {
                        const __m256i vm24 = _mm256_setr_epi64x(-1LL, -1LL, -1LL, 0LL);
                        for (uint32_t r = 0u; r < nxt->n; r += 1u)
                        {
                            nxt->b_boff[r] = ((uint32_t)wf_t1_hash24_ymm(_mm256_and_si256(nxt->b_vk[r], vm24)) & t1_mask) << 6;
                        }
                        for (uint32_t pm = nxt->lead_mask; pm != 0u; pm &= pm - 1u)
                        {
                            __builtin_prefetch(t1_bytes + nxt->b_boff[(uint32_t)__builtin_ctz(pm)], 0, 3);
                        }
                    }
                }
            }
            cur_i ^= 1u;
        }
        eng->stats.l1_hits += (count - total_misses);
    }
}

// 2-way T1M interner for 9..24B identifiers (4-wide 512-bit VAESENC hashing + 24-entry MAB-matched prefetch).
BUSTER_WF_HOT_FE
static void wf_intern_batch_t1_2w(WfEngine* restrict eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t count)
{
#ifdef BUSTER_WF_4B_STATS
    g_wf_4b_t1_lookups += count;
#endif
    if (__builtin_expect(g_wf_4b_t1_dedup != 0u, 0))
    {
        wf_intern_batch_t1_2w_dedup(eng, seg_base, idxs, count);
    }
    else
    {"""

INT_BATCH_OLD = """// 2-way T1M interner for 9..24B identifiers (4-wide 512-bit VAESENC hashing + 24-entry MAB-matched prefetch).
BUSTER_WF_HOT_FE
static void wf_intern_batch_t1_2w(WfEngine* restrict eng, uint32_t seg_base, const uint16_t* restrict idxs, uint32_t count)
{"""

INT_BATCH_END_OLD = """    eng->stats.l1_hits += (count - mctx.total_misses);
}

// Dedicated 512-bit ZMM Tier-1L batch interner"""
INT_BATCH_END_NEW = """    eng->stats.l1_hits += (count - mctx.total_misses);
    }
}

// Dedicated 512-bit ZMM Tier-1L batch interner"""

patch_file("src/buster/compiler/c_wavefront_intern.c", [
    (INT_GROW_OLD, INT_GROW_NEW),
    (INT_MISS_OLD, INT_MISS_NEW),
    (INT_INS_OLD, INT_INS_NEW),
    (INT_RES_OLD, INT_RES_NEW),
    (INT_BATCH_OLD, DEDUP_FUNC),
    (INT_BATCH_END_OLD, INT_BATCH_END_NEW),
])

# 4. tools/wavefront/wf_cc.c: CLI flags --t1m-unity-shift <15|16> and --t1m-dedup <0|1> + stats dump
CC_FLAG_OLD = """        else if (strcmp(a, "--wf-pipe") == 0)
        {
            pipe_mode = true;
        }"""
CC_FLAG_NEW = """        else if (strcmp(a, "--wf-pipe") == 0)
        {
            pipe_mode = true;
        }
        else if (strcmp(a, "--t1m-unity-shift") == 0 && i + 1 < argc)
        {
            const char* v = argv[++i];
            uint32_t sh = 0u;
            while (*v >= '0' && *v <= '9') { sh = sh * 10u + (uint32_t)(*v - '0'); v++; }
            g_wf_4b_t1_unity_shift = sh;
        }
        else if (strcmp(a, "--t1m-dedup") == 0 && i + 1 < argc)
        {
            g_wf_4b_t1_dedup = (argv[++i][0] != '0') ? 1u : 0u;
        }"""

CC_EXIT_OLD = """                if (!done)
                {
                    if (preamble_stats) wf_pre_pool_report(&eng, stderr);
                    _exit(0);
                }"""
CC_EXIT_NEW = """                if (!done)
                {
                    if (preamble_stats) wf_pre_pool_report(&eng, stderr);
#ifdef BUSTER_WF_4B_STATS
                    fprintf(stderr,
                            "T1M_4B_STATS is_unity=%u init_shift=%u final_shift=%u hot_slab_bytes=%llu hot_slab_used=%llu "
                            "dedup=%u lookups=%llu groups=%llu leaders=%llu rep_hits=%llu rep_misses=%llu false_col=%llu "
                            "init_misses=%llu grows=%llu home_evictions=%llu inserts=%llu overflow_inserts=%llu "
                            "dyn_line_misses=%llu probe_steps=%llu final_used=%u grow_limit=%u\\n",
                            g_wf_4b_is_unity, g_wf_4b_init_shift, eng.t1_shift,
                            (unsigned long long)g_wf_4b_hot_slab_bytes, (unsigned long long)g_wf_4b_hot_slab_used,
                            g_wf_4b_t1_dedup,
                            (unsigned long long)g_wf_4b_t1_lookups, (unsigned long long)g_wf_4b_t1_groups,
                            (unsigned long long)g_wf_4b_t1_leaders, (unsigned long long)g_wf_4b_t1_rep_hits,
                            (unsigned long long)g_wf_4b_t1_rep_misses, (unsigned long long)g_wf_4b_t1_bucket_false_col,
                            (unsigned long long)g_wf_4b_t1_init_misses, (unsigned long long)g_wf_4b_t1_grows,
                            (unsigned long long)g_wf_4b_t1_home_evictions, (unsigned long long)g_wf_4b_t1_inserts,
                            (unsigned long long)g_wf_4b_t1_overflow_inserts, (unsigned long long)g_wf_4b_t1_dyn_line_misses,
                            (unsigned long long)g_wf_4b_t1_probe_steps, eng.t1_used, eng.t1_grow_limit);
                    fflush(stderr);
#endif
                    _exit(0);
                }"""
patch_file("tools/wavefront/wf_cc.c", [(CC_FLAG_OLD, CC_FLAG_NEW), (CC_EXIT_OLD, CC_EXIT_NEW)])

# 5. tools/wavefront/wf_driver.c: --perf-stages supports --unity, --t1m-unity-shift, --t1m-dedup + Pass 4 (L2D + SWPF)
DRV_INIT_OLD = """        else
        {
            if (!wf_engine_init(&eng, BUSTER_WF_SLAB_BYTES))
            {
                result = 1;
            }
            else
            {
                for (int i = 5; i < argc; i += 1)"""
DRV_INIT_NEW = """        else
        {
            uint32_t ps_init_flags = 0u;
            for (int i = 5; i < argc; i += 1)
            {
                const char* const a = argv[i];
                if (strcmp(a, "--unity") == 0) ps_init_flags |= BUSTER_WF_INIT_UNITY;
                else if (strcmp(a, "--t1m-unity-shift") == 0 && i + 1 < argc) g_wf_4b_t1_unity_shift = (uint32_t)strtoul(argv[++i], NULL, 10);
                else if (strcmp(a, "--t1m-dedup") == 0 && i + 1 < argc) g_wf_4b_t1_dedup = (uint32_t)strtoul(argv[++i], NULL, 10);
            }
            if (!wf_engine_init_ex(&eng, BUSTER_WF_SLAB_BYTES, ps_init_flags))
            {
                result = 1;
            }
            else
            {
                for (int i = 5; i < argc; i += 1)"""

DRV_PASS_OLD = """                    static const WfPerfEvSpec pass_specs[3][4] = {
                        {
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "instructions:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, "branches:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, "branch_misses:u" },
                        },
                        {
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_ACCESS << 16), "L1D_loads:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "L1D_misses:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1I | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "L1I_misses:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_DTLB | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "dTLB_misses:u" },
                        },
                        {
                            { PERF_TYPE_RAW, UINT64_C(0x20000048f), "op_cache_miss:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x1000001a0), "fe_no_ops:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x100001ea0), "be_stalls:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x0000000c1), "ex_ret_ops:u" },
                        },
                    };"""
DRV_PASS_NEW = """                    static const WfPerfEvSpec pass_specs[4][4] = {
                        {
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "instructions:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, "branches:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, "branch_misses:u" },
                        },
                        {
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_ACCESS << 16), "L1D_loads:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "L1D_misses:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1I | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "L1I_misses:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_DTLB | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "dTLB_misses:u" },
                        },
                        {
                            { PERF_TYPE_RAW, UINT64_C(0x20000048f), "op_cache_miss:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x1000001a0), "fe_no_ops:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x100001ea0), "be_stalls:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x0000000c1), "ex_ret_ops:u" },
                        },
                        {
                            { PERF_TYPE_RAW, UINT64_C(0x00000f864), "l2_dc_acc:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x000000864), "l2_dc_miss:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x000000152), "swpf_dc_hit:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x000000252), "swpf_mab_mch:u" },
                        },
                    };"""

DRV_LOOP_OLD = """                                uint64_t vals[3][WF_STG_COUNT][4];
                                double min_run_pct = ref_run_pct;
                                bool pass_ok[3] = { false, false, false };
                                uint64_t transitions = 0u;

                                for (uint32_t p = 0u; !done && p < 3u; p += 1u)"""
DRV_LOOP_NEW = """                                uint64_t vals[4][WF_STG_COUNT][4];
                                double min_run_pct = ref_run_pct;
                                bool pass_ok[4] = { false, false, false, false };
                                uint64_t transitions = 0u;

                                for (uint32_t p = 0u; !done && p < 4u; p += 1u)"""

DRV_PRINT_OLD = """                                            fflush(stdout);
                                            _exit(0);"""
DRV_PRINT_NEW = """                                            if (pass_ok[3])
                                            {
                                                printf("\\nPass 4 (Zen 5 L2D + SWPF MAB, per-iter average, t1_shift=%u dedup=%u unity=%u):\\n",
                                                       eng.t1_shift, g_wf_4b_t1_dedup, eng.is_unity ? 1u : 0u);
                                                printf("%-11s %9s %9s %9s %9s\\n", "STAGE", "L2DC_AC_K", "L2DC_MS_K", "SWPF_HT_K", "SWPF_MB_K");
                                                uint64_t sum3[4] = { 0 };
                                                for (uint32_t s = 0u; s < WF_STG_COUNT; s += 1u)
                                                {
                                                    for (uint32_t e = 0u; e < 4u; e += 1u) sum3[e] += vals[3][s][e];
                                                    printf("%-11s %9.2f %9.2f %9.2f %9.2f\\n",
                                                           g_wf_stage_names[s],
                                                           (double)vals[3][s][0] / (double)reps / 1e3,
                                                           (double)vals[3][s][1] / (double)reps / 1e3,
                                                           (double)vals[3][s][2] / (double)reps / 1e3,
                                                           (double)vals[3][s][3] / (double)reps / 1e3);
                                                }
                                                printf("%-11s %9.2f %9.2f %9.2f %9.2f\\n",
                                                       "SUM_STAGES",
                                                       (double)sum3[0] / (double)reps / 1e3,
                                                       (double)sum3[1] / (double)reps / 1e3,
                                                       (double)sum3[2] / (double)reps / 1e3,
                                                       (double)sum3[3] / (double)reps / 1e3);
                                            }

                                            fflush(stdout);
                                            _exit(0);"""

patch_file("tools/wavefront/wf_driver.c", [
    (DRV_INIT_OLD, DRV_INIT_NEW),
    (DRV_PASS_OLD, DRV_PASS_NEW),
    (DRV_LOOP_OLD, DRV_LOOP_NEW),
    (DRV_PRINT_OLD, DRV_PRINT_NEW),
])
print("4B patch complete.")
