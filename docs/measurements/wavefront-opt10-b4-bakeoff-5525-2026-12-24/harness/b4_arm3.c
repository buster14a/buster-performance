// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Bake-Off B4 (#5525 Opt-10.2) — Arm 3: Standalone 64-wide columnar 8-bit SoA SIMD encoder (K-Enc architecture).
//
// Processes 64 instructions per iteration in 8-bit byte columns (7 head ZMMs + 2 mask ZMMs + 8 tail ZMMs = 1,088 B/64 ops):
//   - Single VPERMI2B table lookups across 64 instructions at once
//   - Zero upfront vector scan & zero blank copy: inline km_wide = (op >= 128) handled in-batch
//   - Zero tail reshuffling on scalar fast path: B4Insn's {disp, imm} qword goes straight into tail[0..7]
//   - Direct encode-only streaming without intermediate lane buffer
//   - Partial-batch trim in pack + gather-free Round 1 relaxation + nbr==0 bypass
#pragma once

#include "b4_tables.h"

#define B4_A3_BATCH 64u
#define B4_A3_LANE_COLS 9u   // 7 head byte columns (0..6) + m_lo (7) + m_hi (8)
#define B4_A3_LANE_BYTES 1088u // (9 + 8) * 64 B

typedef struct B4Arm3Work B4Arm3Work;
struct B4Arm3Work
{
    uint32_t cap;
    uint8_t* lanes;      // 1,088 B per 64-insn batch
    uint32_t* op_off;
    uint32_t* batch_br;
    uint64_t* batch_bm;
    uint64_t* batch_jm;
    uint64_t* batch_rm;
    uint32_t* br_op;
    int32_t* br_dist;
    int32_t* br_final;
    uint32_t* br_rank;
    uint32_t* br_grow;
    uint32_t* br_cum;
    uint64_t* br_long;
};

static bool b4_arm3_work_init(B4Arm3Work* w, uint32_t cap)
{
    const uint32_t batches = cap / B4_A3_BATCH + 4u;
    const uint32_t n = batches * B4_A3_BATCH;
    memset(w, 0, sizeof(*w));
    w->lanes = (uint8_t*)b4_alloc_aligned((size_t)batches * B4_A3_LANE_BYTES);
    w->op_off = (uint32_t*)b4_alloc_aligned(((size_t)n + 64u) * sizeof(uint32_t));
    w->batch_br = (uint32_t*)b4_alloc_aligned((size_t)batches * sizeof(uint32_t));
    w->batch_bm = (uint64_t*)b4_alloc_aligned((size_t)batches * sizeof(uint64_t));
    w->batch_jm = (uint64_t*)b4_alloc_aligned((size_t)batches * sizeof(uint64_t));
    w->batch_rm = (uint64_t*)b4_alloc_aligned((size_t)batches * sizeof(uint64_t));
    w->br_op = (uint32_t*)b4_alloc_aligned((size_t)n * sizeof(uint32_t));
    w->br_dist = (int32_t*)b4_alloc_aligned((size_t)n * sizeof(int32_t));
    w->br_final = (int32_t*)b4_alloc_aligned((size_t)n * sizeof(int32_t));
    w->br_rank = (uint32_t*)b4_alloc_aligned((size_t)n * sizeof(uint32_t));
    w->br_grow = (uint32_t*)b4_alloc_aligned((size_t)n * sizeof(uint32_t));
    w->br_cum = (uint32_t*)b4_alloc_aligned(((size_t)n + 64u) * sizeof(uint32_t));
    w->br_long = (uint64_t*)b4_alloc_aligned(((size_t)batches + 4u) * sizeof(uint64_t));
    const bool ok = w->lanes != NULL && w->op_off != NULL && w->batch_br != NULL && w->batch_bm != NULL &&
                    w->batch_jm != NULL && w->batch_rm != NULL && w->br_op != NULL && w->br_dist != NULL &&
                    w->br_final != NULL && w->br_rank != NULL && w->br_grow != NULL && w->br_cum != NULL &&
                    w->br_long != NULL;
    w->cap = ok ? cap : 0u;
    return ok;
}

static void b4_arm3_work_free(B4Arm3Work* w)
{
    free(w->lanes);
    free(w->op_off);
    free(w->batch_br);
    free(w->batch_bm);
    free(w->batch_jm);
    free(w->batch_rm);
    free(w->br_op);
    free(w->br_dist);
    free(w->br_final);
    free(w->br_rank);
    free(w->br_grow);
    free(w->br_cum);
    free(w->br_long);
    memset(w, 0, sizeof(*w));
}

// 8x8 qword transpose (from c_wavefront_opt_enc.c)
static inline __attribute__((always_inline)) void b4_a3_transpose(__m512i r[8])
{
    const __m512i a0 = _mm512_unpacklo_epi64(r[0], r[1]);
    const __m512i a1 = _mm512_unpackhi_epi64(r[0], r[1]);
    const __m512i a2 = _mm512_unpacklo_epi64(r[2], r[3]);
    const __m512i a3 = _mm512_unpackhi_epi64(r[2], r[3]);
    const __m512i a4 = _mm512_unpacklo_epi64(r[4], r[5]);
    const __m512i a5 = _mm512_unpackhi_epi64(r[4], r[5]);
    const __m512i a6 = _mm512_unpacklo_epi64(r[6], r[7]);
    const __m512i a7 = _mm512_unpackhi_epi64(r[6], r[7]);
    const __m512i b0 = _mm512_shuffle_i64x2(a0, a2, 0x88);
    const __m512i b1 = _mm512_shuffle_i64x2(a1, a3, 0x88);
    const __m512i b2 = _mm512_shuffle_i64x2(a0, a2, 0xDD);
    const __m512i b3 = _mm512_shuffle_i64x2(a1, a3, 0xDD);
    const __m512i b4 = _mm512_shuffle_i64x2(a4, a6, 0x88);
    const __m512i b5 = _mm512_shuffle_i64x2(a5, a7, 0x88);
    const __m512i b6 = _mm512_shuffle_i64x2(a4, a6, 0xDD);
    const __m512i b7 = _mm512_shuffle_i64x2(a5, a7, 0xDD);
    r[0] = _mm512_shuffle_i64x2(b0, b4, 0x88);
    r[1] = _mm512_shuffle_i64x2(b1, b5, 0x88);
    r[2] = _mm512_shuffle_i64x2(b2, b6, 0x88);
    r[3] = _mm512_shuffle_i64x2(b3, b7, 0x88);
    r[4] = _mm512_shuffle_i64x2(b0, b4, 0xDD);
    r[5] = _mm512_shuffle_i64x2(b1, b5, 0xDD);
    r[6] = _mm512_shuffle_i64x2(b2, b6, 0xDD);
    r[7] = _mm512_shuffle_i64x2(b3, b7, 0xDD);
}

static inline __attribute__((always_inline)) __mmask64 b4_a3_mask4(__mmask16 k0, __mmask16 k1, __mmask16 k2, __mmask16 k3)
{
    return _mm512_kunpackd((__mmask64)_mm512_kunpackw((__mmask32)k3, (__mmask32)k2),
                           (__mmask64)_mm512_kunpackw((__mmask32)k1, (__mmask32)k0));
}

static inline __attribute__((always_inline)) __mmask64 b4_a3_fits8(const __m512i v[4])
{
    const __m512i bias = _mm512_set1_epi32(128);
    const __m512i limit = _mm512_set1_epi32(256);
    return b4_a3_mask4(_mm512_cmplt_epu32_mask(_mm512_add_epi32(v[0], bias), limit),
                       _mm512_cmplt_epu32_mask(_mm512_add_epi32(v[1], bias), limit),
                       _mm512_cmplt_epu32_mask(_mm512_add_epi32(v[2], bias), limit),
                       _mm512_cmplt_epu32_mask(_mm512_add_epi32(v[3], bias), limit));
}

static inline __attribute__((always_inline)) __m512i b4_a3_lut128(const uint8_t* tbl, __m512i idx)
{
    return _mm512_permutex2var_epi8(_mm512_load_si512((const void*)tbl), idx, _mm512_load_si512((const void*)(tbl + 64)));
}

static inline __attribute__((always_inline)) __m512i b4_m8_andz(__mmask64 k, __m512i a, __m512i b)
{
    return _mm512_maskz_mov_epi8(k, _mm512_and_si512(a, b));
}

// 64-wide Part 3 (op >= 128) EVEX/VEX/legacy columnar encoder (in-batch cold helper: zero upfront scan!)
static __attribute__((noinline)) void b4_a3_encode_wide64(
    const __m512i col[8], const __m512i disp[4], __mmask64 k_wide,
    __m512i head[7], __m512i* io_mlo, __m512i* io_mhi, __m512i tail[8], uint64_t* io_rm)
{
    const __m512i zero = _mm512_setzero_si512();
    const __m512i b01 = _mm512_set1_epi8(0x01);
    const __m512i b02 = _mm512_set1_epi8(0x02);
    const __m512i b03 = _mm512_set1_epi8(0x03);
    const __m512i b04 = _mm512_set1_epi8(0x04);
    const __m512i b05 = _mm512_set1_epi8(0x05);
    const __m512i b07 = _mm512_set1_epi8(0x07);
    const __m512i b08 = _mm512_set1_epi8(0x08);
    const __m512i b0f = _mm512_set1_epi8(0x0F);
    const __m512i b10 = _mm512_set1_epi8(0x10);
    const __m512i b20 = _mm512_set1_epi8(0x20);
    const __m512i b40 = _mm512_set1_epi8(0x40);
    const __m512i b80 = _mm512_set1_epi8((char)0x80);
    const __m512i bc0 = _mm512_set1_epi8((char)0xC0);

    const __m512i wop = _mm512_and_si512(_mm512_sub_epi8(col[0], b80), _mm512_set1_epi8(63));
    const __m512i opbyte = _mm512_permutexvar_epi8(wop, _mm512_load_si512((const void*)wf_wenc_tbl_op));
    const __m512i enc = _mm512_permutexvar_epi8(wop, _mm512_load_si512((const void*)wf_wenc_tbl_enc));
    const __m512i dmeta = _mm512_permutexvar_epi8(wop, _mm512_load_si512((const void*)wf_wenc_tbl_disp));

    // col[1]=vl_mask, col[2]=mode_scale, col[3]=imm8, col[4]=dst, col[5]=rm, col[6]=idx, col[7]=vvvv
    const __m512i vl = _mm512_and_si512(col[1], b03);
    const __m512i kmask = _mm512_and_si512(_mm512_srli_epi16(col[1], 2), b07);
    const __mmask64 k_zero = _mm512_test_epi8_mask(col[1], b20);
    const __mmask64 k_bcast = _mm512_test_epi8_mask(col[1], b40);
    const __mmask64 k_force32 = _mm512_movepi8_mask(col[1]);
    const __m512i mode = _mm512_and_si512(col[2], b07);
    const __m512i scale = _mm512_and_si512(_mm512_srli_epi16(col[2], 3), b03);
    const __mmask64 k_reloc = _mm512_mask_test_epi8_mask(k_wide, col[2], b20);
    const __m512i imm8 = col[3];

    const __m512i dst = _mm512_and_si512(col[4], _mm512_set1_epi8(31));
    const __m512i rm = _mm512_and_si512(col[5], _mm512_set1_epi8(31));
    const __m512i idx = _mm512_and_si512(col[6], b0f);

    const __m512i rext = _mm512_and_si512(_mm512_srli_epi16(dmeta, 3), b03);
    const __mmask64 k_rext = _mm512_test_epi8_mask(rext, b03);
    const __m512i vvvv = _mm512_mask_mov_epi8(_mm512_and_si512(col[7], _mm512_set1_epi8(31)), k_rext, dst);
    const __m512i reg = _mm512_mask_mov_epi8(_mm512_mask_mov_epi8(dst, _mm512_cmpeq_epi8_mask(rext, b01), b01),
                                             _mm512_cmpeq_epi8_mask(rext, b02), b03);

    const __mmask64 k_mbase = _mm512_cmpeq_epi8_mask(mode, b01);
    const __mmask64 k_mbidx = _mm512_cmpeq_epi8_mask(mode, b02);
    const __mmask64 k_midx = _mm512_cmpeq_epi8_mask(mode, b03);
    const __mmask64 k_mabs = _mm512_cmpeq_epi8_mask(mode, b04);
    const __mmask64 k_mrip = _mm512_cmpeq_epi8_mask(mode, b05);
    const __mmask64 k_disp_var = k_mbase | k_mbidx;
    const __mmask64 k_disp32_only = k_midx | k_mabs | k_mrip;
    const __mmask64 k_no_mrm = _mm512_movepi8_mask(dmeta);
    const __mmask64 k_mreg = _mm512_cmpeq_epi8_mask(mode, zero) & ~k_no_mrm;

    // EVEX disp8*N scaling across 4 x 16 dword chunks
    const __m512i tmode = _mm512_and_si512(dmeta, b07);
    __m512i sh = zero;
    sh = _mm512_mask_mov_epi8(sh, _mm512_cmpeq_epi8_mask(tmode, b01), b02);
    sh = _mm512_mask_mov_epi8(sh, _mm512_cmpeq_epi8_mask(tmode, b02), b03);
    sh = _mm512_mask_mov_epi8(sh, _mm512_cmpge_epu8_mask(tmode, b03), _mm512_add_epi8(b04, vl));
    sh = _mm512_mask_mov_epi8(sh, k_bcast & _mm512_cmpeq_epi8_mask(tmode, b04), b02);
    sh = _mm512_mask_mov_epi8(sh, k_bcast & _mm512_cmpeq_epi8_mask(tmode, b05), b03);

    __m128i sh_q[4] = {
        _mm512_castsi512_si128(sh),
        _mm512_extracti32x4_epi32(sh, 1),
        _mm512_extracti32x4_epi32(sh, 2),
        _mm512_extracti32x4_epi32(sh, 3),
    };
    __m128i im_q[4] = {
        _mm512_castsi512_si128(imm8),
        _mm512_extracti32x4_epi32(imm8, 1),
        _mm512_extracti32x4_epi32(imm8, 2),
        _mm512_extracti32x4_epi32(imm8, 3),
    };
    __mmask16 kd8_q[4];
    __mmask16 kdz_q[4];
    __m512i vd_q[4];
    __m512i vq8_q[4];
    const __m512i ilo_d = _mm512_setr_epi32(0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23);
    const __m512i ihi_d = _mm512_setr_epi32(8, 24, 9, 25, 10, 26, 11, 27, 12, 28, 13, 29, 14, 30, 15, 31);
    for (uint32_t q = 0u; q < 4u; q += 1u)
    {
        const __mmask16 kr = (__mmask16)(k_reloc >> (q * 16u));
        const __m512i vd = _mm512_maskz_mov_epi32(_knot_mask16(kr), disp[q]);
        const __m512i vsh = _mm512_cvtepu8_epi32(sh_q[q]);
        const __m512i vq = _mm512_srav_epi32(vd, vsh);
        const __m512i vq8 = _mm512_srai_epi32(_mm512_slli_epi32(vq, 24), 24);
        kd8_q[q] = _mm512_cmpeq_epi32_mask(_mm512_sllv_epi32(vq8, vsh), vd);
        kdz_q[q] = _mm512_testn_epi32_mask(vd, vd);
        vd_q[q] = vd;
        vq8_q[q] = vq8;
    }
    const __mmask64 k_d8_exact = b4_a3_mask4(kd8_q[0], kd8_q[1], kd8_q[2], kd8_q[3]) & k_disp_var;
    const __mmask64 k_disp_zero = b4_a3_mask4(kdz_q[0], kdz_q[1], kdz_q[2], kdz_q[3]) & k_disp_var;
    const __mmask64 k_rm5 = _mm512_mask_cmpeq_epi8_mask(k_disp_var, _mm512_and_si512(rm, b07), b05);
    const __mmask64 k_d0 = k_disp_zero & ~(k_rm5 | k_force32);
    const __mmask64 k_d8 = k_d8_exact & ~(k_d0 | k_force32);
    const __mmask64 k_d32 = k_disp32_only | (k_disp_var & ~(k_d0 | k_d8));

    // Write scaled disp (ONLY when k_d8 is set, preserving unscaled disp32 on k_force32!) + imm8 into tail[0..7]!
    for (uint32_t q = 0u; q < 4u; q += 1u)
    {
        const __mmask16 kw = (__mmask16)(k_wide >> (q * 16u));
        if (kw != 0u)
        {
            const __mmask16 kd8 = (__mmask16)(k_d8 >> (q * 16u));
            const __m512i ds = _mm512_mask_mov_epi32(vd_q[q], kd8, vq8_q[q]);
            const __m512i vim = _mm512_cvtepu8_epi32(im_q[q]);
            const __m512i tw0 = _mm512_permutex2var_epi32(ds, ilo_d, vim);
            const __m512i tw1 = _mm512_permutex2var_epi32(ds, ihi_d, vim);
            tail[2u * q] = _mm512_mask_mov_epi64(tail[2u * q], (__mmask8)kw, tw0);
            tail[2u * q + 1u] = _mm512_mask_mov_epi64(tail[2u * q + 1u], (__mmask8)(kw >> 8), tw1);
        }
    }

    // ModRM & SIB
    const __mmask64 k_base_rm4 = _mm512_mask_cmpeq_epi8_mask(k_mbase, _mm512_and_si512(rm, b07), b04);
    const __mmask64 k_has_sib = k_base_rm4 | k_mbidx | k_midx | k_mabs;
    const __m512i sib_si = _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(scale, 6), bc0),
                                           _mm512_and_si512(_mm512_slli_epi16(idx, 3), _mm512_set1_epi8(0x38)));
    __m512i sib = _mm512_set1_epi8(0x24);
    sib = _mm512_mask_add_epi8(sib, k_mbidx, sib_si, _mm512_and_si512(rm, b07));
    sib = _mm512_mask_add_epi8(sib, k_midx, sib_si, b05);
    sib = _mm512_mask_mov_epi8(sib, k_mabs, _mm512_set1_epi8(0x25));

    __m512i mod = zero;
    mod = _mm512_mask_mov_epi8(mod, k_mreg, bc0);
    mod = _mm512_mask_mov_epi8(mod, k_d8, b40);
    mod = _mm512_mask_mov_epi8(mod, k_d32 & k_disp_var, b80);
    __m512i mrm_rm = _mm512_and_si512(rm, b07);
    mrm_rm = _mm512_mask_mov_epi8(mrm_rm, k_has_sib, b04);
    mrm_rm = _mm512_mask_mov_epi8(mrm_rm, k_mrip, b05);
    const __m512i modrm = _mm512_ternarylogic_epi32(mod, _mm512_and_si512(_mm512_slli_epi16(reg, 3), _mm512_set1_epi8(0x38)), mrm_rm, 0xFE);

    // Kind / mm / pp / w / imm
    const __m512i kind = _mm512_and_si512(enc, b03);
    const __mmask64 k_evex = _mm512_cmpeq_epi8_mask(kind, b01);
    const __mmask64 k_vex = _mm512_cmpeq_epi8_mask(kind, b02);
    const __mmask64 k_leg = _mm512_cmpeq_epi8_mask(kind, b03);
    const __mmask64 k_none = _mm512_cmpeq_epi8_mask(kind, zero);
    const __mmask64 k_nop = _mm512_cmpeq_epi8_mask(wop, zero);
    const __m512i mm = _mm512_and_si512(_mm512_srli_epi16(enc, 2), b03);
    const __m512i pp = _mm512_and_si512(_mm512_srli_epi16(enc, 4), b03);
    const __m512i vw = _mm512_and_si512(_mm512_srli_epi16(enc, 6), b01);
    const __mmask64 k_imm = _mm512_movepi8_mask(enc);

    // Register high bits
    const __m512i b_r = _mm512_and_si512(_mm512_srli_epi16(reg, 3), b01);
    const __m512i b_rp = _mm512_and_si512(_mm512_srli_epi16(reg, 4), b01);
    const __mmask64 k_has_base = k_mreg | k_disp_var;
    const __m512i b_b = b4_m8_andz(k_has_base, _mm512_srli_epi16(rm, 3), b01);
    const __m512i b_rm4 = b4_m8_andz(k_mreg, _mm512_srli_epi16(rm, 4), b01);
    const __m512i b_x = _mm512_or_si512(b4_m8_andz(k_mbidx | k_midx, _mm512_srli_epi16(idx, 3), b01), b_rm4);
    const __mmask64 k_use_v = _mm512_test_epi8_mask(dmeta, b20);
    const __m512i v4 = b4_m8_andz(k_use_v, vvvv, b0f);
    const __m512i b_vp = b4_m8_andz(k_use_v, _mm512_srli_epi16(vvvv, 4), b01);

    // EVEX: col0=0x62, col1=p0, col2=p1, col3=p2
    const __m512i inv_rxb = _mm512_xor_si512(
        _mm512_or_si512(_mm512_slli_epi16(b_r, 7), _mm512_or_si512(_mm512_slli_epi16(b_x, 6), _mm512_slli_epi16(b_b, 5))),
        _mm512_set1_epi8((char)0xE0));
    const __m512i ev_p0 = _mm512_or_si512(inv_rxb, _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(_mm512_xor_si512(b_rp, b01), 4), b10), mm));
    const __m512i ev_p1 = _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(vw, 7), b80),
                          _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(_mm512_xor_si512(v4, b0f), 3), _mm512_set1_epi8(0x78)), _mm512_or_si512(b04, pp)));
    const __m512i ev_p2 = _mm512_or_si512(_mm512_maskz_mov_epi8(k_zero, b80),
                          _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(vl, 5), _mm512_set1_epi8(0x60)),
                          _mm512_or_si512(_mm512_maskz_mov_epi8(k_bcast, b10),
                          _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(_mm512_xor_si512(b_vp, b01), 3), b08), kmask))));

    // VEX2/VEX3
    const __mmask64 k_vex2 = k_vex & _mm512_cmpeq_epi8_mask(mm, b01) & _mm512_testn_epi8_mask(_mm512_or_si512(vw, _mm512_or_si512(b_x, b_b)), b01);
    const __m512i vl_vex = b4_m8_andz(_mm512_test_epi8_mask(dmeta, b40), vl, b01);
    const __m512i vx_p0 = _mm512_or_si512(inv_rxb, mm);
    const __m512i vx_p1 = _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(vw, 7), b80),
                          _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(_mm512_xor_si512(v4, b0f), 3), _mm512_set1_epi8(0x78)),
                          _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(vl_vex, 2), b04), pp)));
    const __m512i vx2_b = _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(_mm512_xor_si512(b_r, b01), 7), b80),
                          _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(_mm512_xor_si512(v4, b0f), 3), _mm512_set1_epi8(0x78)),
                          _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(vl_vex, 2), b04), pp)));

    // Legacy
    const __m512i pf_lut = _mm512_broadcast_i32x4(_mm_setr_epi8(0, 0x66, (char)0xF3, (char)0xF2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0));
    const __m512i l_pf = _mm512_shuffle_epi8(pf_lut, pp);
    const __m512i l_rex_bits = _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(vw, 3), b08),
                               _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(b_r, 2), b04),
                               _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(b_x, 1), b02), b_b)));
    const __mmask64 k_lpf = k_leg & _mm512_test_epi8_mask(pp, b03);
    const __mmask64 k_lrex = k_leg & _mm512_test_epi8_mask(l_rex_bits, b0f);
    const __mmask64 k_l0f = k_leg & _mm512_test_epi8_mask(mm, b03);
    const __mmask64 k_l38 = k_leg & _mm512_cmpeq_epi8_mask(mm, b02);
    const __mmask64 k_l3a = k_leg & _mm512_cmpeq_epi8_mask(mm, b03);

    const __m512i c0_w = _mm512_mask_mov_epi8(l_pf, k_evex, _mm512_set1_epi8(0x62));
    __m512i c1_w = _mm512_or_si512(l_rex_bits, b40);
    c1_w = _mm512_mask_mov_epi8(c1_w, k_vex, _mm512_set1_epi8((char)0xC4));
    c1_w = _mm512_mask_mov_epi8(c1_w, k_evex, ev_p0);
    __m512i c2_w = b0f;
    c2_w = _mm512_mask_mov_epi8(c2_w, k_vex, vx_p0);
    c2_w = _mm512_mask_mov_epi8(c2_w, k_vex2, _mm512_set1_epi8((char)0xC5));
    c2_w = _mm512_mask_mov_epi8(c2_w, k_evex, ev_p1);
    __m512i c3_w = _mm512_mask_mov_epi8(_mm512_set1_epi8(0x3A), k_l38, _mm512_set1_epi8(0x38));
    c3_w = _mm512_mask_mov_epi8(c3_w, k_vex, vx_p1);
    c3_w = _mm512_mask_mov_epi8(c3_w, k_vex2, vx2_b);
    c3_w = _mm512_mask_mov_epi8(c3_w, k_evex, ev_p2);

    __m512i ml = _mm512_maskz_mov_epi8(~k_nop, b10);
    ml = _mm512_mask_add_epi8(ml, k_evex, ml, b0f);
    ml = _mm512_mask_add_epi8(ml, k_vex & ~k_vex2, ml, _mm512_set1_epi8(0x0E));
    ml = _mm512_mask_add_epi8(ml, k_vex2, ml, _mm512_set1_epi8(0x0C));
    ml = _mm512_mask_add_epi8(ml, k_lpf, ml, b01);
    ml = _mm512_mask_add_epi8(ml, k_lrex, ml, b02);
    ml = _mm512_mask_add_epi8(ml, k_l0f, ml, b04);
    ml = _mm512_mask_add_epi8(ml, k_l38 | k_l3a, ml, b08);
    ml = _mm512_mask_add_epi8(ml, ~k_no_mrm & ~k_none, ml, b20);
    ml = _mm512_mask_add_epi8(ml, k_has_sib, ml, b40);
    __m512i mh = _mm512_maskz_mov_epi8(k_d8, b01);
    mh = _mm512_mask_mov_epi8(mh, k_d32, b0f);
    mh = _mm512_mask_add_epi8(mh, k_imm, mh, b10);
    mh = _mm512_maskz_mov_epi8(~k_nop, mh);

    head[0] = _mm512_mask_mov_epi8(head[0], k_wide, c0_w);
    head[1] = _mm512_mask_mov_epi8(head[1], k_wide, c1_w);
    head[2] = _mm512_mask_mov_epi8(head[2], k_wide, c2_w);
    head[3] = _mm512_mask_mov_epi8(head[3], k_wide, c3_w);
    head[4] = _mm512_mask_mov_epi8(head[4], k_wide, opbyte);
    head[5] = _mm512_mask_mov_epi8(head[5], k_wide, modrm);
    head[6] = _mm512_mask_mov_epi8(head[6], k_wide, sib);
    *io_mlo = _mm512_mask_mov_epi8(*io_mlo, k_wide, ml);
    *io_mhi = _mm512_mask_mov_epi8(*io_mhi, k_wide, mh);
    *io_rm |= (uint64_t)k_reloc;
}

static __attribute__((noinline)) void b4_arm3_lanes(const B4Job* job, B4Arm3Work* w, B4Result* res)
{
    const uint32_t n = job->insn_count;
    const bool relax = job->relax;
    uint32_t* const restrict op_off = w->op_off;

    const __m512i columns = _mm512_set_epi8(
        119, 103, 87, 71, 55, 39, 23, 7, 118, 102, 86, 70, 54, 38, 22, 6,
        117, 101, 85, 69, 53, 37, 21, 5, 116, 100, 84, 68, 52, 36, 20, 4,
        115, 99, 83, 67, 51, 35, 19, 3, 114, 98, 82, 66, 50, 34, 18, 2,
        113, 97, 81, 65, 49, 33, 17, 1, 112, 96, 80, 64, 48, 32, 16, 0);
    const __m512i odd64 = _mm512_setr_epi64(1, 3, 5, 7, 9, 11, 13, 15);
    const __m512i even32 = _mm512_setr_epi32(0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30);
    const __m512i odd32 = _mm512_setr_epi32(1, 3, 5, 7, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31);
    const __m512i lane_lo = _mm512_set_epi8(
        95, 94, 93, 92, 91, 90, 89, 88, 59, 51, 43, 35, 27, 19, 11, 3,
        87, 86, 85, 84, 83, 82, 81, 80, 58, 50, 42, 34, 26, 18, 10, 2,
        79, 78, 77, 76, 75, 74, 73, 72, 57, 49, 41, 33, 25, 17, 9, 1,
        71, 70, 69, 68, 67, 66, 65, 64, 56, 48, 40, 32, 24, 16, 8, 0);
    const __m512i lane_hi = _mm512_set_epi8(
        127, 126, 125, 124, 123, 122, 121, 120, 63, 55, 47, 39, 31, 23, 15, 7,
        119, 118, 117, 116, 115, 114, 113, 112, 62, 54, 46, 38, 30, 22, 14, 6,
        111, 110, 109, 108, 107, 106, 105, 104, 61, 53, 45, 37, 29, 21, 13, 5,
        103, 102, 101, 100, 99, 98, 97, 96, 60, 52, 44, 36, 28, 20, 12, 4);
    const __m512i pair_lo = _mm512_set_epi8(
        95, 31, 94, 30, 93, 29, 92, 28, 91, 27, 90, 26, 89, 25, 88, 24,
        87, 23, 86, 22, 85, 21, 84, 20, 83, 19, 82, 18, 81, 17, 80, 16,
        79, 15, 78, 14, 77, 13, 76, 12, 75, 11, 74, 10, 73, 9, 72, 8,
        71, 7, 70, 6, 69, 5, 68, 4, 67, 3, 66, 2, 65, 1, 64, 0);
    const __m512i pair_hi = _mm512_add_epi8(pair_lo, _mm512_set1_epi8(32));
    const __m512i raw_bytes = _mm512_broadcast_i32x4(_mm_setr_epi8(0, 0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F, (char)0xFF, 0, 0, 0, 0, 0, 0, 0));

    const __m512i zero = _mm512_setzero_si512();
    const __m512i b01 = _mm512_set1_epi8(0x01);
    const __m512i b02 = _mm512_set1_epi8(0x02);
    const __m512i b03 = _mm512_set1_epi8(0x03);
    const __m512i b04 = _mm512_set1_epi8(0x04);
    const __m512i b05 = _mm512_set1_epi8(0x05);
    const __m512i b07 = _mm512_set1_epi8(0x07);
    const __m512i b08 = _mm512_set1_epi8(0x08);
    const __m512i b0f = _mm512_set1_epi8(0x0F);
    const __m512i b10 = _mm512_set1_epi8(0x10);
    const __m512i b20 = _mm512_set1_epi8(0x20);
    const __m512i b38 = _mm512_set1_epi8(0x38);
    const __m512i b40 = _mm512_set1_epi8(0x40);
    const __m512i b80 = _mm512_set1_epi8((char)0x80);
    const __m512i bc0 = _mm512_set1_epi8((char)0xC0);

    uint32_t text = 0u;
    uint32_t nbr = 0u;
    uint32_t nrel = 0u;
    op_off[0] = 0u;

    for (uint32_t b = 0u; b < n; b += B4_A3_BATCH)
    {
        const uint32_t batch = b / B4_A3_BATCH;
        const uint32_t rem = n - b;
        const uint32_t bn = rem >= B4_A3_BATCH ? B4_A3_BATCH : rem;
        const __mmask64 k_live = bn == 64u ? ~UINT64_C(0) : ((UINT64_C(1) << bn) - 1u);
        const B4Insn* const src = job->insns + b;

        __m512i col[8];
        __m512i tail[8];
        __m512i disp[4];
        __m512i immv[4];
        for (uint32_t k = 0u; k < 8u; k += 1u)
        {
            const __m512i z0 = _mm512_loadu_si512((const void*)(src + 8u * k));
            const __m512i z1 = _mm512_loadu_si512((const void*)(src + 8u * k + 4u));
            tail[k] = _mm512_permutex2var_epi64(z0, odd64, z1);
            col[k] = _mm512_permutex2var_epi8(z0, columns, z1);
            if ((k & 1u) != 0u)
            {
                disp[k / 2u] = _mm512_permutex2var_epi32(tail[k - 1u], even32, tail[k]);
                immv[k / 2u] = _mm512_permutex2var_epi32(tail[k - 1u], odd32, tail[k]);
            }
        }
        b4_a3_transpose(col);

        const __m512i op = col[0];
        const __mmask64 k_wide = k_live & _mm512_movepi8_mask(op); // op >= 128!
        const __mmask64 k_std = k_live & ~k_wide;

        __m512i head[7];
        __m512i m_lo = zero;
        __m512i m_hi = zero;
        uint64_t bm = 0u;
        uint64_t jm = 0u;
        uint64_t rm_rel = 0u;

        if (BUSTER_LIKELY(k_std != 0u))
        {
            const __m512i w = col[1];
            const __m512i cs = col[2];
            const __m512i fl = col[3];
            const __m512i reg_raw = col[4];
            const __m512i rm_raw = col[5];
            const __m512i idx_raw = col[6];
            const __m512i vv_raw = col[7];

            const __m512i op_std = _mm512_maskz_mov_epi8(k_std, op);
            const __m512i kind = b4_a3_lut128(b4_tbl_kind, op_std);
            const __m512i op0 = b4_a3_lut128(b4_tbl_op0, op_std);
            const __m512i aux = b4_a3_lut128(b4_tbl_aux, op_std);
            const __m512i tf = b4_a3_lut128(b4_tbl_flag, op_std);

            const __m512i cc = _mm512_and_si512(cs, b0f);
            const __m512i scale = _mm512_and_si512(_mm512_slli_epi16(cs, 2), bc0); // scale << 6!

            const __mmask64 k_mem = _mm512_mask_test_epi8_mask(k_std, fl, b01);
            const __mmask64 k_store = _mm512_mask_test_epi8_mask(k_std, fl, b02);
            const __mmask64 k_fimm = _mm512_mask_test_epi8_mask(k_std, fl, b04);
            const __mmask64 k_rip = _mm512_mask_test_epi8_mask(k_mem, fl, b08);
            const __mmask64 k_riplbl = _mm512_mask_test_epi8_mask(k_rip, fl, b10);
            const __mmask64 k_w1 = _mm512_cmpeq_epi8_mask(w, b01);
            const __mmask64 k_w2 = _mm512_cmpeq_epi8_mask(w, b02);
            const __mmask64 k_w8 = _mm512_cmpeq_epi8_mask(w, b08);

            const __mmask64 k_plain = _mm512_cmpeq_epi8_mask(kind, b01);
            const __mmask64 k_pp = _mm512_cmpeq_epi8_mask(kind, b02);
            const __mmask64 k_mov = _mm512_cmpeq_epi8_mask(kind, b03);
            const __mmask64 k_movabs = _mm512_cmpeq_epi8_mask(kind, b04);
            const __mmask64 k_alu = _mm512_cmpeq_epi8_mask(kind, b05);
            const __mmask64 k_test = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(6));
            const __mmask64 k_shift = _mm512_cmpeq_epi8_mask(kind, b07);
            const __mmask64 k_unary = _mm512_cmpeq_epi8_mask(kind, b08);
            const __mmask64 k_imuli = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(10));
            const __mmask64 k_lock = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(11));
            const __mmask64 k_br = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(12));
            const __mmask64 k_call = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(13));
            const __mmask64 k_ind = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(14));
            const __mmask64 k_jmptbl = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(15));
            const __mmask64 k_bmi = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(16));
            const __mmask64 k_vex = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(17));
            const __mmask64 k_raw = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(18));
            const __mmask64 k_rawp = _mm512_cmpeq_epi8_mask(kind, _mm512_set1_epi8(19));

            const __mmask64 k_jcc = k_br & _mm512_cmpeq_epi8_mask(op, _mm512_set1_epi8((char)WF_ENC_JCC));
            const __mmask64 k_jmp = k_br & ~k_jcc;
            const __mmask64 k_imm8_fit = b4_a3_fits8(immv);
            const __mmask64 k_imm_ge0 = b4_a3_mask4(_mm512_cmpge_epi32_mask(immv[0], zero), _mm512_cmpge_epi32_mask(immv[1], zero),
                                                    _mm512_cmpge_epi32_mask(immv[2], zero), _mm512_cmpge_epi32_mask(immv[3], zero));
            const __mmask64 k_imm_eq1 = b4_a3_mask4(
                _mm512_cmpeq_epi32_mask(_mm512_and_si512(immv[0], _mm512_set1_epi32(255)), _mm512_set1_epi32(1)),
                _mm512_cmpeq_epi32_mask(_mm512_and_si512(immv[1], _mm512_set1_epi32(255)), _mm512_set1_epi32(1)),
                _mm512_cmpeq_epi32_mask(_mm512_and_si512(immv[2], _mm512_set1_epi32(255)), _mm512_set1_epi32(1)),
                _mm512_cmpeq_epi32_mask(_mm512_and_si512(immv[3], _mm512_set1_epi32(255)), _mm512_set1_epi32(1)));

            // Short-form predicates (#5239)
            const __mmask64 k_mov_i = k_mov & k_fimm;
            const __mmask64 k_mov_i_reg = k_mov_i & ~k_mem;
            const __mmask64 k_mov_b8 = k_mov_i_reg & (~k_w8 | k_imm_ge0);
            const __mmask64 k_mov_sx64 = k_mov_i_reg & ~k_mov_b8;

            const __mmask64 k_alu_i = k_alu & k_fimm;
            const __mmask64 k_alu_i8 = k_alu_i & ~k_w1 & k_imm8_fit;
            const __mmask64 k_rm0 = _mm512_testn_epi8_mask(rm_raw, b0f);
            const __mmask64 k_alu_acc = (k_alu_i & k_rm0) & ~(k_mem | k_alu_i8);
            const __mmask64 k_test_i = k_test & k_fimm;
            const __mmask64 k_test_acc = (k_test_i & k_rm0) & ~k_mem;
            const __mmask64 k_sh_i = k_shift & k_fimm;
            const __mmask64 k_sh_1 = k_sh_i & k_imm_eq1;
            const __mmask64 k_imuli_8 = k_imuli & k_imm8_fit;

            const __mmask64 k_xchg_any = _mm512_cmpeq_epi8_mask(op_std, _mm512_set1_epi8((char)WF_ENC_XCHG));
            const __mmask64 k_xchg_ax = (k_xchg_any & ~k_mem & k_w8) &
                                        _mm512_cmpneq_epi8_mask(reg_raw, rm_raw) &
                                        (_mm512_testn_epi8_mask(reg_raw, b0f) | k_rm0);

            const __mmask64 k_vex_any = k_bmi | k_vex;
            const __mmask64 k_evex64 = _mm512_cmpeq_epi8_mask(op_std, _mm512_set1_epi8((char)WF_ENC_VMOVUPS)) & _mm512_cmpeq_epi8_mask(w, b40);
            const __mmask64 k_vex_only = k_vex_any & ~k_evex64;
            const __mmask64 k_setcc = _mm512_cmpeq_epi8_mask(op_std, _mm512_set1_epi8((char)WF_ENC_SETCC));
            const __mmask64 k_blsr = _mm512_cmpeq_epi8_mask(op_std, _mm512_set1_epi8((char)WF_ENC_BLSR));
            const __mmask64 k_blsi = _mm512_cmpeq_epi8_mask(op_std, _mm512_set1_epi8((char)WF_ENC_BLSI));
            const __mmask64 k_use_ext = k_alu_i | k_test_i | k_shift | k_unary | k_ind | k_jmptbl | k_mov_i | k_setcc | k_blsr | k_blsi;

            __m512i reg = _mm512_and_si512(reg_raw, b0f);
            __m512i rm = _mm512_and_si512(rm_raw, b0f);
            __m512i vv = _mm512_and_si512(vv_raw, b0f);
            rm = _mm512_mask_add_epi8(rm, k_xchg_ax, reg, rm);

            __mmask64 k_vturn = 0u;
            if (BUSTER_UNLIKELY(k_vex_only != 0u))
            {
                const __mmask64 k_vswap = k_vex_only & ~k_mem & _mm512_test_epi8_mask(tf, _mm512_set1_epi8((char)B4_TF_VEX_SWAP));
                const __mmask64 k_vmovaps = _mm512_cmpeq_epi8_mask(op_std, _mm512_set1_epi8((char)WF_ENC_VMOVAPS));
                const __mmask64 k_rm_hi = _mm512_test_epi8_mask(rm, b08);
                k_vturn = k_vswap & k_vmovaps & k_rm_hi & _mm512_testn_epi8_mask(reg, b08);
                const __mmask64 k_vcomm = k_vswap & ~k_vmovaps & k_rm_hi & _mm512_testn_epi8_mask(vv, b08);
                const __m512i old_rm = rm;
                rm = _mm512_mask_mov_epi8(_mm512_mask_mov_epi8(rm, k_vcomm, vv), k_vturn, reg);
                vv = _mm512_mask_mov_epi8(vv, k_vcomm, old_rm);
                reg = _mm512_mask_mov_epi8(reg, k_vturn, old_rm);
            }

            // Addressing: disp0 / disp8 / disp32 + ModRM + SIB
            const __mmask64 k_has_idx = _mm512_mask_cmpneq_epi8_mask(k_mem, idx_raw, _mm512_set1_epi8((char)0xFF)) | k_jmptbl;
            const __m512i idx = _mm512_and_si512(idx_raw, b0f);
            const __m512i base7 = _mm512_and_si512(rm, b07);

            const __mmask64 k_d_zero = b4_a3_mask4(_mm512_testn_epi32_mask(disp[0], disp[0]), _mm512_testn_epi32_mask(disp[1], disp[1]),
                                                   _mm512_testn_epi32_mask(disp[2], disp[2]), _mm512_testn_epi32_mask(disp[3], disp[3])) & k_mem;
            __mmask64 k_d8_ok = b4_a3_fits8(disp) & k_mem;
            if (BUSTER_UNLIKELY(k_evex64 != 0u))
            {
                // EVEX64 disp8*64 scaling for VMOVUPS width=64!
                __mmask16 ke8[4];
                const __m512i ilo_d = _mm512_setr_epi32(0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23);
                const __m512i ihi_d = _mm512_setr_epi32(8, 24, 9, 25, 10, 26, 11, 27, 12, 28, 13, 29, 14, 30, 15, 31);
                for (uint32_t q = 0u; q < 4u; q += 1u)
                {
                    const __mmask16 ke = (__mmask16)(k_evex64 >> (q * 16u));
                    const __m512i vq = _mm512_srai_epi32(disp[q], 6);
                    const __m512i vq8 = _mm512_srai_epi32(_mm512_slli_epi32(vq, 24), 24);
                    ke8[q] = _mm512_mask_cmpeq_epi32_mask(ke, _mm512_slli_epi32(vq8, 6), disp[q]);
                    if (ke8[q] != 0u)
                    {
                        const __m512i tw0 = _mm512_permutex2var_epi32(vq8, ilo_d, immv[q]);
                        const __m512i tw1 = _mm512_permutex2var_epi32(vq8, ihi_d, immv[q]);
                        tail[2u * q] = _mm512_mask_mov_epi64(tail[2u * q], (__mmask8)ke8[q], tw0);
                        tail[2u * q + 1u] = _mm512_mask_mov_epi64(tail[2u * q + 1u], (__mmask8)(ke8[q] >> 8), tw1);
                    }
                }
                const __mmask64 k_ev_d8 = b4_a3_mask4(ke8[0], ke8[1], ke8[2], ke8[3]);
                k_d8_ok = (k_d8_ok & ~k_evex64) | (k_ev_d8 & k_mem);
            }
            const __mmask64 k_d0 = _mm512_mask_cmpneq_epi8_mask(k_d_zero & ~k_rip, base7, b05);
            const __mmask64 k_d8 = k_d8_ok & ~(k_d0 | k_rip);
            const __mmask64 k_d32 = (k_mem & ~(k_d0 | k_d8)) | k_jmptbl;

            const __mmask64 k_sib = ((k_has_idx | _mm512_mask_cmpeq_epi8_mask(k_mem, base7, b04)) & ~k_rip) | k_jmptbl;
            __m512i mod = _mm512_mask_mov_epi8(bc0, k_mem | k_jmptbl, zero);
            mod = _mm512_mask_mov_epi8(mod, k_d8, b40);
            mod = _mm512_mask_mov_epi8(mod, k_d32 & ~(k_rip | k_jmptbl), b80);

            __m512i ext = _mm512_and_si512(aux, b07);
            ext = _mm512_mask_mov_epi8(ext, k_mov_i | k_test_i | k_setcc, zero);
            ext = _mm512_mask_mov_epi8(ext, k_blsr, b01);
            ext = _mm512_mask_mov_epi8(ext, k_blsi, b03);
            const __m512i mrm_reg = _mm512_and_si512(_mm512_slli_epi16(_mm512_mask_mov_epi8(reg, k_use_ext, ext), 3), b38);
            __m512i mrm_rm = _mm512_mask_mov_epi8(base7, k_sib, b04);
            mrm_rm = _mm512_mask_mov_epi8(mrm_rm, k_rip, b05);
            const __m512i modrm = _mm512_ternarylogic_epi32(mod, mrm_reg, mrm_rm, 0xFE);

            const __m512i sib_scale = _mm512_mask_mov_epi8(scale, k_jmptbl, bc0);
            const __m512i sib_idx = _mm512_mask_mov_epi8(b20, k_has_idx, _mm512_and_si512(_mm512_slli_epi16(idx, 3), b38));
            const __m512i sib_base = _mm512_mask_mov_epi8(base7, k_jmptbl, b05);
            const __m512i sib = _mm512_ternarylogic_epi32(sib_scale, sib_idx, sib_base, 0xFE);

            // Opcode byte
            __m512i opc = op0;
            opc = _mm512_mask_mov_epi8(opc, (k_mov & ~(k_store | k_fimm)) & k_w1, _mm512_set1_epi8((char)0x8A));
            opc = _mm512_mask_mov_epi8(opc, k_mov & k_store, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0x89), k_w1, _mm512_set1_epi8((char)0x88)));
            opc = _mm512_mask_mov_epi8(opc, k_mov_i & k_mem, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xC7), k_w1, _mm512_set1_epi8((char)0xC6)));
            opc = _mm512_mask_mov_epi8(opc, k_mov_sx64, _mm512_set1_epi8((char)0xC7));
            opc = _mm512_mask_add_epi8(opc, k_mov_b8, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xB8), k_w1, _mm512_set1_epi8((char)0xB0)), base7);
            opc = _mm512_mask_add_epi8(opc, k_pp | k_movabs, op0, base7);
            opc = _mm512_mask_add_epi8(opc, k_xchg_ax, _mm512_set1_epi8((char)0x90), base7);
            const __m512i alu_add = _mm512_mask_mov_epi8(_mm512_mask_mov_epi8(b03, k_w1, b02), k_store, _mm512_mask_mov_epi8(b01, k_w1, zero));
            opc = _mm512_mask_add_epi8(opc, k_alu & ~k_fimm, op0, alu_add);
            opc = _mm512_mask_mov_epi8(opc, k_alu_i, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0x81), k_w1, _mm512_set1_epi8((char)0x80)));
            opc = _mm512_mask_mov_epi8(opc, k_alu_i8, _mm512_set1_epi8((char)0x83));
            opc = _mm512_mask_add_epi8(opc, k_alu_acc, op0, _mm512_mask_mov_epi8(b05, k_w1, b04));
            opc = _mm512_mask_mov_epi8(opc, (k_test & ~k_fimm) & k_w1, _mm512_set1_epi8((char)0x84));
            opc = _mm512_mask_mov_epi8(opc, k_test_i, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xF7), k_w1, _mm512_set1_epi8((char)0xF6)));
            opc = _mm512_mask_mov_epi8(opc, k_test_acc, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xA9), k_w1, _mm512_set1_epi8((char)0xA8)));
            opc = _mm512_mask_mov_epi8(opc, k_shift & ~k_fimm, _mm512_set1_epi8((char)0xD3));
            opc = _mm512_mask_mov_epi8(opc, k_sh_1, _mm512_set1_epi8((char)0xD1));
            opc = _mm512_mask_sub_epi8(opc, k_w1 & (k_shift | k_unary | k_lock | k_xchg_any), opc, b01);
            opc = _mm512_mask_mov_epi8(opc, k_imuli_8, _mm512_set1_epi8(0x6B));
            opc = _mm512_mask_add_epi8(opc, _mm512_test_epi8_mask(tf, _mm512_set1_epi8(B4_TF_CC)), opc, cc);
            if (BUSTER_UNLIKELY(k_vex != 0u))
            {
                const __mmask64 k_vstore = k_vex & k_store & _mm512_test_epi8_mask(aux, b40);
                const __mmask64 k_vmovdq = _mm512_cmpeq_epi8_mask(op_std, _mm512_set1_epi8((char)WF_ENC_VMOVD)) |
                                           _mm512_cmpeq_epi8_mask(op_std, _mm512_set1_epi8((char)WF_ENC_VMOVQ));
                opc = _mm512_mask_add_epi8(opc, k_vstore, opc, _mm512_mask_mov_epi8(b01, k_vmovdq, b10));
                opc = _mm512_mask_add_epi8(opc, k_vturn, opc, b01);
            }
            if (!relax)
            {
                opc = _mm512_mask_mov_epi8(opc, k_jmp, _mm512_set1_epi8((char)0xE9));
                opc = _mm512_mask_add_epi8(opc, k_jcc, b80, cc);
            }

            // Prefixes (Legacy + VEX/EVEX)
            const __mmask64 k_no_modrm = k_plain | k_pp | k_movabs | k_mov_b8 | k_alu_acc | k_test_acc | k_xchg_ax | k_br | k_call | k_raw | k_rawp;
            const __mmask64 k_rex_w = (_mm512_test_epi8_mask(tf, _mm512_set1_epi8(B4_TF_W64)) |
                                      (k_w8 & _mm512_test_epi8_mask(tf, _mm512_set1_epi8(B4_TF_W8)))) & ~k_mov_b8;
            const __mmask64 k_has_reg = k_std & ~(k_use_ext | k_no_modrm);
            const __mmask64 k_has_base = k_std & ~(k_plain | k_br | k_call | k_rip | k_jmptbl | k_alu_acc | k_test_acc | k_raw | k_rawp);
            const __m512i b_r = b4_m8_andz(k_has_reg, _mm512_srli_epi16(reg, 3), b01);
            const __m512i b_x = b4_m8_andz(k_has_idx, _mm512_srli_epi16(idx, 3), b01);
            const __m512i b_b = b4_m8_andz(k_has_base, _mm512_srli_epi16(rm, 3), b01);
            const __m512i rxb = _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(b_r, 2), b04),
                                _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(b_x, 1), b02), b_b));
            const __m512i rex_bits = _mm512_mask_add_epi8(rxb, k_rex_w, rxb, b08);
            const __mmask64 k_breg = k_has_reg & k_w1 & _mm512_cmpge_epu8_mask(reg, b04);
            const __mmask64 k_brm = (k_has_base & ~k_mem) & (k_w1 | _mm512_test_epi8_mask(tf, _mm512_set1_epi8(B4_TF_BRM))) & _mm512_cmpge_epu8_mask(rm, b04);
            const __mmask64 k_need_rex = (_mm512_test_epi8_mask(rex_bits, b0f) | k_breg | k_brm) & ~(k_vex_any | k_raw | k_rawp);
            const __mmask64 k_pf66 = k_w2 & (k_std & ~(k_vex_any | k_raw | k_rawp));
            const __mmask64 k_0f = (_mm512_test_epi8_mask(tf, _mm512_set1_epi8(B4_TF_0F)) | (relax ? 0u : k_jcc)) & ~k_vex_any;

            __m512i c0 = _mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(k_pf66, _mm512_set1_epi8(0x66)), k_lock, _mm512_set1_epi8((char)0xF0));
            __m512i c1 = _mm512_or_si512(rex_bits, b40);
            __m512i c2 = b0f;
            __m512i c3 = zero;
            __mmask64 k_vex2 = 0u;

            if (BUSTER_UNLIKELY(k_vex_any != 0u))
            {
                const __mmask64 k_fp_pp = _mm512_test_epi8_mask(aux, b04);
                const __mmask64 k_ucomi = k_fp_pp & _mm512_test_epi8_mask(aux, b08);
                __m512i pp_v = _mm512_and_si512(aux, b03);
                pp_v = _mm512_mask_mov_epi8(pp_v, k_fp_pp, _mm512_mask_mov_epi8(b02, k_w8, b03));
                pp_v = _mm512_mask_mov_epi8(pp_v, k_ucomi, _mm512_maskz_mov_epi8(k_w8, b01));
                const __mmask64 k_vw = _mm512_test_epi8_mask(tf, _mm512_set1_epi8(B4_TF_W64)) |
                                       (~k_fp_pp & _mm512_test_epi8_mask(aux, b08)) |
                                       (k_w8 & _mm512_test_epi8_mask(aux, b10));
                const __m512i vmap = _mm512_mask_mov_epi8(b01, k_bmi, b02);
                const __mmask64 k_use_vv = _mm512_test_epi8_mask(aux, b20);
                const __m512i v4 = b4_m8_andz(k_use_vv, vv, b0f);
                const __m512i vl = _mm512_maskz_mov_epi8(_mm512_cmpeq_epi8_mask(w, b20), b04);
                k_vex2 = k_vex_only & ~(k_bmi | k_vw) & _mm512_testn_epi8_mask(rxb, b03);

                const __m512i inv_rxb = _mm512_and_si512(_mm512_slli_epi16(_mm512_xor_si512(rxb, b07), 5), _mm512_set1_epi8((char)0xE0));
                const __m512i vx_p0 = _mm512_or_si512(inv_rxb, vmap);
                const __m512i vx_p1 = _mm512_or_si512(_mm512_maskz_mov_epi8(k_vw, b80),
                                      _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(_mm512_xor_si512(v4, b0f), 3), _mm512_set1_epi8(0x78)),
                                      _mm512_or_si512(vl, pp_v)));
                const __m512i vx2_b = _mm512_or_si512(_mm512_and_si512(inv_rxb, b80),
                                      _mm512_or_si512(_mm512_and_si512(_mm512_slli_epi16(_mm512_xor_si512(v4, b0f), 3), _mm512_set1_epi8(0x78)),
                                      _mm512_or_si512(vl, pp_v)));

                c1 = _mm512_mask_mov_epi8(c1, k_vex_only, _mm512_set1_epi8((char)0xC4));
                c2 = _mm512_mask_mov_epi8(c2, k_vex_only, _mm512_mask_mov_epi8(vx_p0, k_vex2, _mm512_set1_epi8((char)0xC5)));
                c3 = _mm512_mask_mov_epi8(c3, k_vex_only, _mm512_mask_mov_epi8(vx_p1, k_vex2, vx2_b));

                if (BUSTER_UNLIKELY(k_evex64 != 0u))
                {
                    c0 = _mm512_mask_mov_epi8(c0, k_evex64, _mm512_set1_epi8(0x62));
                    c1 = _mm512_mask_mov_epi8(c1, k_evex64, _mm512_or_si512(inv_rxb, _mm512_set1_epi8(0x11)));
                    c2 = _mm512_mask_mov_epi8(c2, k_evex64, _mm512_set1_epi8(0x7C));
                    c3 = _mm512_mask_mov_epi8(c3, k_evex64, _mm512_set1_epi8(0x48));
                }
            }

            head[0] = c0;
            head[1] = c1;
            head[2] = c2;
            head[3] = c3;
            head[4] = opc;
            head[5] = modrm;
            head[6] = sib;

            // Byte masks m_lo (head 0..6) and m_hi (tail: disp in 0..3, imm in 4..7!)
            m_lo = _mm512_maskz_mov_epi8(k_std & ~(k_raw | k_rawp), b10);
            m_lo = _mm512_mask_add_epi8(m_lo, k_pf66 | k_lock, m_lo, b01);
            m_lo = _mm512_mask_add_epi8(m_lo, k_need_rex, m_lo, b02);
            m_lo = _mm512_mask_add_epi8(m_lo, k_0f, m_lo, b04);
            m_lo = _mm512_mask_add_epi8(m_lo, k_vex_only & ~k_vex2, m_lo, _mm512_set1_epi8(0x0E));
            m_lo = _mm512_mask_add_epi8(m_lo, k_vex2, m_lo, _mm512_set1_epi8(0x0C));
            m_lo = _mm512_mask_add_epi8(m_lo, k_evex64, m_lo, b0f);
            m_lo = _mm512_mask_add_epi8(m_lo, k_std & ~k_no_modrm, m_lo, b20);
            m_lo = _mm512_mask_add_epi8(m_lo, k_sib, m_lo, b40);

            // Tail mask m_hi: disp at bits [0..3], imm at bits [4..7] — ZERO tail reshuffle!
            const __mmask64 k_i_1 = k_alu_i8 | ((k_alu_i | k_test_i | k_mov_i) & k_w1) | (k_sh_i & ~k_sh_1) | k_imuli_8;
            const __mmask64 k_i_2 = ((k_alu_i | k_test_i | k_mov_i) & k_w2) & ~k_i_1;
            const __mmask64 k_i_4 = (k_alu_i | k_test_i | k_mov_i | k_imuli) & ~(k_i_1 | k_i_2 | k_sh_1);
            m_hi = _mm512_maskz_mov_epi8(k_d8 | (relax ? k_br : 0u), b01);
            m_hi = _mm512_mask_mov_epi8(m_hi, k_d32 | k_call | (relax ? 0u : k_br), b0f);
            m_hi = _mm512_mask_add_epi8(m_hi, k_i_1, m_hi, b10);
            m_hi = _mm512_mask_add_epi8(m_hi, k_i_2, m_hi, _mm512_set1_epi8(0x30));
            m_hi = _mm512_mask_add_epi8(m_hi, k_i_4, m_hi, _mm512_set1_epi8((char)0xF0));
            m_hi = _mm512_mask_mov_epi8(m_hi, k_movabs, _mm512_set1_epi8((char)0xFF));
            if (BUSTER_UNLIKELY((k_raw | k_rawp) != 0u))
            {
                m_hi = _mm512_mask_mov_epi8(m_hi, k_raw, _mm512_shuffle_epi8(raw_bytes, w));
                m_hi = _mm512_mask_mov_epi8(m_hi, k_rawp, b0f);
            }

            bm = (uint64_t)(k_br | k_riplbl | k_rawp);
            jm = (uint64_t)k_jcc;
            rm_rel = (uint64_t)((k_rip & ~k_riplbl) | k_call | k_jmptbl);

            // Zero the disp32 field inside tail[] for relocated ops (so RELA field holds 0 in .text)
            if (rm_rel != 0u)
            {
                const __m512i zero_lo32 = _mm512_set1_epi64((long long)UINT64_C(0xFFFFFFFF00000000));
                for (uint32_t k = 0u; k < 8u; k += 1u)
                {
                    const __mmask8 km_r = (__mmask8)(rm_rel >> (k * 8u));
                    if (km_r != 0u)
                    {
                        tail[k] = _mm512_mask_and_epi64(tail[k], km_r, tail[k], zero_lo32);
                    }
                }
            }
        }
        else
        {
            for (uint32_t c = 0u; c < 7u; c += 1u)
            {
                head[c] = zero;
            }
        }

        if (BUSTER_UNLIKELY(k_wide != 0u))
        {
            b4_a3_encode_wide64(col, disp, k_wide, head, &m_lo, &m_hi, tail, &rm_rel);
        }
        m_lo = _mm512_maskz_mov_epi8(k_live, m_lo);
        m_hi = _mm512_maskz_mov_epi8(k_live, m_hi);
        bm &= (uint64_t)k_live;
        jm &= (uint64_t)k_live;
        rm_rel &= (uint64_t)k_live;

        // 64-wide byte length prefix sum (4 x 16-op segments; max 16 * 15 = 240 <= 255!)
        const __m512i len = _mm512_add_epi8(_mm512_popcnt_epi8(m_lo), _mm512_popcnt_epi8(m_hi));
        const __m512i s1 = _mm512_add_epi8(len, _mm512_bslli_epi128(len, 1));
        const __m512i s2 = _mm512_add_epi8(s1, _mm512_bslli_epi128(s1, 2));
        const __m512i s4 = _mm512_add_epi8(s2, _mm512_bslli_epi128(s2, 4));
        const __m512i ends = _mm512_add_epi8(s4, _mm512_bslli_epi128(s4, 8));
        const __m128i e0 = _mm512_castsi512_si128(ends);
        const __m128i e1 = _mm512_extracti32x4_epi32(ends, 1);
        const __m128i e2 = _mm512_extracti32x4_epi32(ends, 2);
        const __m128i e3 = _mm512_extracti32x4_epi32(ends, 3);
        const uint32_t t1 = text + (uint32_t)_mm_extract_epi8(e0, 15);
        const uint32_t t2 = t1 + (uint32_t)_mm_extract_epi8(e1, 15);
        const uint32_t t3 = t2 + (uint32_t)_mm_extract_epi8(e2, 15);
        _mm512_storeu_si512((void*)(op_off + b + 1u), _mm512_add_epi32(_mm512_cvtepu8_epi32(e0), _mm512_set1_epi32((int)text)));
        if (bn > 16u)
        {
            _mm512_storeu_si512((void*)(op_off + b + 17u), _mm512_add_epi32(_mm512_cvtepu8_epi32(e1), _mm512_set1_epi32((int)t1)));
        }
        if (bn > 32u)
        {
            _mm512_storeu_si512((void*)(op_off + b + 33u), _mm512_add_epi32(_mm512_cvtepu8_epi32(e2), _mm512_set1_epi32((int)t2)));
        }
        if (bn > 48u)
        {
            _mm512_storeu_si512((void*)(op_off + b + 49u), _mm512_add_epi32(_mm512_cvtepu8_epi32(e3), _mm512_set1_epi32((int)t3)));
        }

        if (!relax && job->out != NULL)
        {
            // Direct encode-only compress: zero intermediate lane buffer writes!
            __m512i row[8] = { head[0], head[1], head[2], head[3], head[4], head[5], head[6], zero };
            uint64_t masks[16] __attribute__((aligned(64)));
            _mm512_store_si512((void*)masks, _mm512_permutex2var_epi8(m_lo, pair_lo, m_hi));
            _mm512_store_si512((void*)(masks + 8), _mm512_permutex2var_epi8(m_lo, pair_hi, m_hi));
            b4_a3_transpose(row);
            uint8_t* out = job->out + text;
            const uint32_t klim = (bn + 7u) / 8u;
            for (uint32_t k = 0u; k < klim; k += 1u)
            {
                _mm512_storeu_si512((void*)out, _mm512_maskz_compress_epi8(masks[2u * k], _mm512_permutex2var_epi8(row[k], lane_lo, tail[k])));
                out += __builtin_popcountll(masks[2u * k]);
                if (bn > k * 8u + 4u)
                {
                    _mm512_storeu_si512((void*)out, _mm512_maskz_compress_epi8(masks[2u * k + 1u], _mm512_permutex2var_epi8(row[k], lane_hi, tail[k])));
                    out += __builtin_popcountll(masks[2u * k + 1u]);
                }
            }
            text = (uint32_t)(out - job->out);
        }
        else
        {
            uint8_t* const lane = w->lanes + (size_t)batch * B4_A3_LANE_BYTES;
            for (uint32_t c = 0u; c < 7u; c += 1u)
            {
                _mm512_store_si512((void*)(lane + (size_t)c * 64u), head[c]);
            }
            _mm512_store_si512((void*)(lane + 448u), m_lo);
            _mm512_store_si512((void*)(lane + 512u), m_hi);
            const uint32_t klim = (bn + 7u) / 8u;
            for (uint32_t k = 0u; k < klim; k += 1u)
            {
                _mm512_store_si512((void*)(lane + (size_t)(B4_A3_LANE_COLS + k) * 64u), tail[k]);
            }
            text = op_off[b + bn];
        }

        w->batch_br[batch] = nbr;
        w->batch_bm[batch] = bm;
        w->batch_jm[batch] = jm;
        w->batch_rm[batch] = rm_rel;
        nbr += (uint32_t)__builtin_popcountll(bm);
        nrel += (uint32_t)__builtin_popcountll(rm_rel);
    }

    const uint32_t batches = (n + B4_A3_BATCH - 1u) / B4_A3_BATCH;
    w->batch_br[batches] = nbr;
    w->batch_bm[batches] = 0u;
    res->bytes = text;
    res->branch_count = nbr;
    res->reloc_count = nrel;
}

static inline uint32_t b4_arm3_rank(const B4Arm3Work* w, uint32_t at)
{
    const uint32_t batch = at / B4_A3_BATCH;
    const uint64_t before = w->batch_bm[batch] & ((UINT64_C(1) << (at & 63u)) - 1u);
    return w->batch_br[batch] + (uint32_t)__builtin_popcountll(before);
}

static inline uint32_t b4_arm3_offset(const B4Arm3Work* w, uint32_t at, bool has_long)
{
    return w->op_off[at] + (has_long ? w->br_cum[b4_arm3_rank(w, at)] : 0u);
}

static __attribute__((noinline)) void b4_arm3_pack(const B4Job* job, B4Arm3Work* w, uint32_t nbr, bool has_long)
{
    const uint32_t n = job->insn_count;
    for (uint32_t k = 0u; k < nbr; k += 1u)
    {
        const uint32_t at = w->br_op[k];
        uint8_t* const row = w->lanes + (size_t)(at / B4_A3_BATCH) * B4_A3_LANE_BYTES + B4_A3_LANE_COLS * 64u;
        memcpy(row + (size_t)(at & 63u) * 8u, &w->br_final[k], sizeof(int32_t));
    }

    const __m512i lane_lo = _mm512_set_epi8(
        95, 94, 93, 92, 91, 90, 89, 88, 59, 51, 43, 35, 27, 19, 11, 3,
        87, 86, 85, 84, 83, 82, 81, 80, 58, 50, 42, 34, 26, 18, 10, 2,
        79, 78, 77, 76, 75, 74, 73, 72, 57, 49, 41, 33, 25, 17, 9, 1,
        71, 70, 69, 68, 67, 66, 65, 64, 56, 48, 40, 32, 24, 16, 8, 0);
    const __m512i lane_hi = _mm512_set_epi8(
        127, 126, 125, 124, 123, 122, 121, 120, 63, 55, 47, 39, 31, 23, 15, 7,
        119, 118, 117, 116, 115, 114, 113, 112, 62, 54, 46, 38, 30, 22, 14, 6,
        111, 110, 109, 108, 107, 106, 105, 104, 61, 53, 45, 37, 29, 21, 13, 5,
        103, 102, 101, 100, 99, 98, 97, 96, 60, 52, 44, 36, 28, 20, 12, 4);
    const __m512i pair_lo = _mm512_set_epi8(
        95, 31, 94, 30, 93, 29, 92, 28, 91, 27, 90, 26, 89, 25, 88, 24,
        87, 23, 86, 22, 85, 21, 84, 20, 83, 19, 82, 18, 81, 17, 80, 16,
        79, 15, 78, 14, 77, 13, 76, 12, 75, 11, 74, 10, 73, 9, 72, 8,
        71, 7, 70, 6, 69, 5, 68, 4, 67, 3, 66, 2, 65, 1, 64, 0);
    const __m512i pair_hi = _mm512_add_epi8(pair_lo, _mm512_set1_epi8(32));
    const __m512i zero = _mm512_setzero_si512();

    uint8_t* out = job->out;
    for (uint32_t b = 0u; b < n; b += B4_A3_BATCH)
    {
        const uint32_t batch = b / B4_A3_BATCH;
        const uint32_t bn = n - b >= B4_A3_BATCH ? B4_A3_BATCH : n - b;
        const uint8_t* const lane = w->lanes + (size_t)batch * B4_A3_LANE_BYTES;
        __m512i row[8];
        for (uint32_t c = 0u; c < 7u; c += 1u)
        {
            row[c] = _mm512_load_si512((const void*)(lane + (size_t)c * 64u));
        }
        row[7] = zero;
        __m512i m_lo = _mm512_load_si512((const void*)(lane + 448u));
        __m512i m_hi = _mm512_load_si512((const void*)(lane + 512u));

        if (has_long && w->batch_bm[batch] != 0u)
        {
            const uint32_t first = w->batch_br[batch];
            const uint64_t bits = (w->br_long[first / 64u] >> (first & 63u)) |
                                  ((w->br_long[first / 64u + 1u] << 1u) << (63u - (first & 63u)));
            const uint64_t wide = _pdep_u64(bits, w->batch_bm[batch]);
            if (wide != 0u)
            {
                const uint64_t jcc = wide & w->batch_jm[batch];
                // 70+cc ^ F0 = 80+cc; EB ^ 02 = E9!
                row[4] = _mm512_ternarylogic_epi32(row[4], _mm512_maskz_set1_epi8(jcc, (char)0xF0),
                                                   _mm512_maskz_set1_epi8(wide & ~jcc, 0x02), 0x96);
                m_lo = _mm512_mask_add_epi8(m_lo, jcc, m_lo, _mm512_set1_epi8(0x04));
                m_hi = _mm512_mask_add_epi8(m_hi, wide, m_hi, _mm512_set1_epi8(0x0E));
            }
        }

        uint64_t masks[16] __attribute__((aligned(64)));
        _mm512_store_si512((void*)masks, _mm512_permutex2var_epi8(m_lo, pair_lo, m_hi));
        if (bn > 32u)
        {
            _mm512_store_si512((void*)(masks + 8), _mm512_permutex2var_epi8(m_lo, pair_hi, m_hi));
        }
        b4_a3_transpose(row);
        const uint32_t klim = (bn + 7u) / 8u;
        for (uint32_t k = 0u; k < klim; k += 1u)
        {
            const __m512i tail = _mm512_load_si512((const void*)(lane + (size_t)(B4_A3_LANE_COLS + k) * 64u));
            _mm512_storeu_si512((void*)out, _mm512_maskz_compress_epi8(masks[2u * k], _mm512_permutex2var_epi8(row[k], lane_lo, tail)));
            out += __builtin_popcountll(masks[2u * k]);
            if (bn > k * 8u + 4u)
            {
                _mm512_storeu_si512((void*)out, _mm512_maskz_compress_epi8(masks[2u * k + 1u], _mm512_permutex2var_epi8(row[k], lane_hi, tail)));
                out += __builtin_popcountll(masks[2u * k + 1u]);
            }
        }
    }
}

static __attribute__((noinline)) void b4_arm3_places(const B4Job* job, const B4Arm3Work* w, bool has_long)
{
    const uint32_t n = job->insn_count;
    if (job->label_off != NULL)
    {
        for (uint32_t l = 0u; l < job->label_count; l += 1u)
        {
            const uint32_t lop = job->label_op[l];
            job->label_off[l] = lop <= n ? b4_arm3_offset(w, lop, has_long) : 0u;
        }
    }
    if (job->fn_off != NULL)
    {
        for (uint32_t f = 0u; f < job->fn_off_count; f += 1u)
        {
            const uint32_t fop = job->fn_op[f];
            job->fn_off[f] = fop <= n ? b4_arm3_offset(w, fop, has_long) : 0u;
        }
    }
    B4Reloc* rel = job->relocs;
    for (uint32_t b = 0u; b < n; b += B4_A3_BATCH)
    {
        uint64_t left = w->batch_rm[b / B4_A3_BATCH];
        while (left != 0u)
        {
            const uint32_t at = b + (uint32_t)__builtin_ctzll(left);
            left &= left - 1u;
            const B4Insn* const m = &job->insns[at];
            const uint32_t end = b4_arm3_offset(w, at + 1u, has_long);
            if (m->op >= B4_OP_WIDE_BASE)
            {
                const uint32_t wop = (uint32_t)(m->op - B4_OP_WIDE_BASE);
                const bool has_imm8 = (wf_wenc_tbl_enc[wop] & 0x80u) != 0u;
                const uint32_t tail = has_imm8 ? 1u : 0u;
                const uint32_t field = end - 4u - tail;
                rel->offset = job->text_base + field;
                rel->sym_idx = (uint32_t)m->imm;
                rel->addend = (int64_t)m->disp - 4 - (int64_t)tail;
                rel->type = R_X86_64_PC32;
            }
            else if (m->op == WF_ENC_JMP_TABLE)
            {
                const uint32_t field = end - 4u;
                const uint32_t tid = (uint32_t)m->imm;
                const uint32_t tfirst = tid < job->table_count ? job->table_entry_first[tid] : 0u;
                rel->offset = job->text_base + field;
                rel->sym_idx = job->rodata_sym_idx;
                rel->addend = (int64_t)(tfirst * 8u) + (int64_t)m->disp;
                rel->type = R_X86_64_32S;
            }
            else
            {
                const uint32_t field = end - 4u;
                const bool is_call = m->op == WF_ENC_CALL;
                rel->offset = job->text_base + field;
                rel->sym_idx = (uint32_t)m->imm;
                rel->addend = is_call ? -4 : ((int64_t)m->disp - 4);
                rel->type = is_call ? R_X86_64_PLT32 : R_X86_64_PC32;
            }
            rel += 1;
        }
    }
}

static __attribute__((noinline)) B4Result b4_arm3_encode(const B4Job* job, B4Arm3Work* w)
{
    B4Result res;
    memset(&res, 0, sizeof(res));
    if (job->insn_count > w->cap)
    {
        res.status = 1u;
    }
    else if (job->insn_count != 0u)
    {
        b4_arm3_lanes(job, w, &res);
        bool has_long = false;
        if (job->relax)
        {
            const uint32_t nbr = res.branch_count;
            if (nbr != 0u)
            {
                const B4Insn* const insns = job->insns;
                const uint32_t* const lop = job->label_op;
                const uint32_t* const op_off = w->op_off;
                uint32_t k = 0u;
                for (uint32_t b = 0u; b < job->insn_count; b += B4_A3_BATCH)
                {
                    uint64_t left = w->batch_bm[b / B4_A3_BATCH];
                    const uint64_t jm = w->batch_jm[b / B4_A3_BATCH];
                    while (left != 0u)
                    {
                        const uint32_t bit = (uint32_t)__builtin_ctzll(left);
                        const uint32_t at = b + bit;
                        left &= left - 1u;
                        const uint32_t lbl = (uint32_t)insns[at].imm;
                        const uint32_t to = lbl < job->label_count ? lop[lbl] : 0u;
                        const bool is_br = insns[at].op == WF_ENC_JMP || insns[at].op == WF_ENC_JCC;
                        w->br_op[k] = at;
                        w->br_dist[k] = (int32_t)(op_off[to] - op_off[at + 1u]) + (is_br ? 0 : insns[at].disp);
                        w->br_rank[k] = b4_arm3_rank(w, to);
                        w->br_grow[k] = is_br ? (3u + (uint32_t)((jm >> bit) & 1u)) : 0u;
                        k += 1u;
                    }
                }
                const uint32_t grow = b4_relax_16w(nbr, w->br_dist, w->br_rank, w->br_grow, w->br_final, w->br_cum,
                                                   w->br_long, &res.long_branches, &res.relax_rounds);
                res.bytes += grow;
                has_long = res.long_branches != 0u;
            }
            if (job->out != NULL)
            {
                b4_arm3_pack(job, w, res.branch_count, has_long);
            }
        }
        else if (res.branch_count != 0u && job->out != NULL)
        {
            const B4Insn* const insns = job->insns;
            const uint32_t* const lop = job->label_op;
            const uint32_t* const op_off = w->op_off;
            for (uint32_t b = 0u; b < job->insn_count; b += B4_A3_BATCH)
            {
                uint64_t left = w->batch_bm[b / B4_A3_BATCH];
                while (left != 0u)
                {
                    const uint32_t at = b + (uint32_t)__builtin_ctzll(left);
                    left &= left - 1u;
                    const uint32_t lbl = (uint32_t)insns[at].imm;
                    const uint32_t to = lbl < job->label_count ? lop[lbl] : 0u;
                    const bool is_br = insns[at].op == WF_ENC_JMP || insns[at].op == WF_ENC_JCC;
                    const int32_t dist = (int32_t)(op_off[to] - op_off[at + 1u]) + (is_br ? 0 : insns[at].disp);
                    memcpy(job->out + op_off[at + 1u] - 4u, &dist, 4u);
                }
            }
        }
        if (job->out != NULL)
        {
            b4_arm3_places(job, w, has_long);
        }
    }
    return res;
}
