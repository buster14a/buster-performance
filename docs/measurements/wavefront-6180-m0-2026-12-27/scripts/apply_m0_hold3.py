#!/usr/bin/env python3
"""Throwaway Hold 3 in-engine component pricing patcher for #6180 M0 on 9700X.
Modes:
  pos_nl        : Component 1 — tok_pos through LEX/INTERN/PP + 1B signed-delta deferred store + tile-chunked AVX-512 newline_index
  mop_2a        : pos_nl + Component 2A (inline mop_pos[c] = cur_pos inside wf_emit_mop_fast/store_mop32/mop_put)
  mop_2b        : pos_nl + Component 2B (sparse pos_log leaving wf_emit_mop_fast untouched + 32B expand in wf_encode_flush)
  rec_vars      : Component 4a — flat SoA recording of FUNC/PARAM/LOCAL/SCOPE + used-type bitset marks in lower.c
  write_iovec   : Component 5a — append M0_EXTRA_BYTES via existing MAP_SHARED memcpy or new zero-copy multi-span writev
  write_fresh   : Component 5b — same as write_iovec, plus allow_fresh=true (ftruncate + MAP_SHARED + MADV_POPULATE_WRITE) on new files
NEVER committed to buster/main.
"""
import os
import sys


def patch_file(path, replacements):
    with open(path, 'r') as f:
        text = f.read()
    for item in replacements:
        if len(item) == 4:
            desc, old, new, exp = item
        else:
            desc, old, new = item
            exp = 1
        if old not in text:
            raise RuntimeError(f'{path}: anchor NOT FOUND for [{desc}]:\n{old[:200]}')
        cnt = text.count(old)
        if exp != 0 and cnt != exp:
            raise RuntimeError(f'{path}: anchor matched {cnt} times (want {exp}) for [{desc}]')
        text = text.replace(old, new) if exp == 0 else text.replace(old, new, exp)
    with open(path, 'w') as f:
        f.write(text)
    print(f'patched {path} ({len(replacements)} hunks)')


HOLD3_HEADER = r"""// Throwaway Hold 3 M0 pricing helpers (never committed to buster/main).
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <immintrin.h>

// Rolling 256 KiB newline window (4096 64B blocks -> 64 KiB total: 32 KiB masks + 16 KiB before + 16 KiB start)
// plus 4 KiB checkpoint table for deferred functions (16 B per 4 KiB -> 32 KiB for 8 MiB source).
#define M0_NL_WIN_BLOCKS 4096u
#define M0_NL_WIN_MASK   (M0_NL_WIN_BLOCKS - 1u)
#define M0_NL_CHK_MAX    4096u

typedef struct M0NlState
{
    uint32_t scanned_blocks;
    uint32_t cur_lines;
    uint32_t cur_lstart;
    uint64_t mask[M0_NL_WIN_BLOCKS] __attribute__((aligned(64)));
    uint32_t before[M0_NL_WIN_BLOCKS] __attribute__((aligned(64)));
    uint32_t lstart[M0_NL_WIN_BLOCKS] __attribute__((aligned(64)));
    uint32_t chk_lines[M0_NL_CHK_MAX];
    uint32_t chk_lstart[M0_NL_CHK_MAX];
} M0NlState;

static inline __m512i m0_nl_narrow(__m512i lo, __m512i hi)
{
    return _mm512_permutex2var_epi32(lo, _mm512_setr_epi32(0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30), hi);
}

// AVX-512 tile-chunked newline scan: scans newly lexed 64B source blocks while L1/L2 warm!
static inline void m0_nl_scan_to(M0NlState* nl, const uint8_t* src, uint32_t target_byte)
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
        const __m512i za = m0_nl_narrow(_mm512_lzcnt_epi64(m0), _mm512_lzcnt_epi64(m1));
        __m512i cnt = m0_nl_narrow(_mm512_popcnt_epi64(m0), _mm512_popcnt_epi64(m1));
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
        _mm512_store_si512(nl->before + w, _mm512_alignr_epi32(cnt, count_in, 15));
        _mm512_store_si512(nl->lstart + w, _mm512_alignr_epi32(st,  start_in, 15));
        count_in = _mm512_permutexvar_epi32(last, cnt);
        start_in = _mm512_permutexvar_epi32(last, st);
    }
    nl->scanned_blocks = end_blk;
    nl->cur_lines = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(count_in));
    nl->cur_lstart = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(start_in));
}

// 1-byte signed-delta + escape encoder/decoder for deferred function token positions (docs/wavefront-debug-info.md)
static inline void m0_lazy_encode_pos(int8_t* dst_d, uint32_t* dst_esc, uint32_t* esc_n_io, uint32_t off, const uint32_t* src_p, uint32_t n)
{
    uint32_t esc_n = *esc_n_io;
    uint32_t prev = 0u;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t p = src_p[i];
        const int64_t d = (int64_t)p - (int64_t)prev;
        if (i != 0u && d >= -127 && d <= 127)
        {
            dst_d[off + i] = (int8_t)d;
        }
        else
        {
            dst_d[off + i] = (int8_t)-128;
            if (esc_n < 131072u) dst_esc[esc_n++] = p;
        }
        prev = p;
    }
    *esc_n_io = esc_n;
}

static inline void m0_lazy_decode_pos(uint32_t* dst_p, const int8_t* src_d, const uint32_t* src_esc, uint32_t esc_off, uint32_t off, uint32_t n)
{
    uint32_t prev = 0u;
    uint32_t ei = esc_off;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const int8_t d = src_d[off + i];
        if (d != (int8_t)-128)
        {
            prev = (uint32_t)((int32_t)prev + (int32_t)d);
        }
        else
        {
            prev = src_esc[ei++];
        }
        dst_p[i] = prev;
    }
}

// Flat SoA event recorder for rec_vars mode (no malloc/realloc in hot path, single arena buffer)
#define M0_EV_CAP 131072u
typedef struct M0RecBuf
{
    uint32_t ev_n;
    uint32_t kind[M0_EV_CAP];
    uint32_t name[M0_EV_CAP];
    uint32_t pos[M0_EV_CAP];
    uint32_t home[M0_EV_CAP];
    uint32_t start[M0_EV_CAP];
    uint32_t store[M0_EV_CAP];
    uint32_t end[M0_EV_CAP];
    uint64_t used_structs[1024]; // 64K bits = 8 KiB
    uint64_t used_rows[1024];    // 64K bits = 8 KiB
    uint64_t used_tdefs[1024];   // 64K bits = 8 KiB
} M0RecBuf;

static inline void m0_rec_ev(M0RecBuf* rb, uint32_t k, uint32_t nm, uint32_t ps, uint32_t hm, uint32_t st, uint32_t sr, uint32_t ed)
{
    const uint32_t i = rb->ev_n;
    if (__builtin_expect(i < M0_EV_CAP, 1))
    {
        rb->kind[i] = k;
        rb->name[i] = nm;
        rb->pos[i] = ps;
        rb->home[i] = hm;
        rb->start[i] = st;
        rb->store[i] = sr;
        rb->end[i] = ed;
        rb->ev_n = i + 1u;
    }
}

static inline void m0_rec_mark_ty(M0RecBuf* rb, uint32_t ty, uint32_t code)
{
    const uint32_t base = ty & 0x3fu;
    const uint32_t sid = ty >> 6u;
    if (base >= 18u && sid < 65536u)
    {
        rb->used_structs[sid >> 6] |= (UINT64_C(1) << (sid & 63u));
    }
    if (code != 0u && code < 65536u)
    {
        rb->used_rows[code >> 6] |= (UINT64_C(1) << (code & 63u));
    }
}
"""


def apply_pos_nl(cdir, mode):
    # mode in ('pos_nl', 'mop_2a', 'mop_2b')
    with open(os.path.join(cdir, 'm0_hold3.h'), 'w') as f:
        f.write(HOLD3_HEADER)

    eng_extra = (
        '    uint32_t* lazy_tok_d;\n'
        '    int8_t* lazy_tok_dpos;\n'
        '    uint32_t* lazy_tok_esc;\n'
        '    uint32_t lazy_tok_esc_n;\n'
        '    M0NlState* m0_nl;\n'
        '    const uint32_t* tok_pos;\n'
        '    uint32_t pp_defer_pos[BUSTER_WF_TILE_MAX];\n'
    )
    if mode == 'mop_2a':
        eng_extra += (
            '    uint32_t cur_pos;\n'
            '    uint32_t mop_pos[BUSTER_WF_MOP_RING_CAP + 64u] __attribute__((aligned(64)));\n'
            '    uint32_t expr_vstk_pos[BUSTER_WF_EXPR_STACK_CAP];\n'
            '    uint32_t expr_ostk_pos[BUSTER_WF_EXPR_STACK_CAP];\n'
            '    volatile uint32_t m0_sink;\n'
        )
    elif mode == 'mop_2b':
        eng_extra += (
            '    uint32_t cur_pos;\n'
            '    uint32_t pos_log_n;\n'
            '    uint32_t pos_log_last_mc;\n'
            '    uint32_t pos_log_last_pos;\n'
            '    uint32_t pos_log_mc[BUSTER_WF_MOP_RING_CAP + 64u];\n'
            '    uint32_t pos_log_val[BUSTER_WF_MOP_RING_CAP + 64u];\n'
            '    uint32_t mop_pos[BUSTER_WF_MOP_RING_CAP + 64u] __attribute__((aligned(64)));\n'
            '    uint32_t expr_vstk_pos[BUSTER_WF_EXPR_STACK_CAP];\n'
            '    uint32_t expr_ostk_pos[BUSTER_WF_EXPR_STACK_CAP];\n'
            '    volatile uint32_t m0_sink;\n'
        )

    patch_file(os.path.join(cdir, 'engine.h'), [
        ('include m0_hold3.h',
         '#include <stdint.h>\n',
         '#include <stdint.h>\n#include "m0_hold3.h"\n'),
        ('WfTile pos ptrs',
         '    uint32_t* buf1_data;\n',
         '    uint32_t* buf1_data;\n    uint32_t* pos;\n    uint32_t* alt_pos;\n    uint32_t* buf1_pos;\n'),
        ('WfTile pos_buf0',
         '    uint32_t data_buf0[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));\n',
         '    uint32_t data_buf0[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));\n'
         '    uint32_t pos_buf0[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));\n'),
        ('WfEngine pos/nl fields',
         '    uint32_t* lazy_tok_d;\n',
         eng_extra),
    ])

    # unit.c: allocate pos buffers inside work_slab/dense_slab (testing hugepage slack!) + scan newlines per tile
    patch_file(os.path.join(cdir, 'unit.c'), [
        ('grow lazy_tok_dpos',
         '        uint32_t* const nd = (uint32_t*)wf_grow_alloc_cold(eng, (uint64_t)(ncap + 64u) * sizeof(uint32_t));\n'
         '        if (nk != NULL && nd != NULL)\n'
         '        {\n'
         '            const uint32_t live = eng->lazy_tok_used;\n'
         '            if (live > 0u)\n'
         '            {\n'
         '                memcpy(nk, eng->lazy_tok_k, live);\n'
         '                memcpy(nd, eng->lazy_tok_d, (size_t)live * sizeof(uint32_t));\n'
         '            }\n'
         '            eng->lazy_tok_k = nk;\n'
         '            eng->lazy_tok_d = nd;',
         '        uint32_t* const nd = (uint32_t*)wf_grow_alloc_cold(eng, (uint64_t)(ncap + 64u) * sizeof(uint32_t));\n'
         '        int8_t* const np = (int8_t*)wf_grow_alloc_cold(eng, (uint64_t)(ncap + 64u));\n'
         '        if (nk != NULL && nd != NULL && np != NULL)\n'
         '        {\n'
         '            const uint32_t live = eng->lazy_tok_used;\n'
         '            if (live > 0u)\n'
         '            {\n'
         '                memcpy(nk, eng->lazy_tok_k, live);\n'
         '                memcpy(nd, eng->lazy_tok_d, (size_t)live * sizeof(uint32_t));\n'
         '                memcpy(np, eng->lazy_tok_dpos, (size_t)live);\n'
         '            }\n'
         '            eng->lazy_tok_k = nk;\n'
         '            eng->lazy_tok_d = nd;\n'
         '            eng->lazy_tok_dpos = np;'),
        ('tile buf1_pos + m0_nl alloc',
         '            eng->tile->buf1_data = b1d != NULL ? (uint32_t*)(b1d + 192u) : NULL;\n'
         '            eng->tile->buf1_kind = b1k != NULL ? (b1k + 704u) : NULL;\n'
         '            eng->tile->kind = eng->tile->kind_buf0;\n'
         '            eng->tile->tok_len = eng->tile->tok_len_buf0;\n'
         '            eng->tile->data = eng->tile->data_buf0;\n'
         '            eng->tile->alt_kind = eng->tile->buf1_kind;\n'
         '            eng->tile->alt_data = eng->tile->buf1_data;',
         '            uint8_t* const b1p = (uint8_t*)wf_slab_alloc(s, tsz * 4u + 704u, 64u);\n'
         '            eng->m0_nl = (M0NlState*)wf_slab_alloc(s, sizeof(M0NlState), 64u);\n'
         '            eng->tile->buf1_data = b1d != NULL ? (uint32_t*)(b1d + 192u) : NULL;\n'
         '            eng->tile->buf1_kind = b1k != NULL ? (b1k + 704u) : NULL;\n'
         '            eng->tile->buf1_pos = b1p != NULL ? (uint32_t*)(b1p + 192u) : NULL;\n'
         '            eng->tile->kind = eng->tile->kind_buf0;\n'
         '            eng->tile->tok_len = eng->tile->tok_len_buf0;\n'
         '            eng->tile->data = eng->tile->data_buf0;\n'
         '            eng->tile->pos = eng->tile->pos_buf0;\n'
         '            eng->tile->alt_kind = eng->tile->buf1_kind;\n'
         '            eng->tile->alt_data = eng->tile->buf1_data;\n'
         '            eng->tile->alt_pos = eng->tile->buf1_pos;'),
        ('lazy_tok_dpos alloc',
         '        eng->lazy_tok_d = (uint32_t*)wf_slab_alloc(tab_s, (uint64_t)(eng->lazy_tok_cap + 64u) * sizeof(uint32_t), 64u);\n',
         '        eng->lazy_tok_d = (uint32_t*)wf_slab_alloc(tab_s, (uint64_t)(eng->lazy_tok_cap + 64u) * sizeof(uint32_t), 64u);\n'
         '        eng->lazy_tok_dpos = (int8_t*)wf_slab_alloc(tab_s, (uint64_t)(eng->lazy_tok_cap + 64u), 64u);\n'
         '        eng->lazy_tok_esc = (uint32_t*)wf_slab_alloc(s, 131072u * sizeof(uint32_t), 64u);\n'),
        ('lazy_tile pos init',
         '            eng->lazy_tile->data = eng->lazy_tile->data_buf0;\n',
         '            eng->lazy_tile->data = eng->lazy_tile->data_buf0;\n            eng->lazy_tile->pos = eng->lazy_tile->pos_buf0;\n'),
        ('reset nl state in prepare_unit',
         'static void wf_prepare_unit_cold(WfEngine* eng)\n{\n',
         'static void wf_prepare_unit_cold(WfEngine* eng)\n{\n    if (eng->m0_nl != NULL) { eng->m0_nl->scanned_blocks = 0u; eng->m0_nl->cur_lines = 0u; eng->m0_nl->cur_lstart = 0u; }\n    eng->lazy_tok_esc_n = 0u;\n'),
        ('copy pos + tile-chunked nl scan after wf_lex_tile',
         '            uint8_t* const out_k = ltile->kind;\n'
         '            uint32_t* const out_d = ltile->data;\n'
         '            uint32_t raw_end = 0u;\n'
         '            uint32_t n = fill;\n'
         '            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n'
         '            const uint64_t t0 = timed ? wf_now_ns() : 0u;\n'
         '            if (use_raw)\n'
         '            {\n'
         '                const uint32_t room = lex_cap - fill;\n'
         '                const uint32_t raw_cap = room < BUSTER_WF_PP_SUBTILE_CAP ? room : BUSTER_WF_PP_SUBTILE_CAP;\n'
         '                ltile->kind = ltile->alt_kind;\n'
         '                ltile->data = ltile->alt_data;\n'
         '                raw_end = wf_lex_tile(eng, 0u, raw_cap);\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                const uint32_t sub_cap = (BUSTER_WF_PP_SUBTILE_CAP != 0u && !eng->hdr_rec_active && eng->has_macros &&\n'
         '                                          fill + BUSTER_WF_PP_SUBTILE_CAP < lex_cap)\n'
         '                                             ? (fill + BUSTER_WF_PP_SUBTILE_CAP) : lex_cap;\n'
         '                n = wf_lex_tile(eng, fill, sub_cap);\n'
         '            }',
         '            uint8_t* const out_k = ltile->kind;\n'
         '            uint32_t* const out_d = ltile->data;\n'
         '            uint32_t* const out_p = ltile->pos;\n'
         '            uint32_t raw_end = 0u;\n'
         '            uint32_t n = fill;\n'
         '            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n'
         '            const uint64_t t0 = timed ? wf_now_ns() : 0u;\n'
         '            if (use_raw)\n'
         '            {\n'
         '                const uint32_t room = lex_cap - fill;\n'
         '                const uint32_t raw_cap = room < BUSTER_WF_PP_SUBTILE_CAP ? room : BUSTER_WF_PP_SUBTILE_CAP;\n'
         '                ltile->kind = ltile->alt_kind;\n'
         '                ltile->data = ltile->alt_data;\n'
         '                ltile->pos = ltile->alt_pos;\n'
         '                raw_end = wf_lex_tile(eng, 0u, raw_cap);\n'
         '                if (raw_end > 0u) { memcpy(ltile->pos, ltile->data, (size_t)raw_end * 4u); }\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                const uint32_t sub_cap = (BUSTER_WF_PP_SUBTILE_CAP != 0u && !eng->hdr_rec_active && eng->has_macros &&\n'
         '                                          fill + BUSTER_WF_PP_SUBTILE_CAP < lex_cap)\n'
         '                                             ? (fill + BUSTER_WF_PP_SUBTILE_CAP) : lex_cap;\n'
         '                n = wf_lex_tile(eng, fill, sub_cap);\n'
         '                if (n > fill) { memcpy(ltile->pos + fill, ltile->data + fill, (size_t)(n - fill) * 4u); }\n'
         '            }\n'
         '            if (eng->m0_nl != NULL && eng->inc_depth == 0u) { m0_nl_scan_to(eng->m0_nl, eng->src_arena, (uint32_t)eng->lex_pos); }'),
        ('restore out_p on hdr_replay',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                const WfHdrVariant* const rv = eng->hdr_replay_var;',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->pos = out_p;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                const WfHdrVariant* const rv = eng->hdr_replay_var;'),
        ('restore out_p after raw intern',
         '                if (use_raw)\n'
         '                {\n'
         '                    wf_intern_tile(eng, 0u);\n'
         '                    raw_end = ltile->count;\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                }',
         '                if (use_raw)\n'
         '                {\n'
         '                    wf_intern_tile(eng, 0u);\n'
         '                    raw_end = ltile->count;\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->pos = out_p;\n'
         '                }'),
        ('restore out_p on empty raw',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                if (eng->lex_stopped_at_dir)',
         '                if (use_raw)\n'
         '                {\n'
         '                    ltile->kind = out_k;\n'
         '                    ltile->data = out_d;\n'
         '                    ltile->pos = out_p;\n'
         '                    ltile->count = fill;\n'
         '                }\n'
         '                if (eng->lex_stopped_at_dir)'),
        ('save defer pos',
         '                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n'
         '                eng->pp_work_out[di].data = tile->data[lower_end + di];\n',
         '                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n'
         '                eng->pp_work_out[di].data = tile->data[lower_end + di];\n'
         '                eng->pp_defer_pos[di] = tile->pos[lower_end + di];\n'),
        ('restore defer pos on grow',
         '                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;\n'
         '                        tile->data[lower_end + di] = eng->pp_work_out[di].data;\n',
         '                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;\n'
         '                        tile->data[lower_end + di] = eng->pp_work_out[di].data;\n'
         '                        tile->pos[lower_end + di] = eng->pp_defer_pos[di];\n'),
        ('carry forward tile pos',
         '                memmove(tile->kind, tile->kind + consumed, rem_lower);\n'
         '                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));\n',
         '                memmove(tile->kind, tile->kind + consumed, rem_lower);\n'
         '                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));\n'
         '                memmove(tile->pos, tile->pos + consumed, (size_t)rem_lower * sizeof(uint32_t));\n'),
        ('restore defer pos after carry',
         '                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n'
         '                tile->data[rem_lower + di] = eng->pp_work_out[di].data;\n',
         '                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n'
         '                tile->data[rem_lower + di] = eng->pp_work_out[di].data;\n'
         '                tile->pos[rem_lower + di] = eng->pp_defer_pos[di];\n'),
    ])

    # intern.c
    patch_file(os.path.join(cdir, 'intern.c'), [
        ('compact pos init',
         '    uint8_t* const lens = tile->tok_len;\n    uint32_t* const datas = tile->data;\n    const uint32_t count = tile->count;\n    uint32_t w = start_count;\n',
         '    uint8_t* const lens = tile->tok_len;\n    uint32_t* const datas = tile->data;\n    uint32_t* const poss = tile->pos;\n    const uint32_t count = tile->count;\n    uint32_t w = start_count;\n'),
        ('compact pos full64',
         '                _mm512_storeu_si512((void*)(datas + w + 48u), _mm512_loadu_si512((const void*)(datas + r + 48u)));\n',
         '                _mm512_storeu_si512((void*)(datas + w + 48u), _mm512_loadu_si512((const void*)(datas + r + 48u)));\n'
         '                if (poss != NULL) { memmove(poss + w, poss + r, 64u * 4u); }\n'),
        ('compact pos compress',
         '                if (m0 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m0, _mm512_loadu_si512((const void*)(datas + r))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m0);\n'
         '                }\n'
         '                if (m1 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m1, _mm512_loadu_si512((const void*)(datas + r + 16u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m1);\n'
         '                }\n'
         '                if (m2 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m2, _mm512_loadu_si512((const void*)(datas + r + 32u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m2);\n'
         '                }\n'
         '                if (m3 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m3, _mm512_loadu_si512((const void*)(datas + r + 48u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m3);\n'
         '                }',
         '                if (m0 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m0, _mm512_loadu_si512((const void*)(datas + r))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m0, _mm512_loadu_si512((const void*)(poss + r))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m0);\n'
         '                }\n'
         '                if (m1 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m1, _mm512_loadu_si512((const void*)(datas + r + 16u))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m1, _mm512_loadu_si512((const void*)(poss + r + 16u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m1);\n'
         '                }\n'
         '                if (m2 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m2, _mm512_loadu_si512((const void*)(datas + r + 32u))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m2, _mm512_loadu_si512((const void*)(poss + r + 32u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m2);\n'
         '                }\n'
         '                if (m3 != 0u)\n'
         '                {\n'
         '                    _mm512_storeu_si512((void*)(datas + dw), _mm512_maskz_compress_epi32((__mmask16)m3, _mm512_loadu_si512((const void*)(datas + r + 48u))));\n'
         '                    if (poss != NULL) _mm512_storeu_si512((void*)(poss + dw), _mm512_maskz_compress_epi32((__mmask16)m3, _mm512_loadu_si512((const void*)(poss + r + 48u))));\n'
         '                    dw += (uint32_t)__builtin_popcount(m3);\n'
         '                }'),
        ('compact pos scalar 1',
         '                    datas[w] = datas[r];\n                }\n                w += 1u;\n            }\n        }\n    }\n    for (; r < count; r += 1u)',
         '                    datas[w] = datas[r];\n                    if (poss != NULL) poss[w] = poss[r];\n                }\n                w += 1u;\n            }\n        }\n    }\n    for (; r < count; r += 1u)'),
        ('compact pos scalar 2',
         '                datas[w] = datas[r];\n            }\n            w += 1u;\n        }\n    }\n    tile->count = w;',
         '                datas[w] = datas[r];\n                if (poss != NULL) poss[w] = poss[r];\n            }\n            w += 1u;\n        }\n    }\n    tile->count = w;'),
    ])

    # pp.c
    patch_file(os.path.join(cdir, 'pp.c'), [
        ('detach tail pos copy',
         '        wf_soa_copy_warm(tile->alt_kind, tile->alt_data, tile->kind + pos, tile->data + pos, rem);\n',
         '        wf_soa_copy_warm(tile->alt_kind, tile->alt_data, tile->kind + pos, tile->data + pos, rem);\n'
         '        if (tile->alt_pos != NULL && tile->pos != NULL) memcpy(tile->alt_pos, tile->pos + pos, (size_t)rem * 4u);\n'),
        ('expand_raw_to_tile pos ptrs',
         '    uint32_t* const out_d = tile->data;\n    bool finished = false;',
         '    uint32_t* const out_d = tile->data;\n    uint32_t* const out_p = tile->pos;\n    const uint32_t* const src_p = tile->alt_pos;\n    bool finished = false;'),
        ('expand_raw literal pos copy',
         '                    _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));\n',
         '                    _mm512_storeu_si512((void*)(out_d + out_n + 48u), _mm512_loadu_si512((const void*)(src_d + win_base + 48u)));\n'
         '                    if (out_p != NULL && src_p != NULL) memcpy(out_p + out_n, src_p + win_base, (size_t)win_len * 4u);\n'),
        ('expand_raw macro fill inv_pos',
         '                    const uint32_t tag = (uint32_t)(uint8_t)mf64;\n                    bool handled = false;',
         '                    const uint32_t tag = (uint32_t)(uint8_t)mf64;\n'
         '                    const uint32_t m0_out_before = out_n;\n'
         '                    const uint32_t m0_inv_pos = (src_p != NULL) ? src_p[in_i] : 0u;\n'
         '                    bool handled = false;'),
        ('expand_raw macro post fill',
         '                        in_i = next_i;\n                    }\n                }\n            }\n        }\n    }',
         '                        in_i = next_i;\n                    }\n'
         '                    if (out_p != NULL && out_n > m0_out_before && out_n <= BUSTER_WF_TILE_MAX)\n'
         '                    {\n'
         '                        for (uint32_t mi = m0_out_before; mi < out_n; mi++) out_p[mi] = m0_inv_pos;\n'
         '                    }\n'
         '                }\n            }\n        }\n    }'),
    ])

    # lower.c: 1B signed-delta deferred store encode/decode
    lower_hunks = [
        ('lazy_tok_d read 1',
         '            memcpy(dd, eng->lazy_tok_d + tok_off, (size_t)tok_len * sizeof(uint32_t));\n',
         '            memcpy(dd, eng->lazy_tok_d + tok_off, (size_t)tok_len * sizeof(uint32_t));\n'
         '            if (eng->lazy_tile->pos != NULL && eng->lazy_tok_dpos != NULL) m0_lazy_decode_pos(eng->lazy_tile->pos, eng->lazy_tok_dpos, eng->lazy_tok_esc, 0u, tok_off, tok_len);\n'),
        ('lazy_tok_d write struct body',
         '                            memcpy(eng->lazy_tok_d + off, datas + p + 1u, (size_t)blen * sizeof(uint32_t));\n',
         '                            memcpy(eng->lazy_tok_d + off, datas + p + 1u, (size_t)blen * sizeof(uint32_t));\n'
         '                            if (eng->lazy_tok_dpos != NULL && tile->pos != NULL) m0_lazy_encode_pos(eng->lazy_tok_dpos, eng->lazy_tok_esc, &eng->lazy_tok_esc_n, off, tile->pos + p + 1u, blen);\n'),
        ('lazy_tok_d write proto/qfn',
         'memcpy(eng->lazy_tok_d + off, datas + ps, (size_t)plen * sizeof(uint32_t));\n',
         'memcpy(eng->lazy_tok_d + off, datas + ps, (size_t)plen * sizeof(uint32_t));\n'
         'if (eng->lazy_tok_dpos != NULL && tile->pos != NULL) m0_lazy_encode_pos(eng->lazy_tok_dpos, eng->lazy_tok_esc, &eng->lazy_tok_esc_n, off, tile->pos + ps, plen);\n', 3),
        ('lazy_tok_d write deferred fn',
         '        memcpy(eng->lazy_tok_d + off + lead, eng->tile->data + first, (size_t)len * sizeof(uint32_t));\n',
         '        memcpy(eng->lazy_tok_d + off + lead, eng->tile->data + first, (size_t)len * sizeof(uint32_t));\n'
         '        if (eng->lazy_tok_dpos != NULL && eng->tile->pos != NULL) { eng->lazy_tok_dpos[off] = 0; m0_lazy_encode_pos(eng->lazy_tok_dpos, eng->lazy_tok_esc, &eng->lazy_tok_esc_n, off + lead, eng->tile->pos + first, len); }\n'),
        ('lazy_tok_d write fast qfn simd',
         '                                                            _mm512_storeu_si512((void*)(eng->lazy_tok_d + off), _mm512_loadu_si512((const void*)(datas + ps)));\n',
         '                                                            _mm512_storeu_si512((void*)(eng->lazy_tok_d + off), _mm512_loadu_si512((const void*)(datas + ps)));\n'
         '                                                            if (eng->lazy_tok_dpos != NULL && tile->pos != NULL) m0_lazy_encode_pos(eng->lazy_tok_dpos, eng->lazy_tok_esc, &eng->lazy_tok_esc_n, off, tile->pos + ps, plen);\n'),
        ('lazy_tok_d read own_data',
         '                    memcpy(own_data + 1u, eng->lazy_tok_d + d->param_off, (size_t)plen * sizeof(uint32_t));\n',
         '                    memcpy(own_data + 1u, eng->lazy_tok_d + d->param_off, (size_t)plen * sizeof(uint32_t));\n'
         '                    if (eng->lazy_tile->pos != NULL && eng->lazy_tok_dpos != NULL) { eng->lazy_tile->pos[0] = 0u; m0_lazy_decode_pos(eng->lazy_tile->pos + 1u, eng->lazy_tok_dpos, eng->lazy_tok_esc, 0u, d->param_off, plen); }\n'),
    ]

    if mode == 'mop_2a':
        patch_file(os.path.join(cdir, 'encode.c'), [
            ('mop_2a inline stores',
             'static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)\n'
             '{\n'
             '    eng->mops[idx] = mop;\n'
             '}\n'
             '\n'
             '// Single 8-byte AoS MicroOp store (replaces dual 4-byte disp32 stores -> 3x smaller emitter code, 2x fewer store uops!).\n'
             'static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint32_t mc, uint32_t lo, uint32_t hi)\n'
             '{\n'
             '    eng->mops[mc] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
             '}\n'
             '\n'
             'static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n'
             '{\n'
             '    const uint32_t c = eng->mop_count;\n'
             '    eng->mops[c] = mop;\n'
             '    eng->mop_count = c + 1u;\n'
             '}\n'
             '\n'
             'static inline __attribute__((always_inline)) void wf_maybe_flush_mops(WfEngine* eng)\n'
             '{\n'
             '    if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_MID_FLUSH_AT))\n'
             '    {\n'
             '        wf_encode_flush(eng);\n'
             '    }\n'
             '}\n'
             '\n'
             'static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)\n'
             '{\n'
             '    const uint32_t c = eng->mop_count;\n'
             '    eng->mops[c] = mop;\n'
             '    eng->mop_count = c + 1u;',
             'static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)\n'
             '{\n'
             '    eng->mops[idx] = mop;\n'
             '    eng->mop_pos[idx] = eng->cur_pos;\n'
             '}\n'
             '\n'
             'static inline __attribute__((always_inline)) void wf_store_mop32(WfEngine* eng, uint32_t mc, uint32_t lo, uint32_t hi)\n'
             '{\n'
             '    eng->mops[mc] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
             '    eng->mop_pos[mc] = eng->cur_pos;\n'
             '}\n'
             '\n'
             'static inline __attribute__((always_inline)) void wf_emit_mop_fast(WfEngine* eng, uint64_t mop)\n'
             '{\n'
             '    const uint32_t c = eng->mop_count;\n'
             '    eng->mops[c] = mop;\n'
             '    eng->mop_pos[c] = eng->cur_pos;\n'
             '    eng->mop_count = c + 1u;\n'
             '}\n'
             '\n'
             'static inline __attribute__((always_inline)) void wf_maybe_flush_mops(WfEngine* eng)\n'
             '{\n'
             '    if (BUSTER_UNLIKELY(eng->mop_count >= BUSTER_WF_MOP_MID_FLUSH_AT))\n'
             '    {\n'
             '        wf_encode_flush(eng);\n'
             '    }\n'
             '}\n'
             '\n'
             'static inline void wf_emit_mop(WfEngine* eng, uint64_t mop)\n'
             '{\n'
             '    const uint32_t c = eng->mop_count;\n'
             '    eng->mops[c] = mop;\n'
             '    eng->mop_pos[c] = eng->cur_pos;\n'
             '    eng->mop_count = c + 1u;'),
            ('mop_2a sink in flush',
             '        if (!done)\n        {\n            for (uint32_t b = 0u; b < padded; b += 16u)',
             '        if (!done)\n        {\n            eng->m0_sink += eng->mop_pos[0];\n            for (uint32_t b = 0u; b < padded; b += 16u)'),
        ])
        lower_hunks.append((
            'wf_em_raw 2a',
            'static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)\n'
            '{\n'
            '    const uint32_t c = eng->mop_count;\n'
            '    eng->mops[c] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
            '    eng->mop_count = c + 1u;\n'
            '}',
            'static inline __attribute__((always_inline)) void wf_em_raw(WfEngine* eng, uint32_t lo, uint32_t hi)\n'
            '{\n'
            '    const uint32_t c = eng->mop_count;\n'
            '    eng->mops[c] = (uint64_t)lo | ((uint64_t)hi << 32);\n'
            '    eng->mop_pos[c] = eng->cur_pos;\n'
            '    eng->mop_count = c + 1u;\n'
            '}'
        ))
        lower_hunks.append((
            'lower_fn tok_pos 2a',
            '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n',
            '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n    eng->tok_pos = tile->pos;\n'
            '    eng->cur_pos = tile->pos != NULL ? tile->pos[body_start] : 0u;\n'
        ))
        patch_file(os.path.join(cdir, 'lower_walk_body.c'), [
            ('body cur_pos 2a',
             '        const uint8_t k = kinds[p];\n',
             '        const uint8_t k = kinds[p];\n#if !BUSTER_WF_WALK_IR\n        if (tile->pos != NULL) eng->cur_pos = tile->pos[p];\n#endif\n'),
        ])
        patch_file(os.path.join(cdir, 'lower_walk_expr.c'), [
            ('expr pos decl 2a',
             '        uint32_t mc = eng->mop_count;\n        WfVal vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), 0);\n',
             '        uint32_t mc = eng->mop_count;\n        WfVal vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), 0);\n'
             '        uint32_t vtop_pos = eng->cur_pos, otop_pos = eng->cur_pos;\n'),
            ('ident pos 2a',
             '                    const uint32_t id = eng->tok_data[p];\n                    const uint8_t k1 = kinds[p + 1u];\n',
             '                    const uint32_t id = eng->tok_data[p];\n                    const uint8_t k1 = kinds[p + 1u];\n'
             '                    vtop_pos = eng->tok_pos[p]; eng->cur_pos = vtop_pos;\n'),
            ('int pos 2a',
             '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n',
             '                    vtop_pos = eng->tok_pos[p];\n'
             '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n'),
            ('unary push otop_pos 2a',
             '                            eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n                            d_osp += 1u;\n                        }\n                    }\n                    otop = (d_osp & 0xff000000u) | 0xe0100u | (uint32_t)k;',
             '                            eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n#if !BUSTER_WF_WALK_IR\n                            eng->expr_ostk_pos[sb + (d_osp & 0x3fu)] = otop_pos;\n#endif\n                            d_osp += 1u;\n                        }\n                    }\n#if !BUSTER_WF_WALK_IR\n                    otop_pos = eng->tok_pos[p];\n#endif\n                    otop = (d_osp & 0xff000000u) | 0xe0100u | (uint32_t)k;'),
            ('postfix arrow pos 2a',
             '                            const uint32_t need_ld = (uint32_t)(is_arrow && (vtop & BUSTER_WF_VAL_LVAL) != 0u);\n                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(vtop)));\n                            mc += need_ld;',
             '                            const uint32_t need_ld = (uint32_t)(is_arrow && (vtop & BUSTER_WF_VAL_LVAL) != 0u);\n                            eng->cur_pos = vtop_pos;\n                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(vtop)));\n                            mc += need_ld;\n                            vtop_pos = eng->tok_pos[p + 1u];'),
            ('pop otop_pos 2a',
             '                    if ((d_osp & 0x3fu) != 0u)\n                    {\n                        d_osp -= 1u;\n                        otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n                    }\n                    else\n                    {\n                        otop = 0u;\n                    }',
             '                    const uint32_t op_pos = otop_pos;\n                    if ((d_osp & 0x3fu) != 0u)\n                    {\n                        d_osp -= 1u;\n                        otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n                        otop_pos = eng->expr_ostk_pos[sb + (d_osp & 0x3fu)];\n                    }\n                    else\n                    {\n                        otop = 0u;\n                    }'),
            ('assign pos 2a',
             '                                wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n                                mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);\n                                if (!l_is_reg)',
             '                                eng->cur_pos = vtop_pos;\n                                wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n                                mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);\n                                eng->cur_pos = op_pos; vtop_pos = op_pos;\n                                if (!l_is_reg)'),
            ('binop pos 2a',
             '                            wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n                            mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));\n                            const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];',
             '                            eng->cur_pos = eng->expr_vstk_pos[sb + vsp];\n                            wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n                            mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));\n                            eng->cur_pos = op_pos; vtop_pos = op_pos;\n                            const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];'),
            ('push vstk_pos 2a',
             '                eng->expr_vstk[sb + vsp++] = vtop;\n                if (otop != 0u)\n                {\n                    eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n                    d_osp += 1u;\n                }\n#endif\n                otop = push_op & ~UINT32_C(0x8000);',
             '                eng->expr_vstk_pos[sb + vsp] = vtop_pos;\n                eng->expr_vstk[sb + vsp++] = vtop;\n                if (otop != 0u)\n                {\n                    eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n                    eng->expr_ostk_pos[sb + (d_osp & 0x3fu)] = otop_pos;\n                    d_osp += 1u;\n                }\n                otop_pos = eng->tok_pos[p - 1u];\n#endif\n                otop = push_op & ~UINT32_C(0x8000);'),
        ])

    elif mode == 'mop_2b':
        # Leave wf_emit_mop_fast / wf_store_mop32 / wf_mop_put 100% UNTOUCHED!
        # Log (mc, pos) ONLY at pos-change sites, expand with overlapping 32B vmovdqu in wf_encode_flush!
        patch_file(os.path.join(cdir, 'encode.c'), [
            ('mop_2b helper + expand in flush',
             'static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)',
             'static inline __attribute__((always_inline)) void m0_dbg_set_pos(WfEngine* eng, uint32_t mc, uint32_t pos)\n'
             '{\n'
             '    eng->cur_pos = pos;\n'
             '    if (__builtin_expect(pos != eng->pos_log_last_pos || mc == eng->pos_log_last_mc, 1))\n'
             '    {\n'
             '        const uint32_t n = eng->pos_log_n;\n'
             '        const uint32_t idx = n - (uint32_t)(n != 0u && eng->pos_log_last_mc == mc);\n'
             '        eng->pos_log_mc[idx] = mc;\n'
             '        eng->pos_log_val[idx] = pos;\n'
             '        eng->pos_log_last_mc = mc;\n'
             '        eng->pos_log_last_pos = pos;\n'
             '        eng->pos_log_n = idx + 1u;\n'
             '    }\n'
             '}\n'
             'static inline __attribute__((always_inline)) void wf_mop_put(WfEngine* eng, uint32_t idx, uint64_t mop)'),
            ('mop_2b expand at flush start',
             '        if (!done)\n        {\n            for (uint32_t b = 0u; b < padded; b += 16u)',
             '        if (!done)\n        {\n'
             '            const uint32_t pln = eng->pos_log_n;\n'
             '            if (pln != 0u)\n'
             '            {\n'
             '                eng->pos_log_mc[pln] = padded;\n'
             '                uint32_t* const mp = eng->mop_pos;\n'
             '                const uint32_t* const lmc = eng->pos_log_mc;\n'
             '                const uint32_t* const lval = eng->pos_log_val;\n'
             '                for (uint32_t k = 0u; k < pln; k += 1u)\n'
             '                {\n'
             '                    const uint32_t a = lmc[k], e = lmc[k + 1u];\n'
             '                    const __m256i vp = _mm256_set1_epi32((int)lval[k]);\n'
             '                    _mm256_storeu_si256((__m256i*)(mp + a), vp);\n'
             '                    if (BUSTER_UNLIKELY(e > a + 8u))\n'
             '                    {\n'
             '                        for (uint32_t q = a + 8u; q < e; q += 8u) _mm256_storeu_si256((__m256i*)(mp + q), vp);\n'
             '                    }\n'
             '                }\n'
             '                eng->pos_log_n = 0u;\n'
             '                eng->pos_log_last_mc = UINT32_MAX;\n'
             '                eng->m0_sink += mp[0];\n'
             '            }\n'
             '            for (uint32_t b = 0u; b < padded; b += 16u)'),
        ])
        lower_hunks.append((
            'lower_fn tok_pos 2b',
            '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n',
            '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n    eng->tok_pos = tile->pos;\n'
            '    m0_dbg_set_pos(eng, eng->mop_count, tile->pos != NULL ? tile->pos[body_start] : 0u);\n'
        ))
        patch_file(os.path.join(cdir, 'lower_walk_body.c'), [
            ('body cur_pos 2b',
             '        const uint8_t k = kinds[p];\n',
             '        const uint8_t k = kinds[p];\n#if !BUSTER_WF_WALK_IR\n        if (tile->pos != NULL) m0_dbg_set_pos(eng, eng->mop_count, tile->pos[p]);\n#endif\n'),
        ])
        patch_file(os.path.join(cdir, 'lower_walk_expr.c'), [
            ('expr pos decl 2b',
             '        uint32_t mc = eng->mop_count;\n        WfVal vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), 0);\n',
             '        uint32_t mc = eng->mop_count;\n        WfVal vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), 0);\n'
             '        uint32_t vtop_pos = eng->cur_pos, otop_pos = eng->cur_pos;\n'),
            ('ident pos 2b',
             '                    const uint32_t id = eng->tok_data[p];\n                    const uint8_t k1 = kinds[p + 1u];\n',
             '                    const uint32_t id = eng->tok_data[p];\n                    const uint8_t k1 = kinds[p + 1u];\n'
             '                    vtop_pos = eng->tok_pos[p]; m0_dbg_set_pos(eng, mc, vtop_pos);\n'),
            ('int pos 2b',
             '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n',
             '                    vtop_pos = eng->tok_pos[p];\n'
             '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n'),
            ('unary push otop_pos 2b',
             '                            eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n                            d_osp += 1u;\n                        }\n                    }\n                    otop = (d_osp & 0xff000000u) | 0xe0100u | (uint32_t)k;',
             '                            eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n#if !BUSTER_WF_WALK_IR\n                            eng->expr_ostk_pos[sb + (d_osp & 0x3fu)] = otop_pos;\n#endif\n                            d_osp += 1u;\n                        }\n                    }\n#if !BUSTER_WF_WALK_IR\n                    otop_pos = eng->tok_pos[p];\n#endif\n                    otop = (d_osp & 0xff000000u) | 0xe0100u | (uint32_t)k;'),
            ('postfix arrow pos 2b',
             '                            const uint32_t need_ld = (uint32_t)(is_arrow && (vtop & BUSTER_WF_VAL_LVAL) != 0u);\n                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(vtop)));\n                            mc += need_ld;',
             '                            const uint32_t need_ld = (uint32_t)(is_arrow && (vtop & BUSTER_WF_VAL_LVAL) != 0u);\n                            m0_dbg_set_pos(eng, mc, vtop_pos);\n                            wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(vtop)));\n                            mc += need_ld;\n                            vtop_pos = eng->tok_pos[p + 1u];'),
            ('pop otop_pos 2b',
             '                    if ((d_osp & 0x3fu) != 0u)\n                    {\n                        d_osp -= 1u;\n                        otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n                    }\n                    else\n                    {\n                        otop = 0u;\n                    }',
             '                    const uint32_t op_pos = otop_pos;\n                    if ((d_osp & 0x3fu) != 0u)\n                    {\n                        d_osp -= 1u;\n                        otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n                        otop_pos = eng->expr_ostk_pos[sb + (d_osp & 0x3fu)];\n                    }\n                    else\n                    {\n                        otop = 0u;\n                    }'),
            ('assign pos 2b',
             '                                wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n                                mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);\n                                if (!l_is_reg)',
             '                                m0_dbg_set_pos(eng, mc, vtop_pos);\n                                wf_store_mop32(eng, mc, load_lo | ((uint32_t)sreg_v << 8) | ((rv_lo & 15u) << 12), (uint32_t)(rv >> 32));\n                                mc += (uint32_t)((rv_lo & 0x3fu) != (uint32_t)sreg_v);\n                                m0_dbg_set_pos(eng, mc, op_pos); vtop_pos = op_pos;\n                                if (!l_is_reg)'),
            ('binop pos 2b',
             '                            wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n                            mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));\n                            const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];',
             '                            m0_dbg_set_pos(eng, mc, eng->expr_vstk_pos[sb + vsp]);\n                            wf_store_mop32(eng, mc, wf_load_mop_lut[(((lv_lo >> 4) & 3u) << 3) | l_tcls] | ((uint32_t)target_reg << 8) | ((lv_lo & 15u) << 12), (uint32_t)(lv >> 32));\n                            mc += (uint32_t)(!cmp_reg_lv && ((lv_lo & 0x3fu) != (uint32_t)target_reg));\n                            m0_dbg_set_pos(eng, mc, op_pos); vtop_pos = op_pos;\n                            const uint8_t cc = wf_cc_lut[((l_eff | r_eff) >> 2) & 1u][(op_idx - 3u) & 7u];'),
            ('push vstk_pos 2b',
             '                eng->expr_vstk[sb + vsp++] = vtop;\n                if (otop != 0u)\n                {\n                    eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n                    d_osp += 1u;\n                }\n#endif\n                otop = push_op & ~UINT32_C(0x8000);',
             '                eng->expr_vstk_pos[sb + vsp] = vtop_pos;\n                eng->expr_vstk[sb + vsp++] = vtop;\n                if (otop != 0u)\n                {\n                    eng->expr_ostk[sb + (d_osp & 0x3fu)] = otop;\n                    eng->expr_ostk_pos[sb + (d_osp & 0x3fu)] = otop_pos;\n                    d_osp += 1u;\n                }\n                otop_pos = eng->tok_pos[p - 1u];\n#endif\n                otop = push_op & ~UINT32_C(0x8000);'),
        ])

    patch_file(os.path.join(cdir, 'lower.c'), lower_hunks)


def apply_rec_vars(cdir):
    with open(os.path.join(cdir, 'm0_hold3.h'), 'w') as f:
        f.write(HOLD3_HEADER)
    patch_file(os.path.join(cdir, 'engine.h'), [
        ('include m0_hold3.h', '#include <stdint.h>\n', '#include <stdint.h>\n#include "m0_hold3.h"\n'),
        ('WfEngine rec_buf', '    uint32_t* lazy_tok_d;\n', '    uint32_t* lazy_tok_d;\n    M0RecBuf* m0_rec;\n    volatile uint32_t m0_sink;\n'),
    ])
    patch_file(os.path.join(cdir, 'unit.c'), [
        ('alloc m0_rec',
         '        eng->lazy_tok_d = (uint32_t*)wf_slab_alloc(tab_s, (uint64_t)(eng->lazy_tok_cap + 64u) * sizeof(uint32_t), 64u);\n',
         '        eng->lazy_tok_d = (uint32_t*)wf_slab_alloc(tab_s, (uint64_t)(eng->lazy_tok_cap + 64u) * sizeof(uint32_t), 64u);\n'
         '        eng->m0_rec = (M0RecBuf*)wf_slab_alloc(s, sizeof(M0RecBuf), 64u);\n'),
        ('reset m0_rec',
         'static void wf_prepare_unit_cold(WfEngine* eng)\n{\n',
         'static void wf_prepare_unit_cold(WfEngine* eng)\n{\n    if (eng->m0_rec != NULL) eng->m0_rec->ev_n = 0u;\n'),
    ])
    patch_file(os.path.join(cdir, 'lower.c'), [
        ('rec locals + scopes',
         '    eng->binds[ident_id] = nb;\n}\n\nstatic inline __attribute__((always_inline)) void wf_bind_pop_to(WfEngine* eng, uint32_t mark)\n{\n    uint32_t uc = eng->undo_count;\n    if (uc > mark)',
         '    eng->binds[ident_id] = nb;\n'
         '    if (wf_bind_is_local_reg(nb) || wf_bind_is_local_stack(nb))\n'
         '    {\n'
         '        M0RecBuf* const rb = eng->m0_rec;\n'
         '        m0_rec_mark_ty(rb, wf_val_type(nb), code);\n'
         '        const uint32_t k = wf_bind_is_local_reg(nb) ? 3u : 4u;\n'
         '        const uint32_t h = wf_bind_is_local_reg(nb) ? wf_val_reg(nb) : ((uint32_t)(wf_val_disp(nb) - 16) & 0x1fffffu);\n'
         '        m0_rec_ev(rb, k, ident_id, 0u, h, eng->text_used, eng->text_used, eng->text_used + 32u);\n'
         '    }\n'
         '}\n\nstatic inline __attribute__((always_inline)) void wf_bind_pop_to(WfEngine* eng, uint32_t mark)\n{\n'
         '    uint32_t uc = eng->undo_count;\n'
         '    if (uc > mark && mark > 0u) { m0_rec_ev(eng->m0_rec, 5u, 0u, 0u, 0u, eng->text_used, eng->text_used, eng->text_used + 32u); m0_rec_ev(eng->m0_rec, 6u, 0u, 0u, 0u, 0u, 0u, 0u); }\n'
         '    if (uc > mark)'),
        ('rec fn',
         '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n',
         '    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;\n'
         '    m0_rec_mark_ty(eng->m0_rec, ret_type, 0u);\n'
         '    m0_rec_ev(eng->m0_rec, 7u, fn_id, 0u, 0u, eng->text_used, eng->text_used, eng->text_used + 64u);\n'),
        ('rec fast params',
         '                wf_store_mop32(eng, mc++, mop | ((uint32_t)preg << 8) | ((uint32_t)in_r << 12), 0u);\n'
         '                binds[pid] = wf_bind_local_reg(preg, pty);\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                next_slot -= 8;\n'
         '                wf_store_mop32(eng, mc++, WF_MOP_STORE_DISP | (3u << 6) | ((uint32_t)in_r << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)next_slot);\n'
         '                binds[pid] = wf_bind_local_stack(next_slot, pty);\n'
         '            }',
         '                wf_store_mop32(eng, mc++, mop | ((uint32_t)preg << 8) | ((uint32_t)in_r << 12), 0u);\n'
         '                binds[pid] = wf_bind_local_reg(preg, pty);\n'
         '                m0_rec_mark_ty(eng->m0_rec, pty, (uint32_t)(param_ids[a] >> BUSTER_WF_PARAM_CODE_SHIFT));\n'
         '                m0_rec_ev(eng->m0_rec, 0u, pid, 0u, (uint32_t)(next_callee - 1u) | (a << 8), eng->text_used, eng->text_used + 8u, eng->text_used + 64u);\n'
         '            }\n'
         '            else\n'
         '            {\n'
         '                next_slot -= 8;\n'
         '                wf_store_mop32(eng, mc++, WF_MOP_STORE_DISP | (3u << 6) | ((uint32_t)in_r << 8) | ((uint32_t)WF_REG_RBP << 12), (uint32_t)next_slot);\n'
         '                binds[pid] = wf_bind_local_stack(next_slot, pty);\n'
         '                m0_rec_mark_ty(eng->m0_rec, pty, (uint32_t)(param_ids[a] >> BUSTER_WF_PARAM_CODE_SHIFT));\n'
         '                m0_rec_ev(eng->m0_rec, 1u, pid, 0u, ((uint32_t)(next_slot - 16) & 0x1fffffu) | (a << 24), eng->text_used, eng->text_used + 8u, eng->text_used + 64u);\n'
         '            }'),
        ('rec fn close',
         '    eng->mop_count = emc + 3u + ep_callee;\n    if (BUSTER_UNLIKELY(eng->fn_local_align != 0u))',
         '    m0_rec_ev(eng->m0_rec, 6u, 0u, 0u, 0u, 0u, 0u, 0u);\n'
         '    eng->m0_sink += eng->m0_rec->ev_n;\n'
         '    eng->mop_count = emc + 3u + ep_callee;\n    if (BUSTER_UNLIKELY(eng->fn_local_align != 0u))'),
    ])


def apply_extra_write(root, fresh_map):
    cdir = os.path.join(root, 'src', 'buster', 'compiler')
    adir = os.path.join(root, 'src', 'buster', 'app')
    # Appends M0_EXTRA_BYTES (default 1280000) of non-zero debug payload:
    # - On existing mapped file: ensures mapping covers elf_out_size + extra, copies payload into mapping.
    # - On new file (writev path): appends payload as direct iovec span (zero copy into elf_slab_out!).
    # - If fresh_map=True: also passes allow_fresh=true in app/cc.c!
    patch_file(os.path.join(cdir, 'engine.h'), [
        ('extra write fields',
         '    uint32_t* lazy_tok_d;\n',
         '    uint32_t* lazy_tok_d;\n    uint8_t* m0_dbg_buf;\n    uint32_t m0_dbg_len;\n    uint8_t m0_alloc_only;\n'),
    ])
    patch_file(os.path.join(cdir, 'unit.c'), [
        ('alloc m0_dbg_buf',
         '        eng->lazy_tok_d = (uint32_t*)wf_slab_alloc(tab_s, (uint64_t)(eng->lazy_tok_cap + 64u) * sizeof(uint32_t), 64u);\n',
         '        eng->lazy_tok_d = (uint32_t*)wf_slab_alloc(tab_s, (uint64_t)(eng->lazy_tok_cap + 64u) * sizeof(uint32_t), 64u);\n'
         '#ifndef M0_EXTRA_BYTES\n#define M0_EXTRA_BYTES 0u\n#endif\n'
         '#ifndef M0_ALLOC_ONLY\n#define M0_ALLOC_ONLY 0u\n#endif\n'
         '        eng->m0_alloc_only = (uint8_t)(M0_ALLOC_ONLY);\n'
         '        eng->m0_dbg_len = (uint32_t)(M0_EXTRA_BYTES);\n'
         '        if (eng->m0_dbg_len != 0u)\n'
         '        {\n'
         '            eng->m0_dbg_buf = (uint8_t*)wf_slab_alloc(s, (uint64_t)eng->m0_dbg_len + 64u, 64u);\n'
         '            if (eng->m0_dbg_buf != NULL) memset(eng->m0_dbg_buf, 0x5a, eng->m0_dbg_len);\n'
         '        }\n'),
        ('direct writev append m0_dbg_buf',
         '                if (cursor < eng->elf_out_size)\n'
         '                {\n'
         '                    vec[nvec].iov_base = eng->elf_out + cursor;\n'
         '                    vec[nvec].iov_len = eng->elf_out_size - cursor;\n'
         '                    nvec += 1u;\n'
         '                }',
         '                if (cursor < eng->elf_out_size)\n'
         '                {\n'
         '                    vec[nvec].iov_base = eng->elf_out + cursor;\n'
         '                    vec[nvec].iov_len = eng->elf_out_size - cursor;\n'
         '                    nvec += 1u;\n'
         '                }\n'
         '                if (!eng->m0_alloc_only && eng->m0_dbg_len != 0u && eng->m0_dbg_buf != NULL)\n'
         '                {\n'
         '                    vec[nvec].iov_base = eng->m0_dbg_buf;\n'
         '                    vec[nvec].iov_len = eng->m0_dbg_len;\n'
         '                    nvec += 1u;\n'
         '                }'),
        ('vec cap 8',
         '                struct iovec vec[7];',
         '                struct iovec vec[8];'),
        ('writev fallback non-direct',
         '            while (ok && sent < eng->elf_out_size)\n',
         '            if (ok && sent == 0u && !eng->m0_alloc_only && eng->m0_dbg_len != 0u && eng->m0_dbg_buf != NULL)\n'
         '            {\n'
         '                struct iovec v2[2] = { { eng->elf_out, eng->elf_out_size }, { eng->m0_dbg_buf, eng->m0_dbg_len } };\n'
         '                const long w2 = wf_sys_writev_raw(fd, v2, 2);\n'
         '                ok = (w2 == (long)(eng->elf_out_size + eng->m0_dbg_len));\n'
         '                sent = eng->elf_out_size;\n'
         '            }\n'
         '            while (ok && sent < eng->elf_out_size)\n'),
    ])
    patch_file(os.path.join(cdir, 'encode.c'), [
        ('non-const total_size',
         '                const uint32_t total_size = shdr_off + sh_count * (uint32_t)sizeof(Elf64_Shdr);\n',
         '                uint32_t total_size = shdr_off + sh_count * (uint32_t)sizeof(Elf64_Shdr);\n'),
        ('mapped elf append m0_dbg_buf',
         '                    eng->elf_out_size = total_size;\n',
         '                    if (!eng->m0_alloc_only && eng->elf_map != NULL && eng->m0_dbg_len != 0u && eng->m0_dbg_buf != NULL)\n'
         '                    {\n'
         '                        if (wf_elf_map_ensure_cold(eng, total_size + eng->m0_dbg_len, BUSTER_WF_MMAP_POP_CHUNK))\n'
         '                        {\n'
         '                            memcpy(eng->elf_out + total_size, eng->m0_dbg_buf, eng->m0_dbg_len);\n'
         '                            total_size += eng->m0_dbg_len;\n'
         '                        }\n'
         '                    }\n'
         '                    eng->elf_out_size = total_size;\n'),
    ])
    if fresh_map:
        patch_file(os.path.join(adir, 'cc.c'), [
            ('allow_fresh true on large single',
             '                            (void)wf_elf_map_begin_cold(&eng, dst_o, init_res, is_unity, true, fallback_huge);\n',
             '                            (void)wf_elf_map_begin_cold(&eng, dst_o, init_res, true, true, fallback_huge);\n'),
        ])


def main():
    root = sys.argv[1]
    mode = sys.argv[2]
    cdir = os.path.join(root, 'src', 'buster', 'compiler')
    if mode in ('pos_nl', 'mop_2a', 'mop_2b'):
        apply_pos_nl(cdir, mode)
    elif mode == 'rec_vars':
        apply_rec_vars(cdir)
    elif mode == 'write_iovec':
        apply_extra_write(root, False)
    elif mode == 'write_fresh':
        apply_extra_write(root, True)
    else:
        raise RuntimeError(f'unknown mode {mode}')
    print(f'MODE {mode} APPLIED SUCCESSFULLY')


if __name__ == '__main__':
    main()
