// Throwaway M0 Hold 4 v2 end-to-end full-quality lossless DWARF5 engine header.
// Assembles all winning 9700X AVX-512 kernels + 1-THP dbg_slab + dense_slab slack reuse + 1 MiB rolling newline window.
// NEVER committed to buster/main before owner decision.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <immintrin.h>

#ifndef M0_MOP_MODE
#define M0_MOP_MODE 1 // 1 = 2A inline mop_pos (Hold 3B winner by 1.54M cyc!), 2 = 2B sparse pos_log
#endif
#ifndef M0_PACK_LB
#define M0_PACK_LB (-1)
#endif
#ifndef M0_PACK_LR
#define M0_PACK_LR 6u
#endif
#ifndef M0_SCALE_161K
#define M0_SCALE_161K 0 // 0 = live (~104.7K rows), 1 = full Clang sensitivity (~161.6K), 2 = folded plain-local loads (~112K)
#endif

// 16,384-block (1 MiB) rolling window + 32-block mirror tail -> covers an entire 49,152-token tile (~500-700 KB) with zero wrap misses!
// Size: 16416*8 (131 KB) + 2*16416*4 (131 KB) + 2*4096*4 (32 KB) = 294 KB -> fits inside dense_slab's 578 KB free THP slack!
#define M0_NL_WIN_BLOCKS 16384u
#define M0_NL_WIN_MASK   (M0_NL_WIN_BLOCKS - 1u)
#define M0_NL_CHK_MAX    4096u
#define M0_ROW_MARK      0x10000u
#define M0_ROW_OPCODE    0x0000ff00u
#define M0_LAZY_ESC_CAP  8192u
#define M0_LAZY_ESC_MASK (M0_LAZY_ESC_CAP - 1u)

typedef struct M0NlState
{
    uint32_t scanned_blocks;
    uint32_t cur_lines;
    uint32_t cur_lstart;
    uint32_t pad0;
    uint64_t mask[M0_NL_WIN_BLOCKS + 32u] __attribute__((aligned(64)));
    uint32_t before[M0_NL_WIN_BLOCKS + 32u] __attribute__((aligned(64)));
    uint32_t lstart[M0_NL_WIN_BLOCKS + 32u] __attribute__((aligned(64)));
    uint32_t chk_lines[M0_NL_CHK_MAX];
    uint32_t chk_lstart[M0_NL_CHK_MAX];
} M0NlState;

// Compact per-tile working buffers (~436 KB, reused every wf_flush_and_patch_tile -> L2-warm on Zen 5!)
#define M0_TILE_ROW_CAP 16384u
#define M0_TILE_JMP_CAP 12288u
#define M0_TILE_EV_CAP  2048u

typedef struct M0DbgWork
{
    uint32_t row_n;
    uint32_t jmp_n;
    uint32_t ev_n;
    uint32_t prev_mop_pos;
    uint32_t pending_lbl;
    uint32_t last_marked;
    uint32_t lbl_base;
    uint32_t lists_n;
    uint32_t rngs_n;
    uint32_t total_rows;
    uint32_t total_events;
    uint32_t rebuild_calls;

    // Row arrays (1-element prefix pad at index 0 so [i-1] loads are always in-bounds)
    uint32_t row_off_buf[M0_TILE_ROW_CAP + 32u] __attribute__((aligned(64)));
    uint32_t row_pos_buf[M0_TILE_ROW_CAP + 32u] __attribute__((aligned(64)));
    uint32_t row_line_buf[M0_TILE_ROW_CAP + 32u] __attribute__((aligned(64)));
    uint32_t row_col_buf[M0_TILE_ROW_CAP + 32u] __attribute__((aligned(64)));
    uint32_t row_flags_buf[M0_TILE_ROW_CAP + 32u] __attribute__((aligned(64)));
    uint32_t jmp_pos[M0_TILE_JMP_CAP + 32u] __attribute__((aligned(64)));
    uint32_t jmp_lbl[M0_TILE_JMP_CAP + 32u] __attribute__((aligned(64)));
    // Single-gather packed (gen << 16) | row for all 32,768 labels (128 KB inside dense_slab free slack!)
    uint32_t* lbl_row_gen;
    uint64_t cand_bits[(M0_TILE_ROW_CAP / 64u) + 8u] __attribute__((aligned(64)));
    uint32_t reached[2048u] __attribute__((aligned(64)));
    uint32_t reached_from[2048u] __attribute__((aligned(64)));

    // Per-tile flat SoA variable/scope/function events
    uint32_t ev_kind[M0_TILE_EV_CAP + 16u] __attribute__((aligned(64)));
    uint32_t ev_name[M0_TILE_EV_CAP + 16u] __attribute__((aligned(64)));
    uint32_t ev_line[M0_TILE_EV_CAP + 16u] __attribute__((aligned(64)));
    uint32_t ev_home[M0_TILE_EV_CAP + 16u] __attribute__((aligned(64)));
    uint32_t ev_start[M0_TILE_EV_CAP + 16u] __attribute__((aligned(64)));
    uint32_t ev_store[M0_TILE_EV_CAP + 16u] __attribute__((aligned(64)));
    uint32_t ev_end[M0_TILE_EV_CAP + 16u] __attribute__((aligned(64)));

    // Used-type bitsets (per unit, cleared on reset)
    uint64_t used_structs[1024] __attribute__((aligned(64)));
    uint64_t used_rows[1024] __attribute__((aligned(64)));
    uint64_t used_tdefs[1024] __attribute__((aligned(64)));
} M0DbgWork;

// Output DWARF5 section accumulator (all output sections + M0DbgWork fit inside ONE single 2 MiB THP on sqlite3.c!)
typedef struct M0DbgOut
{
    uint8_t* slab_raw;
    uint64_t slab_map_sz;
    uint8_t* slab_base;
    bool     slab_huge;

    uint8_t* sec_line;
    uint32_t sec_line_used;
    uint32_t sec_line_cap;

    uint8_t* sec_info;
    uint32_t sec_info_used;
    uint32_t sec_info_cap;

    uint8_t* sec_types;
    uint32_t sec_types_used;
    uint32_t sec_types_cap;

    uint8_t* sec_loc;
    uint32_t sec_loc_used;
    uint32_t sec_loc_cap;
    uint32_t* loc_offsets;
    uint32_t loc_off_cap;

    uint8_t* sec_rng;
    uint32_t sec_rng_used;
    uint32_t sec_rng_cap;
    uint32_t* rng_offsets;
    uint32_t rng_off_cap;

    uint8_t* sec_misc; // .debug_abbrev + .debug_addr + .debug_aranges + .rela.debug_*
    uint32_t sec_misc_used;
    uint32_t sec_misc_cap;

    uint8_t* extra_161k_buf;
    uint32_t extra_161k_used;
    uint32_t extra_161k_cap;
} M0DbgOut;

static inline __m512i m0_all32(uint32_t x) { return _mm512_set1_epi32((int)x); }
static inline __mmask16 m0_first_n(uint32_t n) { return (__mmask16)(n < 16u ? _bzhi_u32(0xffffu, n) : 0xffffu); }
static inline __m512i m0_narrow(__m512i lo, __m512i hi)
{
    return _mm512_permutex2var_epi32(lo, _mm512_setr_epi32(0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30), hi);
}

static inline void m0_copy_lex_pos(uint32_t* dst, const uint32_t* src, uint32_t n, uint32_t lo_pos, uint32_t hi_pos)
{
    const __m512i vlo = m0_all32(lo_pos);
    const __m512i vspan = m0_all32(hi_pos >= lo_pos ? (hi_pos - lo_pos) : 0u);
    for (uint32_t i = 0u; i < n; i += 16u)
    {
        const __m512i vd = _mm512_loadu_si512(src + i);
        const __mmask16 ok = _mm512_cmple_epu32_mask(_mm512_sub_epi32(vd, vlo), vspan);
        _mm512_storeu_si512(dst + i, _mm512_mask_mov_epi32(vlo, ok, vd));
    }
}

// 1. Tile-chunked AVX-512 newline_index: scans source blocks while L1/L2 warm after wf_lex_tile.
__attribute__((noinline, section(".text.wf_dbg_warm_be")))
static void m0_nl_scan_to(M0NlState* nl, const uint8_t* src, uint32_t target_byte)
{
    const uint32_t target_blk = (target_byte + 63u) >> 6;
    uint32_t b = nl->scanned_blocks;
    if (target_blk <= b) return;
    const __m512i zero = _mm512_setzero_si512();
    const __m512i vnl = _mm512_set1_epi8('\n');
    const __m512i last = _mm512_set1_epi32(15);
    const __m512i none = _mm512_set1_epi32(64);
    __m512i count_in = _mm512_set1_epi32((int)nl->cur_lines);
    __m512i start_in = _mm512_set1_epi32((int)nl->cur_lstart);
    const uint32_t end_blk = (target_blk + 15u) & ~15u;
    for (; b < end_blk; b += 16u)
    {
        const uint32_t w = b & M0_NL_WIN_MASK;
        if ((b & 63u) == 0u && (b >> 6) < M0_NL_CHK_MAX)
        {
            nl->chk_lines[b >> 6] = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(count_in));
            nl->chk_lstart[b >> 6] = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(start_in));
        }
        uint64_t* const mp = nl->mask + w;
        for (uint32_t j = 0u; j < 16u; j += 1u)
        {
            mp[j] = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(src + (size_t)(b + j) * 64u), vnl);
        }
        const __m512i m0 = _mm512_load_si512(mp);
        const __m512i m1 = _mm512_load_si512(mp + 8u);
        const __m512i za = m0_narrow(_mm512_lzcnt_epi64(m0), _mm512_lzcnt_epi64(m1));
        __m512i cnt = m0_narrow(_mm512_popcnt_epi64(m0), _mm512_popcnt_epi64(m1));
        const __m512i block_end = _mm512_slli_epi32(_mm512_add_epi32(_mm512_set1_epi32((int)b), _mm512_setr_epi32(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16)), 6);
        __m512i st = _mm512_maskz_sub_epi32(_mm512_cmpneq_epi32_mask(za, none), block_end, za);
        cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 15));
        st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 15));
        cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 14));
        st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 14));
        cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 12));
        st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 12));
        cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 8));
        st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 8));
        cnt = _mm512_add_epi32(cnt, count_in);
        st  = _mm512_max_epu32(st,  start_in);
        const __m512i nb_out = _mm512_alignr_epi32(cnt, count_in, 15);
        const __m512i ls_out = _mm512_alignr_epi32(st,  start_in, 15);
        _mm512_store_si512(nl->before + w, nb_out);
        _mm512_store_si512(nl->lstart + w, ls_out);
        if (__builtin_expect(w < 32u, 0))
        {
            _mm512_store_si512(nl->mask + M0_NL_WIN_BLOCKS + w, m0);
            _mm512_store_si512(nl->mask + M0_NL_WIN_BLOCKS + w + 8u, m1);
            _mm512_store_si512(nl->before + M0_NL_WIN_BLOCKS + w, nb_out);
            _mm512_store_si512(nl->lstart + M0_NL_WIN_BLOCKS + w, ls_out);
        }
        count_in = _mm512_permutexvar_epi32(last, cnt);
        start_in = _mm512_permutexvar_epi32(last, st);
    }
    nl->scanned_blocks = end_blk;
    nl->cur_lines = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(count_in));
    nl->cur_lstart = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(start_in));
}

// 1-byte signed-delta + escape AVX-512 encoder/decoder for deferred function token positions
static inline uint32_t m0_lazy_esc_slot(uint32_t off)
{
    return (off * UINT32_C(2654435761)) >> 20;
}

static inline void m0_lazy_encode_pos(int8_t* dst_d, uint32_t* dst_esc, uint16_t* esc_tbl, uint32_t* esc_n_io, uint32_t off, const uint32_t* src_p, uint32_t n)
{
    uint32_t esc_n = *esc_n_io;
    if (n == 0u) return;
    if (esc_tbl != NULL) esc_tbl[m0_lazy_esc_slot(off)] = (uint16_t)(esc_n & M0_LAZY_ESC_MASK);
    dst_d[off] = (int8_t)-128;
    dst_esc[esc_n++ & M0_LAZY_ESC_MASK] = src_p[0];
    uint32_t i = 1u;
    const __m512i v127 = m0_all32(127u), v254 = m0_all32(254u), vm128 = m0_all32((uint32_t)(int32_t)-128);
    __m512i prev_v = m0_all32(src_p[0]);
    for (; i + 16u <= n; i += 16u)
    {
        const __m512i vp = _mm512_loadu_si512(src_p + i);
        const __m512i vprev = _mm512_alignr_epi32(vp, prev_v, 15);
        const __m512i vd = _mm512_sub_epi32(vp, vprev);
        const __mmask16 ok = _mm512_cmple_epu32_mask(_mm512_add_epi32(vd, v127), v254);
        const __m512i vout = _mm512_mask_mov_epi32(vm128, ok, vd);
        _mm_storeu_si128((__m128i*)(dst_d + off + i), _mm512_cvtepi32_epi8(vout));
        const __mmask16 esc = (__mmask16)(~ok);
        if (__builtin_expect(esc != 0, 0))
        {
            const uint32_t cnt = (uint32_t)_mm_popcnt_u32(esc);
            if ((esc_n & M0_LAZY_ESC_MASK) + 16u <= M0_LAZY_ESC_CAP)
            {
                _mm512_storeu_si512(dst_esc + (esc_n & M0_LAZY_ESC_MASK), _mm512_maskz_compress_epi32(esc, vp));
            }
            esc_n += cnt;
        }
        prev_v = _mm512_permutexvar_epi32(m0_all32(15u), vp);
    }
    uint32_t prev = src_p[i - 1u];
    for (; i < n; i += 1u)
    {
        const uint32_t p = src_p[i];
        const int32_t d = (int32_t)(p - prev);
        if ((uint32_t)(d + 127) <= 254u)
        {
            dst_d[off + i] = (int8_t)d;
        }
        else
        {
            dst_d[off + i] = (int8_t)-128;
            dst_esc[esc_n++ & M0_LAZY_ESC_MASK] = p;
        }
        prev = p;
    }
    *esc_n_io = esc_n;
}

static inline void m0_lazy_decode_pos(uint32_t* dst_p, const int8_t* src_d, const uint32_t* src_esc, const uint16_t* esc_tbl, uint32_t off, uint32_t n)
{
    uint32_t prev = 0u;
    uint32_t ei = (esc_tbl != NULL) ? (uint32_t)esc_tbl[m0_lazy_esc_slot(off)] : 0u;
    uint32_t i = 0u;
    const __m512i zero = _mm512_setzero_si512();
    const __m128i vm128 = _mm_set1_epi8((char)-128);
    for (; i + 16u <= n; i += 16u)
    {
        const __m128i d8 = _mm_loadu_si128((const __m128i*)(src_d + off + i));
        const __mmask16 esc = _mm_cmpeq_epi8_mask(d8, vm128);
        if (__builtin_expect(esc == 0, 1))
        {
            __m512i d = _mm512_cvtepi8_epi32(d8);
            d = _mm512_add_epi32(d, _mm512_alignr_epi32(d, zero, 15));
            d = _mm512_add_epi32(d, _mm512_alignr_epi32(d, zero, 14));
            d = _mm512_add_epi32(d, _mm512_alignr_epi32(d, zero, 12));
            d = _mm512_add_epi32(d, _mm512_alignr_epi32(d, zero, 8));
            d = _mm512_add_epi32(d, m0_all32(prev));
            _mm512_storeu_si512(dst_p + i, d);
            prev = dst_p[i + 15u];
        }
        else
        {
            for (uint32_t j = 0u; j < 16u; j += 1u)
            {
                const int8_t dj = src_d[off + i + j];
                prev = (dj != (int8_t)-128) ? (uint32_t)((int32_t)prev + (int32_t)dj) : src_esc[ei++ & M0_LAZY_ESC_MASK];
                dst_p[i + j] = prev;
            }
        }
    }
    for (; i < n; i += 1u)
    {
        const int8_t d = src_d[off + i];
        prev = (d != (int8_t)-128) ? (uint32_t)((int32_t)prev + (int32_t)d) : src_esc[ei++ & M0_LAZY_ESC_MASK];
        dst_p[i] = prev;
    }
}

// Cold helper: bounded <= 96-block rebuild from 4 KiB checkpoint ONLY when a deferred function fell behind
// the rolling 1 MiB newline window (clamped strictly to nl->scanned_blocks, NEVER scans from 0 on OOB!).
__attribute__((noinline, cold, section(".text.wf_dbg_cold")))
static void m0_nl_rebuild_window_cold(const M0NlState* nl, const uint8_t* src, uint32_t base_blk,
                                      uint64_t out_m[32], uint32_t out_nb[32], uint32_t out_ls[32])
{
    const uint32_t max_blk = nl->scanned_blocks > 32u ? (nl->scanned_blocks - 32u) : 0u;
    if (base_blk > max_blk) base_blk = max_blk;
    const uint32_t chk_idx = base_blk >> 6;
    uint32_t b = base_blk & ~63u;
    const __m512i zero = _mm512_setzero_si512();
    const __m512i vnl = _mm512_set1_epi8('\n');
    const __m512i last = _mm512_set1_epi32(15);
    const __m512i none = _mm512_set1_epi32(64);
    __m512i count_in = _mm512_set1_epi32((int)(chk_idx < M0_NL_CHK_MAX ? nl->chk_lines[chk_idx] : nl->cur_lines));
    __m512i start_in = _mm512_set1_epi32((int)(chk_idx < M0_NL_CHK_MAX ? nl->chk_lstart[chk_idx] : nl->cur_lstart));
    const uint32_t end_blk = base_blk + 32u;
    uint64_t tmp_m[16] __attribute__((aligned(64)));
    uint32_t tmp_nb[16] __attribute__((aligned(64)));
    uint32_t tmp_ls[16] __attribute__((aligned(64)));
    for (; b < end_blk; b += 16u)
    {
        for (uint32_t j = 0u; j < 16u; j += 1u)
        {
            tmp_m[j] = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(src + (size_t)(b + j) * 64u), vnl);
        }
        const __m512i m0 = _mm512_load_si512(tmp_m);
        const __m512i m1 = _mm512_load_si512(tmp_m + 8u);
        const __m512i za = m0_narrow(_mm512_lzcnt_epi64(m0), _mm512_lzcnt_epi64(m1));
        __m512i cnt = m0_narrow(_mm512_popcnt_epi64(m0), _mm512_popcnt_epi64(m1));
        const __m512i block_end = _mm512_slli_epi32(_mm512_add_epi32(_mm512_set1_epi32((int)b), _mm512_setr_epi32(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16)), 6);
        __m512i st = _mm512_maskz_sub_epi32(_mm512_cmpneq_epi32_mask(za, none), block_end, za);
        cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 15));
        st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 15));
        cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 14));
        st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 14));
        cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 12));
        st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 12));
        cnt = _mm512_add_epi32(cnt, _mm512_alignr_epi32(cnt, zero, 8));
        st  = _mm512_max_epu32(st,  _mm512_alignr_epi32(st,  zero, 8));
        cnt = _mm512_add_epi32(cnt, count_in);
        st  = _mm512_max_epu32(st,  start_in);
        _mm512_store_si512(tmp_nb, _mm512_alignr_epi32(cnt, count_in, 15));
        _mm512_store_si512(tmp_ls, _mm512_alignr_epi32(st,  start_in, 15));
        count_in = _mm512_permutexvar_epi32(last, cnt);
        start_in = _mm512_permutexvar_epi32(last, st);
        for (uint32_t j = 0u; j < 16u; j += 1u)
        {
            const uint32_t blk = b + j;
            if (blk >= base_blk && blk < end_blk)
            {
                const uint32_t d = blk - base_blk;
                out_m[d] = tmp_m[j];
                out_nb[d] = tmp_nb[j];
                out_ls[d] = tmp_ls[j];
            }
        }
    }
}

// 2. Cached-base 32-block AVX-512 lines() lookup (8 ZMMs over 1 MiB rolling M0NlState with mirror tail).
__attribute__((noinline, section(".text.wf_dbg_warm_be")))
static void m0_lines_win32_cached(M0DbgWork* wk, const M0NlState* nl, const uint8_t* src, uint32_t n)
{
    if (n == 0u || nl->scanned_blocks == 0u) return;
    const uint32_t* const row_pos = wk->row_pos_buf + 1u;
    uint32_t* const line = wk->row_line_buf + 1u;
    uint32_t* const col  = wk->row_col_buf + 1u;
    const __m512i one64 = _mm512_set1_epi64(1), minus64 = _mm512_set1_epi64(-1), one = m0_all32(1);
    const uint32_t win_end = nl->scanned_blocks;
    const uint32_t win_lo = win_end > M0_NL_WIN_BLOCKS ? (win_end - M0_NL_WIN_BLOCKS) : 0u;
    const uint32_t max_blk = win_end > 32u ? (win_end - 32u) : 0u;
    const __m512i v_max_at = m0_all32((win_end << 6) - 1u);
    uint32_t cur_base = UINT32_MAX - 64u;
    __m512i m0 = _mm512_setzero_si512(), m1 = m0, m2 = m0, m3 = m0, nb0 = m0, nb1 = m0, ls0 = m0, ls1 = m0;
    uint64_t rb_m[32] __attribute__((aligned(64)));
    uint32_t rb_nb[32] __attribute__((aligned(64)));
    uint32_t rb_ls[32] __attribute__((aligned(64)));

    for (uint32_t i = 0u; i < n; i += 16u)
    {
        const __m512i at = _mm512_min_epu32(_mm512_loadu_si512(row_pos + i), v_max_at);
        const __m512i block = _mm512_srli_epi32(at, 6);
        __mmask16 left = m0_first_n(n - i);
        do
        {
            __m512i index = _mm512_sub_epi32(block, m0_all32(cur_base));
            __mmask16 in = _mm512_mask_cmplt_epu32_mask(left, index, m0_all32(32));
            if (__builtin_expect(in != left, 0))
            {
                const uint32_t lowest = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_maskz_compress_epi32(left, block)));
                cur_base = lowest < 4u ? 0u : lowest - 4u;
                if (cur_base > max_blk) cur_base = max_blk;
                const uint32_t w = cur_base & M0_NL_WIN_MASK;
                if (__builtin_expect(cur_base >= win_lo && cur_base + 32u <= win_end, 1))
                {
                    // Mirror tail [M0_NL_WIN_BLOCKS .. +31] guarantees contiguous 32-block load even at ring wrap!
                    m0  = _mm512_loadu_si512(nl->mask + w);
                    m1  = _mm512_loadu_si512(nl->mask + w + 8u);
                    m2  = _mm512_loadu_si512(nl->mask + w + 16u);
                    m3  = _mm512_loadu_si512(nl->mask + w + 24u);
                    nb0 = _mm512_loadu_si512(nl->before + w);
                    nb1 = _mm512_loadu_si512(nl->before + w + 16u);
                    ls0 = _mm512_loadu_si512(nl->lstart + w);
                    ls1 = _mm512_loadu_si512(nl->lstart + w + 16u);
                }
                else
                {
                    wk->rebuild_calls += 1u;
                    m0_nl_rebuild_window_cold(nl, src, cur_base, rb_m, rb_nb, rb_ls);
                    m0  = _mm512_load_si512(rb_m);
                    m1  = _mm512_load_si512(rb_m + 8u);
                    m2  = _mm512_load_si512(rb_m + 16u);
                    m3  = _mm512_load_si512(rb_m + 24u);
                    nb0 = _mm512_load_si512(rb_nb);
                    nb1 = _mm512_load_si512(rb_nb + 16u);
                    ls0 = _mm512_load_si512(rb_ls);
                    ls1 = _mm512_load_si512(rb_ls + 16u);
                }
                index = _mm512_sub_epi32(block, m0_all32(cur_base));
                in = _mm512_mask_cmplt_epu32_mask(left, index, m0_all32(32));
                if (__builtin_expect(in == 0, 0)) break;
            }
            const uint32_t up = _mm512_cmpge_epu32_mask(index, m0_all32(16));
            const __m512i i0 = _mm512_cvtepu32_epi64(_mm512_castsi512_si256(index));
            const __m512i i1 = _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(index, 1));
            const __m512i lk0 = _mm512_mask_mov_epi64(_mm512_permutex2var_epi64(m0, i0, m1), (__mmask8)up, _mm512_permutex2var_epi64(m2, i0, m3));
            const __m512i lk1 = _mm512_mask_mov_epi64(_mm512_permutex2var_epi64(m0, i1, m1), (__mmask8)(up >> 8), _mm512_permutex2var_epi64(m2, i1, m3));
            const __m512i b0 = _mm512_and_si512(lk0, _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_castsi512_si256(at))), minus64));
            const __m512i b1 = _mm512_and_si512(lk1, _mm512_add_epi64(_mm512_rolv_epi64(one64, _mm512_cvtepu32_epi64(_mm512_extracti64x4_epi64(at, 1))), minus64));
            const __m512i cnt = m0_narrow(_mm512_popcnt_epi64(b0), _mm512_popcnt_epi64(b1));
            const __m512i za = m0_narrow(_mm512_lzcnt_epi64(b0), _mm512_lzcnt_epi64(b1));
            const __m512i bend = _mm512_add_epi32(_mm512_or_si512(at, m0_all32(63)), one);
            const __m512i st = _mm512_mask_sub_epi32(_mm512_permutex2var_epi32(ls0, index, ls1), _mm512_cmpneq_epi32_mask(za, m0_all32(64)), bend, za);
            _mm512_mask_storeu_epi32(line + i, in, _mm512_add_epi32(_mm512_add_epi32(_mm512_permutex2var_epi32(nb0, index, nb1), cnt), one));
            _mm512_mask_storeu_epi32(col  + i, in, _mm512_add_epi32(_mm512_sub_epi32(at, st), one));
            left &= (__mmask16)~in;
        } while (__builtin_expect(left != 0, 0));
    }
}

// 3. Single-gather direct lbl_row_gen mark_jump_targets (exact 4 Clang statement-marking rules, zero backward walk!)
__attribute__((noinline, section(".text.wf_dbg_warm_be")))
static void m0_mark_jump_targets_direct(M0DbgWork* wk, const M0NlState* nl, uint32_t n)
{
    if (n == 0u) return;
    uint32_t* const line = wk->row_line_buf + 1u;
    uint32_t* const flags = wk->row_flags_buf + 1u;
    const __m512i zero = _mm512_setzero_si512();
    const uint32_t jn = wk->jmp_n;
    if (jn == 0u)
    {
        for (uint32_t i = 0u; i < n; i += 16u) _mm512_storeu_si512(flags + i, zero);
        return;
    }
    const uint32_t gen = wk->lbl_base & 0xffffu;
    const __m512i v_gen = m0_all32(gen);
    const __m512i v_row_mask = m0_all32(0xffffu);
    for (uint32_t i = 0u; i < n; i += 16u)
    {
        _mm512_storeu_si512(flags + i, zero);
        const __mmask16 eq = _mm512_cmpeq_epi32_mask(_mm512_loadu_si512(line + i), _mm512_loadu_si512(line + i - 1));
        ((uint16_t*)wk->cand_bits)[i >> 4] = (uint16_t)eq;
    }
    uint32_t hits = 0u;
    for (uint32_t i = 0u; i < jn; i += 16u)
    {
        const __m512i lbl = _mm512_and_si512(_mm512_loadu_si512(wk->jmp_lbl + i), m0_all32(0x7fffu));
        const __mmask16 active = m0_first_n(jn - i);
        const __m512i packed = _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), active, lbl, wk->lbl_row_gen, 4);
        const __mmask16 live = _mm512_mask_cmpeq_epi32_mask(active, _mm512_srli_epi32(packed, 16), v_gen);
        if (__builtin_expect(live == 0, 0)) continue;
        const __m512i row = _mm512_and_si512(packed, v_row_mask);
        const __mmask16 valid = _mm512_mask_cmplt_epu32_mask(live, row, m0_all32(n));
        const __m512i widx = _mm512_srli_epi32(row, 5);
        const __m512i word = _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), valid, widx, (const uint32_t*)wk->cand_bits, 4);
        const __m512i bit = _mm512_sllv_epi32(m0_all32(1), _mm512_and_si512(row, m0_all32(31)));
        const __mmask16 hit = _mm512_mask_test_epi32_mask(valid, word, bit);
        if (__builtin_expect(hit != 0 && hits + 16u <= 2048u, 0))
        {
            _mm512_storeu_si512(wk->reached + hits, _mm512_maskz_compress_epi32(hit, row));
            _mm512_storeu_si512(wk->reached_from + hits, _mm512_maskz_compress_epi32(hit, _mm512_loadu_si512(wk->jmp_pos + i)));
            hits += (uint32_t)_mm_popcnt_u32(hit);
        }
    }
    for (uint32_t j = 0u; j < hits; j += 1u)
    {
        const uint32_t at = wk->reached_from[j], row = wk->reached[j];
        const uint32_t blk = (at >> 6) & M0_NL_WIN_MASK;
        const uint32_t from = nl->before[blk] + (uint32_t)_mm_popcnt_u64(_bzhi_u64(nl->mask[blk], at & 63u)) + 1u;
        flags[row] |= (from != line[row]) ? M0_ROW_MARK : 0u;
    }
}

// 4. 16-wide AVX-512 1B-SLEB compact DWARF5 line program packer
static inline uint8_t* m0_put_uleb(uint8_t* w, uint32_t v)
{
    while (v > 127u) { *w++ = (uint8_t)(v | 128u); v >>= 7; }
    *w++ = (uint8_t)v;
    return w;
}
static inline uint8_t* m0_put_sleb(uint8_t* w, int32_t v)
{
    while (v < -64 || v > 63) { *w++ = (uint8_t)(v | 128); v >>= 7; }
    *w++ = (uint8_t)(v & 127);
    return w;
}

__attribute__((noinline, cold, section(".text.wf_dbg_cold")))
static uint8_t* m0_pack_alone_cold(uint8_t* w, const uint32_t* row_off, const uint32_t* line, const uint32_t* col,
                                   const uint32_t* flags, uint64_t row, uint32_t marked)
{
    const int32_t lb = (int32_t)(M0_PACK_LB);
    const uint32_t lr = (uint32_t)(M0_PACK_LR);
    const int32_t ls = (int32_t)(line[row] - line[(int64_t)row - 1]);
    const uint32_t as = row_off[row] - row_off[(int64_t)row - 1];
    const uint32_t near = (uint32_t)(ls - lb) < lr;
    if ((uint32_t)(ls != 0 || (flags[row] & M0_ROW_MARK) != 0u) != marked) *w++ = 6u;
    if ((flags[row] & M0_ROW_OPCODE) != 0u) *w++ = (uint8_t)(flags[row] >> 8);
    if (col[row] != col[(int64_t)row - 1]) { *w++ = 5u; w = m0_put_uleb(w, col[row]); }
    if (!near) { *w++ = 3u; w = m0_put_sleb(w, ls); }
    const uint32_t sp = (near ? (uint32_t)(ls - lb) : (uint32_t)(-lb)) + 13u;
    if (sp + lr * as > 255u) { *w++ = 2u; w = m0_put_uleb(w, as); *w++ = (uint8_t)sp; }
    else *w++ = (uint8_t)(sp + lr * as);
    return w;
}

__attribute__((noinline, section(".text.wf_dbg_warm_be")))
static uint32_t m0_pack_lines(const M0DbgWork* wk, uint8_t* dst, uint32_t cap, uint32_t n, uint32_t* marked_io)
{
    if (n == 0u) return 0u;
    const uint32_t* const row_off = wk->row_off_buf + 1u;
    const uint32_t* const line    = wk->row_line_buf + 1u;
    const uint32_t* const col     = wk->row_col_buf + 1u;
    const uint32_t* const flags   = wk->row_flags_buf + 1u;
    const int32_t lb = (int32_t)(M0_PACK_LB);
    const uint32_t lr = (uint32_t)(M0_PACK_LR);
    const __m512i pairs0 = _mm512_setr_epi32(0,16,1,17,2,18,3,19,4,20,5,21,6,22,7,23);
    const __m512i pairs1 = _mm512_setr_epi32(8,24,9,25,10,26,11,27,12,28,13,29,14,30,15,31);
    const uint32_t const_add_sub = ((255u - 13u) / lr) * lr;
    uint8_t* w = dst;
    uint8_t* const w_lim = dst + (cap > 256u ? cap - 256u : 0u);
    uint32_t marked = *marked_io;
    uint64_t i = 0u;
    while (i < n && w < w_lim)
    {
        const uint32_t left = (uint32_t)(n - i);
        const __m512i vcol = _mm512_loadu_si512(col + i), vflag = _mm512_loadu_si512(flags + i);
        const __m512i astep = _mm512_sub_epi32(_mm512_loadu_si512(row_off + i), _mm512_loadu_si512(row_off + i - 1));
        const __m512i lstep = _mm512_sub_epi32(_mm512_loadu_si512(line + i), _mm512_loadu_si512(line + i - 1));
        const uint32_t marks = (uint32_t)(_mm512_test_epi32_mask(lstep, lstep) | _mm512_test_epi32_mask(vflag, m0_all32(M0_ROW_MARK)));
        const uint32_t toggles = (marks ^ (marks << 1 | marked)) & 0xffffu;
        const __mmask16 new_col = _mm512_cmpneq_epi32_mask(vcol, _mm512_loadu_si512(col + i - 1));
        const __mmask16 far_line = _mm512_cmpge_epu32_mask(_mm512_add_epi32(lstep, m0_all32((uint32_t)(-lb))), m0_all32(lr));
        __m512i sp = _mm512_mask_mov_epi32(_mm512_add_epi32(lstep, m0_all32((uint32_t)(-lb) + 13u)), far_line, m0_all32((uint32_t)(-lb) + 13u));
        sp = _mm512_add_epi32(sp, _mm512_mullo_epi32(astep, m0_all32(lr)));
        const __mmask16 far_addr = _mm512_cmpgt_epu32_mask(sp, m0_all32(255));
        sp = _mm512_mask_sub_epi32(sp, far_addr, sp, m0_all32(const_add_sub));
        const __mmask16 both_far = (__mmask16)(far_line & far_addr);
        const uint32_t alone = (uint32_t)(_mm512_cmpgt_epu32_mask(sp, m0_all32(255)) | _mm512_cmpgt_epu32_mask(vcol, m0_all32(127)) |
                                          _mm512_mask_cmpgt_epu32_mask(far_line, _mm512_add_epi32(lstep, m0_all32(8192)), m0_all32(16383)) |
                                          (both_far & toggles));
        uint32_t take = (uint32_t)__builtin_ctz(alone | 0x10000u);
        if (take > left) take = left;
        const __mmask16 taken = m0_first_n(take);
        const __m512i lo = _mm512_ternarylogic_epi32(vflag, _mm512_slli_epi32(vcol, 24),
                                                     _mm512_mask_mov_epi32(m0_all32(0x00050006), both_far, m0_all32(0x00050008)), 0xfe);
        __m512i keep = _mm512_maskz_set1_epi32(taken, 0x80);
        keep = _mm512_mask_or_epi32(keep, (__mmask16)(toggles | both_far), keep, m0_all32(0x01));
        keep = _mm512_mask_or_epi32(keep, _mm512_test_epi32_mask(vflag, m0_all32(M0_ROW_OPCODE)), keep, m0_all32(0x02));
        keep = _mm512_mask_or_epi32(keep, new_col, keep, m0_all32(0x0c));
        keep = _mm512_mask_or_epi32(keep, (__mmask16)(far_addr & ~far_line), keep, m0_all32(0x10));
        const __mmask16 sleb1 = _mm512_mask_cmple_epu32_mask(far_line, _mm512_add_epi32(lstep, m0_all32(64)), m0_all32(127));
        const __mmask16 sleb2 = (__mmask16)(far_line & ~sleb1);
        const __m512i two_b = _mm512_ternarylogic_epi32(_mm512_and_si512(_mm512_slli_epi32(lstep, 8), m0_all32(0x7f00)),
                                                         _mm512_slli_epi32(lstep, 9), m0_all32(0x7f0000), 0xf8);
        const __m512i one_b = _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi32(lstep, 8), m0_all32(0x7f00)), m0_all32(0x03));
        __m512i adv = _mm512_mask_or_epi32(m0_all32(8), sleb2, two_b, m0_all32(0x8003));
        adv = _mm512_mask_mov_epi32(adv, sleb1, one_b);
        const __m512i hi = _mm512_or_si512(adv, _mm512_slli_epi32(sp, 24));
        keep = _mm512_mask_or_epi32(keep, sleb1, keep, m0_all32(0x30));
        keep = _mm512_mask_or_epi32(keep, sleb2, keep, m0_all32(0x70));
        const __m128i bytes = _mm512_maskz_cvtepi32_epi8(taken, keep);
        const uint64_t k0 = (uint64_t)_mm_cvtsi128_si64(bytes), k1 = (uint64_t)_mm_extract_epi64(bytes, 1);
        _mm512_storeu_si512(w, _mm512_maskz_compress_epi8(k0, _mm512_permutex2var_epi32(lo, pairs0, hi)));
        w += _mm_popcnt_u64(k0);
        _mm512_storeu_si512(w, _mm512_maskz_compress_epi8(k1, _mm512_permutex2var_epi32(lo, pairs1, hi)));
        w += _mm_popcnt_u64(k1);
        marked = (marks << 1 | marked) >> take & 1u;
        i += take;
        if (__builtin_expect((alone >> take & 1u) != 0u && take < left, 0))
        {
            w = m0_pack_alone_cold(w, row_off, line, col, flags, i, marked);
            marked = line[i] != line[(int64_t)i - 1] || (flags[i] & M0_ROW_MARK) != 0u;
            i++;
        }
    }
    *marked_io = marked;
    return (uint32_t)(w - dst);
}

// 5. 8-wide AVX-512 compact lossless entries() helpers
static inline __m512i m0_load8(const uint32_t* p) { return _mm512_cvtepu32_epi64(_mm256_loadu_si256((const __m256i*)p)); }
static inline __m512i m0_leb3(__m512i x)
{
    const __m512i lo = _mm512_ternarylogic_epi64(_mm512_and_si512(x, _mm512_set1_epi64(0x7f)), _mm512_slli_epi64(x, 1), _mm512_set1_epi64(0x7f00), 0xf8);
    const __m512i hi = _mm512_ternarylogic_epi64(_mm512_slli_epi64(x, 2), _mm512_set1_epi64(0x7f0000), _mm512_set1_epi64(0x8080), 0xea);
    return _mm512_or_si512(lo, hi);
}
static inline __m512i m0_leb2(__m512i x)
{
    return _mm512_ternarylogic_epi64(_mm512_or_si512(_mm512_and_si512(x, _mm512_set1_epi64(0x7f)), _mm512_set1_epi64(0x80)),
                                     _mm512_slli_epi64(x, 1), _mm512_set1_epi64(0x7f00), 0xf8);
}
static inline __m512i m0_next8(uint32_t base) { return _mm512_add_epi64(_mm512_setr_epi64(0,1,2,3,4,5,6,7), _mm512_set1_epi64(base)); }
static inline __m512i m0_pair3(__m512i f3, __m512i t3) { return _mm512_ternarylogic_epi64(_mm512_set1_epi64(4), _mm512_slli_epi64(f3, 8), _mm512_slli_epi64(t3, 32), 0xfe); }
static inline void m0_store_rows(uint64_t* ev, uint64_t* od, __m512i a, __m512i b) { _mm512_store_si512(ev, _mm512_unpacklo_epi64(a, b)); _mm512_store_si512(od, _mm512_unpackhi_epi64(a, b)); }
static inline __m128i m0_row16(const uint64_t* ev, const uint64_t* od, uint32_t j) { return _mm_load_si128((const __m128i*)(((j & 1u) ? od : ev) + (j & ~1u))); }

static inline void m0_rec_ev(M0DbgWork* wk, uint32_t k, uint32_t nm, uint32_t ln, uint32_t hm, uint32_t st, uint32_t sr, uint32_t ed)
{
    const uint32_t i = wk->ev_n;
    if (__builtin_expect(i < M0_TILE_EV_CAP, 1))
    {
        wk->ev_kind[i]  = k;
        wk->ev_name[i]  = nm;
        wk->ev_line[i]  = ln;
        wk->ev_home[i]  = hm;
        wk->ev_start[i] = st;
        wk->ev_store[i] = sr;
        wk->ev_end[i]   = ed;
        wk->ev_n = i + 1u;
    }
}

static inline void m0_rec_mark_ty(M0DbgWork* wk, uint32_t ty, uint32_t code)
{
    const uint32_t base = ty & 0x3fu;
    const uint32_t sid = ty >> 6u;
    if (base >= 18u && sid < 65536u)
    {
        wk->used_structs[sid >> 6] |= (UINT64_C(1) << (sid & 63u));
    }
    if (code != 0u && code < 65536u)
    {
        wk->used_rows[code >> 6] |= (UINT64_C(1) << (code & 63u));
    }
}
