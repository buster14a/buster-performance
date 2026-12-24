// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Bake-Off B4 (#5525 Opt-10.2) — Arm 1: Unified 16-wide AVX-512 16B-lane encoder.
//
// Evolves #5484 V4-C / #5650 directly to 16-wide 16-byte lanes: every Legacy, VEX2/VEX3, and EVEX
// instruction (up to 15 bytes) encodes in 16 x 16B ZMM lanes (v_h0, v_h1, v_t0, v_t1 + 16-bit byte mask)
// with zero #5287 raw-mop lane overflow, then packs 4 instructions per VPCOMPRESSB.
#pragma once

#include "b4_tables.h"

#if B4_ARM == 1
typedef struct B4Arm1Work B4Arm1Work;
struct B4Arm1Work
{
    uint32_t cap;
    uint8_t* lanes;      // 16 bytes per insn (256 B per 16-insn batch)
    uint16_t* masks;     // 16-bit byte-presence mask per insn (32 B per 16-insn batch)
    uint32_t* op_off;    // byte offset per insn (short branches)
    uint32_t* batch_br;  // branches before each 16-insn batch
    uint16_t* batch_bm;  // branch mask per 16-insn batch (JMP, JCC, LEA_LABEL, RAW_PATCH)
    uint16_t* batch_jm;  // JCC mask per 16-insn batch
    uint16_t* batch_rm;  // relocated op mask per 16-insn batch
    uint32_t* br_op;
    int32_t* br_dist;
    int32_t* br_final;
    uint32_t* br_rank;
    uint32_t* br_grow;
    uint32_t* br_cum;
    uint64_t* br_long;
};

static bool b4_arm1_work_init(B4Arm1Work* w, uint32_t cap)
{
    const uint32_t batches = cap / 16u + 4u;
    const uint32_t n = batches * 16u;
    memset(w, 0, sizeof(*w));
    w->lanes = (uint8_t*)b4_alloc_aligned((size_t)n * 16u);
    w->masks = (uint16_t*)b4_alloc_aligned((size_t)n * sizeof(uint16_t));
    w->op_off = (uint32_t*)b4_alloc_aligned(((size_t)n + 16u) * sizeof(uint32_t));
    w->batch_br = (uint32_t*)b4_alloc_aligned((size_t)batches * sizeof(uint32_t));
    w->batch_bm = (uint16_t*)b4_alloc_aligned((size_t)batches * sizeof(uint16_t));
    w->batch_jm = (uint16_t*)b4_alloc_aligned((size_t)batches * sizeof(uint16_t));
    w->batch_rm = (uint16_t*)b4_alloc_aligned((size_t)batches * sizeof(uint16_t));
    w->br_op = (uint32_t*)b4_alloc_aligned((size_t)n * sizeof(uint32_t));
    w->br_dist = (int32_t*)b4_alloc_aligned((size_t)n * sizeof(int32_t));
    w->br_final = (int32_t*)b4_alloc_aligned((size_t)n * sizeof(int32_t));
    w->br_rank = (uint32_t*)b4_alloc_aligned((size_t)n * sizeof(uint32_t));
    w->br_grow = (uint32_t*)b4_alloc_aligned((size_t)n * sizeof(uint32_t));
    w->br_cum = (uint32_t*)b4_alloc_aligned(((size_t)n + 16u) * sizeof(uint32_t));
    w->br_long = (uint64_t*)b4_alloc_aligned(((size_t)n / 64u + 4u) * sizeof(uint64_t));
    const bool ok = w->lanes != NULL && w->masks != NULL && w->op_off != NULL && w->batch_br != NULL &&
                    w->batch_bm != NULL && w->batch_jm != NULL && w->batch_rm != NULL && w->br_op != NULL &&
                    w->br_dist != NULL && w->br_final != NULL && w->br_rank != NULL && w->br_grow != NULL &&
                    w->br_cum != NULL && w->br_long != NULL;
    w->cap = ok ? cap : 0u;
    return ok;
}

static void b4_arm1_work_free(B4Arm1Work* w)
{
    free(w->lanes);
    free(w->masks);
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
#endif

// 16-wide lookup into a 128-byte aligned table indexed by 32-bit lane values (0..127).
static inline __attribute__((always_inline)) __m512i b4_a1_lut128(const uint8_t* tbl, __m512i idx_u32)
{
    const __m128i b16 = _mm512_cvtepi32_epi8(idx_u32);
    const __m512i z = _mm512_zextsi128_si512(b16);
    const __m512i r = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)tbl), z, _mm512_load_si512((const void*)(tbl + 64)));
    return _mm512_cvtepu8_epi32(_mm512_castsi512_si128(r));
}

// 4x4 32-bit transpose of (h0, h1, t0, t1) into 4 ZMMs of 4 x 16B instruction lanes each.
static inline __attribute__((always_inline)) void b4_a1_transpose_out(
    __m512i h0, __m512i h1, __m512i t0, __m512i t1, __m512i out4[4])
{
    const __m512i a0 = _mm512_unpacklo_epi32(h0, h1); // [h0_0, h1_0, h0_1, h1_1 | ...]
    const __m512i a1 = _mm512_unpackhi_epi32(h0, h1); // [h0_2, h1_2, h0_3, h1_3 | ...]
    const __m512i b0 = _mm512_unpacklo_epi32(t0, t1); // [t0_0, t1_0, t0_1, t1_1 | ...]
    const __m512i b1 = _mm512_unpackhi_epi32(t0, t1); // [t0_2, t1_2, t0_3, t1_3 | ...]
    const __m512i q0 = _mm512_unpacklo_epi64(a0, b0); // lanes 0, 4, 8, 12
    const __m512i q1 = _mm512_unpackhi_epi64(a0, b0); // lanes 1, 5, 9, 13
    const __m512i q2 = _mm512_unpacklo_epi64(a1, b1); // lanes 2, 6, 10, 14
    const __m512i q3 = _mm512_unpackhi_epi64(a1, b1); // lanes 3, 7, 11, 15
    const __m512i p02_lo = _mm512_shuffle_i32x4(q0, q1, 0x44); // 0, 4, 1, 5
    const __m512i p02_hi = _mm512_shuffle_i32x4(q2, q3, 0x44); // 2, 6, 3, 7
    const __m512i p13_lo = _mm512_shuffle_i32x4(q0, q1, 0xEE); // 8, 12, 9, 13
    const __m512i p13_hi = _mm512_shuffle_i32x4(q2, q3, 0xEE); // 10, 14, 11, 15
    out4[0] = _mm512_shuffle_i32x4(p02_lo, p02_hi, 0x88);      // lanes 0, 1, 2, 3
    out4[1] = _mm512_shuffle_i32x4(p02_lo, p02_hi, 0xDD);      // lanes 4, 5, 6, 7
    out4[2] = _mm512_shuffle_i32x4(p13_lo, p13_hi, 0x88);      // lanes 8, 9, 10, 11
    out4[3] = _mm512_shuffle_i32x4(p13_lo, p13_hi, 0xDD);      // lanes 12, 13, 14, 15
}

// Encodes 16 Part 3 (op >= 128) wide-EVEX/VEX/legacy lanes into (h0, h1, t0, t1, m16) using 16-wide AVX-512!
// Lane bytes layout: [0..3]=EVEX/VEX/legacy prefixes, [4]=opcode, [5]=ModRM, [6]=SIB, [7]=0, [8..11]=disp, [12..15]=imm8.
static __attribute__((noinline)) void b4_a1_encode_wide16(
    __m512i c0, __m512i c1, __m512i c2, __mmask16 km_wide,
    __m512i* io_h0, __m512i* io_h1, __m512i* io_t0, __m512i* io_t1, __m512i* io_m16, __mmask16* io_rel)
{
    const __m512i v_zero = _mm512_setzero_si512();
    const __m512i v_1 = _mm512_set1_epi32(1);
    const __m512i v_2 = _mm512_set1_epi32(2);
    const __m512i v_3 = _mm512_set1_epi32(3);
    const __m512i v_4 = _mm512_set1_epi32(4);
    const __m512i v_5 = _mm512_set1_epi32(5);
    const __m512i v_7 = _mm512_set1_epi32(7);
    const __m512i v_15 = _mm512_set1_epi32(15);
    const __m512i v_31 = _mm512_set1_epi32(31);
    const __m512i v_255 = _mm512_set1_epi32(0xFF);

    const __m512i v_wop = _mm512_and_si512(_mm512_sub_epi32(_mm512_and_si512(c0, v_255), _mm512_set1_epi32(B4_OP_WIDE_BASE)), _mm512_set1_epi32(63));
    const __m512i op_z = _mm512_zextsi128_si512(_mm512_cvtepi32_epi8(v_wop));
    const __m512i v_opbyte = _mm512_cvtepu8_epi32(_mm512_castsi512_si128(_mm512_permutexvar_epi8(op_z, _mm512_load_si512((const void*)wf_wenc_tbl_op))));
    const __m512i v_enc = _mm512_cvtepu8_epi32(_mm512_castsi512_si128(_mm512_permutexvar_epi8(op_z, _mm512_load_si512((const void*)wf_wenc_tbl_enc))));
    const __m512i v_dmeta = _mm512_cvtepu8_epi32(_mm512_castsi512_si128(_mm512_permutexvar_epi8(op_z, _mm512_load_si512((const void*)wf_wenc_tbl_disp))));

    // Field unpacking from B4Insn (Part 3 mapping):
    // c0: op[7:0], vl_mask[15:8], mode_scale[23:16], imm8[31:24]
    // c1: dst_or_reg[7:0], base_or_rm[15:8], index[23:16], vvvv[31:24]
    const __m512i v_vl = _mm512_and_si512(_mm512_srli_epi32(c0, 8), v_3);
    const __m512i v_kmask = _mm512_and_si512(_mm512_srli_epi32(c0, 10), v_7);
    const __mmask16 km_zero = _mm512_test_epi32_mask(c0, _mm512_set1_epi32(1 << 13));
    const __mmask16 km_bcast = _mm512_test_epi32_mask(c0, _mm512_set1_epi32(1 << 14));
    const __mmask16 km_force32 = _mm512_test_epi32_mask(c0, _mm512_set1_epi32(1 << 15));
    const __m512i v_mode = _mm512_and_si512(_mm512_srli_epi32(c0, 16), v_7);
    const __m512i v_scale = _mm512_and_si512(_mm512_srli_epi32(c0, 19), v_3);
    const __mmask16 km_reloc = _mm512_mask_test_epi32_mask(km_wide, c0, _mm512_set1_epi32(1 << 21));
    const __m512i v_imm8 = _mm512_srli_epi32(c0, 24);

    const __m512i v_dst = _mm512_and_si512(c1, v_31);
    const __m512i v_rm = _mm512_and_si512(_mm512_srli_epi32(c1, 8), v_31);
    const __m512i v_idx = _mm512_and_si512(_mm512_srli_epi32(c1, 16), v_15);
    const __m512i v_disp = _mm512_maskz_mov_epi32(_knot_mask16(km_reloc), c2);

    const __m512i v_rext = _mm512_and_si512(_mm512_srli_epi32(v_dmeta, 3), v_3);
    const __mmask16 km_rext = _mm512_test_epi32_mask(v_rext, v_3);
    const __m512i v_vvvv = _mm512_mask_mov_epi32(_mm512_and_si512(_mm512_srli_epi32(c1, 24), v_31), km_rext, v_dst);
    const __m512i v_reg = _mm512_mask_mov_epi32(_mm512_mask_mov_epi32(v_dst, _mm512_cmpeq_epi32_mask(v_rext, v_1), v_1),
                                                _mm512_cmpeq_epi32_mask(v_rext, v_2), v_3);

    const __mmask16 km_mbase = _mm512_cmpeq_epi32_mask(v_mode, v_1);
    const __mmask16 km_mbidx = _mm512_cmpeq_epi32_mask(v_mode, v_2);
    const __mmask16 km_midx = _mm512_cmpeq_epi32_mask(v_mode, v_3);
    const __mmask16 km_mabs = _mm512_cmpeq_epi32_mask(v_mode, v_4);
    const __mmask16 km_mrip = _mm512_cmpeq_epi32_mask(v_mode, v_5);
    const __mmask16 km_disp_var = km_mbase | km_mbidx;
    const __mmask16 km_disp32_only = km_midx | km_mabs | km_mrip;
    const __mmask16 km_no_mrm = _mm512_test_epi32_mask(v_dmeta, _mm512_set1_epi32(0x80));
    const __mmask16 km_mreg = _kandn_mask16(km_no_mrm, _mm512_cmpeq_epi32_mask(v_mode, v_zero));

    // Exact EVEX disp8*N scaling shift
    const __m512i v_tmode = _mm512_and_si512(v_dmeta, v_7);
    __m512i v_shift = v_zero;
    v_shift = _mm512_mask_mov_epi32(v_shift, _mm512_cmpeq_epi32_mask(v_tmode, v_1), v_2);
    v_shift = _mm512_mask_mov_epi32(v_shift, _mm512_cmpeq_epi32_mask(v_tmode, v_2), v_3);
    v_shift = _mm512_mask_mov_epi32(v_shift, _mm512_cmpge_epu32_mask(v_tmode, v_3), _mm512_add_epi32(v_4, v_vl));
    v_shift = _mm512_mask_mov_epi32(v_shift, _kand_mask16(km_bcast, _mm512_cmpeq_epi32_mask(v_tmode, v_4)), v_2);
    v_shift = _mm512_mask_mov_epi32(v_shift, _kand_mask16(km_bcast, _mm512_cmpeq_epi32_mask(v_tmode, v_5)), v_3);

    const __m512i v_q = _mm512_srav_epi32(v_disp, v_shift);
    const __m512i v_q8 = _mm512_srai_epi32(_mm512_slli_epi32(v_q, 24), 24);
    const __mmask16 km_d8_exact = _mm512_mask_cmpeq_epi32_mask(km_disp_var, _mm512_sllv_epi32(v_q8, v_shift), v_disp);
    const __mmask16 km_disp_zero = _mm512_mask_testn_epi32_mask(km_disp_var, v_disp, v_disp);
    const __mmask16 km_base_rm5 = _mm512_mask_cmpeq_epi32_mask(km_disp_var, _mm512_and_si512(v_rm, v_7), v_5);
    const __mmask16 km_d0 = _kandn_mask16(km_base_rm5 | km_force32, km_disp_zero);
    const __mmask16 km_d8 = _kandn_mask16(km_d0 | km_force32, km_d8_exact);
    const __mmask16 km_d32 = km_disp32_only | _kandn_mask16(km_d0 | km_d8, km_disp_var);

    // ModRM & SIB
    const __mmask16 km_base_rm4 = _mm512_mask_cmpeq_epi32_mask(km_mbase, _mm512_and_si512(v_rm, v_7), v_4);
    const __mmask16 km_has_sib = km_base_rm4 | km_mbidx | km_midx | km_mabs;
    const __m512i sib_si = _mm512_or_si512(_mm512_slli_epi32(v_scale, 6), _mm512_slli_epi32(_mm512_and_si512(v_idx, v_7), 3));
    __m512i v_sib = _mm512_set1_epi32(0x24);
    v_sib = _mm512_mask_or_epi32(v_sib, km_mbidx, sib_si, _mm512_and_si512(v_rm, v_7));
    v_sib = _mm512_mask_or_epi32(v_sib, km_midx, sib_si, v_5);
    v_sib = _mm512_mask_mov_epi32(v_sib, km_mabs, _mm512_set1_epi32(0x25));

    __m512i v_mod = v_zero;
    v_mod = _mm512_mask_mov_epi32(v_mod, km_mreg, _mm512_set1_epi32(0xC0));
    v_mod = _mm512_mask_mov_epi32(v_mod, km_d8, _mm512_set1_epi32(0x40));
    v_mod = _mm512_mask_mov_epi32(v_mod, _kand_mask16(km_d32, km_disp_var), _mm512_set1_epi32(0x80));
    __m512i v_mrm_rm = _mm512_and_si512(v_rm, v_7);
    v_mrm_rm = _mm512_mask_mov_epi32(v_mrm_rm, km_has_sib, v_4);
    v_mrm_rm = _mm512_mask_mov_epi32(v_mrm_rm, km_mrip, v_5);
    const __m512i v_modrm = _mm512_ternarylogic_epi32(v_mod, _mm512_slli_epi32(_mm512_and_si512(v_reg, v_7), 3), v_mrm_rm, 0xFE);

    // Kind: EVEX(1), VEX(2), LEGACY(3), NONE(0)
    const __m512i v_kind = _mm512_and_si512(v_enc, v_3);
    const __mmask16 km_evex = _mm512_cmpeq_epi32_mask(v_kind, v_1);
    const __mmask16 km_vex = _mm512_cmpeq_epi32_mask(v_kind, v_2);
    const __mmask16 km_leg = _mm512_cmpeq_epi32_mask(v_kind, v_3);
    const __mmask16 km_none = _mm512_cmpeq_epi32_mask(v_kind, v_zero);
    const __mmask16 km_nop = _mm512_cmpeq_epi32_mask(v_wop, v_zero);

    const __m512i v_mm = _mm512_and_si512(_mm512_srli_epi32(v_enc, 2), v_3);
    const __m512i v_pp = _mm512_and_si512(_mm512_srli_epi32(v_enc, 4), v_3);
    const __m512i v_w = _mm512_and_si512(_mm512_srli_epi32(v_enc, 6), v_1);
    const __mmask16 km_imm = _mm512_test_epi32_mask(v_enc, _mm512_set1_epi32(0x80));

    // Register high bits
    const __m512i b_r = _mm512_and_si512(_mm512_srli_epi32(v_reg, 3), v_1);
    const __m512i b_rp = _mm512_and_si512(_mm512_srli_epi32(v_reg, 4), v_1);
    const __mmask16 km_has_base = km_mreg | km_disp_var;
    const __m512i b_b = _mm512_maskz_and_epi32(km_has_base, _mm512_srli_epi32(v_rm, 3), v_1);
    const __m512i b_rm4 = _mm512_maskz_and_epi32(km_mreg, _mm512_srli_epi32(v_rm, 4), v_1);
    const __m512i b_x = _mm512_or_si512(_mm512_maskz_and_epi32(km_mbidx | km_midx, _mm512_srli_epi32(v_idx, 3), v_1), b_rm4);
    const __mmask16 km_use_v = _mm512_test_epi32_mask(v_dmeta, _mm512_set1_epi32(0x20));
    const __m512i v_v4 = _mm512_maskz_and_epi32(km_use_v, v_vvvv, v_15);
    const __m512i b_vp = _mm512_maskz_and_epi32(km_use_v, _mm512_srli_epi32(v_vvvv, 4), v_1);

    // EVEX 4 bytes: 62 | P0 | P1 | P2
    const __m512i ev_p0 = _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_r, v_1), 7),
                          _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_x, v_1), 6),
                          _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_b, v_1), 5),
                          _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_rp, v_1), 4), v_mm))));
    const __m512i ev_p1 = _mm512_or_si512(_mm512_slli_epi32(v_w, 7),
                          _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(v_v4, v_15), 3), _mm512_or_si512(v_4, v_pp)));
    const __m512i ev_p2 = _mm512_or_si512(_mm512_maskz_mov_epi32(km_zero, _mm512_set1_epi32(0x80)),
                          _mm512_or_si512(_mm512_slli_epi32(v_vl, 5),
                          _mm512_or_si512(_mm512_maskz_mov_epi32(km_bcast, _mm512_set1_epi32(0x10)),
                          _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_vp, v_1), 3), v_kmask))));
    const __m512i h0_evex = _mm512_or_si512(_mm512_set1_epi32(0x62),
                            _mm512_or_si512(_mm512_slli_epi32(ev_p0, 8),
                            _mm512_or_si512(_mm512_slli_epi32(ev_p1, 16), _mm512_slli_epi32(ev_p2, 24))));

    // VEX2 (C5 in byte 2, byte 3 = vex2) vs VEX3 (C4 in byte 1, byte 2 = p0, byte 3 = p1)
    const __mmask16 km_vex2 = _kand_mask16(km_vex, _kand_mask16(_mm512_cmpeq_epi32_mask(v_mm, v_1),
                              _mm512_testn_epi32_mask(_mm512_or_si512(v_w, _mm512_or_si512(b_x, b_b)), v_1)));
    const __m512i v_vl_vex = _mm512_maskz_and_epi32(_mm512_test_epi32_mask(v_dmeta, _mm512_set1_epi32(0x40)), v_vl, v_1);
    const __m512i vx_p0 = _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_r, v_1), 7),
                          _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_x, v_1), 6),
                          _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_b, v_1), 5), v_mm)));
    const __m512i vx_p1 = _mm512_or_si512(_mm512_slli_epi32(v_w, 7),
                          _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(v_v4, v_15), 3),
                          _mm512_or_si512(_mm512_slli_epi32(v_vl_vex, 2), v_pp)));
    const __m512i vx2_b = _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_r, v_1), 7),
                          _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(v_v4, v_15), 3),
                          _mm512_or_si512(_mm512_slli_epi32(v_vl_vex, 2), v_pp)));
    const __m512i h0_vex3 = _mm512_or_si512(_mm512_set1_epi32(0xC4 << 8),
                            _mm512_or_si512(_mm512_slli_epi32(vx_p0, 16), _mm512_slli_epi32(vx_p1, 24)));
    const __m512i h0_vex2 = _mm512_or_si512(_mm512_set1_epi32(0xC5 << 16), _mm512_slli_epi32(vx2_b, 24));

    // Legacy: byte 0 = 66/F3/F2, byte 1 = REX, byte 2 = 0F, byte 3 = 38/3A
    const __m512i leg_pf_lut = _mm512_setr_epi32(0, 0x66, 0xF3, 0xF2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    const __m512i leg_pf = _mm512_permutexvar_epi32(v_pp, leg_pf_lut);
    const __m512i leg_rex_bits = _mm512_or_si512(_mm512_slli_epi32(v_w, 3),
                                 _mm512_or_si512(_mm512_slli_epi32(b_r, 2), _mm512_or_si512(_mm512_slli_epi32(b_x, 1), b_b)));
    const __mmask16 km_lpf = _kand_mask16(km_leg, _mm512_test_epi32_mask(v_pp, v_3));
    const __mmask16 km_lrex = _kand_mask16(km_leg, _mm512_test_epi32_mask(leg_rex_bits, v_15));
    const __mmask16 km_l0f = _kand_mask16(km_leg, _mm512_test_epi32_mask(v_mm, v_3));
    const __mmask16 km_l38 = _kand_mask16(km_leg, _mm512_cmpeq_epi32_mask(v_mm, v_2));
    const __mmask16 km_l3a = _kand_mask16(km_leg, _mm512_cmpeq_epi32_mask(v_mm, v_3));
    const __m512i v_l3_byte = _mm512_mask_mov_epi32(_mm512_set1_epi32(0x3A << 24), km_l38, _mm512_set1_epi32(0x38 << 24));
    const __m512i h0_leg = _mm512_or_si512(leg_pf,
                           _mm512_or_si512(_mm512_slli_epi32(_mm512_or_si512(leg_rex_bits, _mm512_set1_epi32(0x40)), 8),
                           _mm512_or_si512(_mm512_set1_epi32(0x0F << 16), v_l3_byte)));

    __m512i h0 = _mm512_mask_mov_epi32(h0_leg, km_vex, _mm512_mask_mov_epi32(h0_vex3, km_vex2, h0_vex2));
    h0 = _mm512_mask_mov_epi32(h0, km_evex, h0_evex);
    const __m512i h1 = _mm512_or_si512(v_opbyte, _mm512_or_si512(_mm512_slli_epi32(v_modrm, 8), _mm512_slli_epi32(v_sib, 16)));
    const __m512i t0 = _mm512_mask_mov_epi32(v_disp, km_d8, v_q8);
    const __m512i t1 = v_imm8;

    // 16-bit byte mask
    __m512i m = _mm512_set1_epi32(0x10); // opcode at byte 4
    m = _mm512_mask_or_epi32(m, km_evex, m, _mm512_set1_epi32(0x0F));
    m = _mm512_mask_or_epi32(m, _kandn_mask16(km_vex2, km_vex), m, _mm512_set1_epi32(0x0E));
    m = _mm512_mask_or_epi32(m, km_vex2, m, _mm512_set1_epi32(0x0C));
    m = _mm512_mask_or_epi32(m, km_lpf, m, _mm512_set1_epi32(0x01));
    m = _mm512_mask_or_epi32(m, km_lrex, m, _mm512_set1_epi32(0x02));
    m = _mm512_mask_or_epi32(m, km_l0f, m, _mm512_set1_epi32(0x04));
    m = _mm512_mask_or_epi32(m, km_l38 | km_l3a, m, _mm512_set1_epi32(0x08));
    m = _mm512_mask_or_epi32(m, _kandn_mask16(km_no_mrm, ~km_none), m, _mm512_set1_epi32(0x20));
    m = _mm512_mask_or_epi32(m, km_has_sib, m, _mm512_set1_epi32(0x40));
    m = _mm512_mask_or_epi32(m, km_d8, m, _mm512_set1_epi32(0x0100));
    m = _mm512_mask_or_epi32(m, km_d32, m, _mm512_set1_epi32(0x0F00));
    m = _mm512_mask_or_epi32(m, km_imm, m, _mm512_set1_epi32(0x1000));
    m = _mm512_mask_mov_epi32(m, km_nop, v_zero);

    *io_h0 = _mm512_mask_mov_epi32(*io_h0, km_wide, h0);
    *io_h1 = _mm512_mask_mov_epi32(*io_h1, km_wide, h1);
    *io_t0 = _mm512_mask_mov_epi32(*io_t0, km_wide, t0);
    *io_t1 = _mm512_mask_mov_epi32(*io_t1, km_wide, t1);
    *io_m16 = _mm512_mask_mov_epi32(*io_m16, km_wide, m);
    *io_rel |= km_reloc;
}

// Encodes 16 Part 1/2/3 instructions into 4 ZMMs (out4[4] = 4 x 64B = 16 x 16B lanes) and 16-bit masks (out_m16[16]).
static inline __attribute__((always_inline)) void b4_a1_encode16(
    const B4Insn* src, __mmask16 km_live, bool relax, __m512i out4[4], uint16_t out_m16[16],
    uint16_t* out_bm, uint16_t* out_jm, uint16_t* out_rm)
{
    const __m512i idx_01 = _mm512_setr_epi32(0, 4, 8, 12, 16, 20, 24, 28, 1, 5, 9, 13, 17, 21, 25, 29);
    const __m512i idx_23 = _mm512_setr_epi32(2, 6, 10, 14, 18, 22, 26, 30, 3, 7, 11, 15, 19, 23, 27, 31);
    const __m512i v_zero = _mm512_setzero_si512();
    const __m512i v_1 = _mm512_set1_epi32(1);
    const __m512i v_2 = _mm512_set1_epi32(2);
    const __m512i v_3 = _mm512_set1_epi32(3);
    const __m512i v_4 = _mm512_set1_epi32(4);
    const __m512i v_5 = _mm512_set1_epi32(5);
    const __m512i v_7 = _mm512_set1_epi32(7);
    const __m512i v_8 = _mm512_set1_epi32(8);
    const __m512i v_15 = _mm512_set1_epi32(15);
    const __m512i v_128 = _mm512_set1_epi32(128);
    const __m512i v_255 = _mm512_set1_epi32(255);

    // Load 16 B4Insn (256 bytes = 4 ZMMs); input has >= 64 zero-padded tail records so unmasked loads are safe.
    const __m512i r0 = _mm512_loadu_si512((const void*)(src));
    const __m512i r1 = _mm512_loadu_si512((const void*)(src + 4));
    const __m512i r2 = _mm512_loadu_si512((const void*)(src + 8));
    const __m512i r3 = _mm512_loadu_si512((const void*)(src + 12));

    const __m512i t01 = _mm512_permutex2var_epi32(r0, idx_01, r1);
    const __m512i t23 = _mm512_permutex2var_epi32(r2, idx_01, r3);
    const __m512i u01 = _mm512_permutex2var_epi32(r0, idx_23, r1);
    const __m512i u23 = _mm512_permutex2var_epi32(r2, idx_23, r3);
    const __m512i c0 = _mm512_shuffle_i32x4(t01, t23, 0x44); // op, width, cc_scale, flags
    const __m512i c1 = _mm512_shuffle_i32x4(t01, t23, 0xEE); // reg, rm, index, vvvv
    const __m512i c2 = _mm512_shuffle_i32x4(u01, u23, 0x44); // disp
    const __m512i c3 = _mm512_shuffle_i32x4(u01, u23, 0xEE); // imm

    const __m512i v_op = _mm512_and_si512(c0, v_255);
    const __mmask16 km_wide = _mm512_mask_cmpge_epu32_mask(km_live, v_op, v_128);
    const __mmask16 km_std = _kandn_mask16(km_wide, km_live);

    __m512i h0 = v_zero;
    __m512i h1 = v_zero;
    __m512i t0 = v_zero;
    __m512i t1 = v_zero;
    __m512i m16 = v_zero;
    __mmask16 km_bm = 0u;
    __mmask16 km_jm = 0u;
    __mmask16 km_rm = 0u;

    if (BUSTER_LIKELY(km_std != 0u))
    {
        const __m512i v_w = _mm512_and_si512(_mm512_srli_epi32(c0, 8), v_255);
        const __m512i v_cs = _mm512_and_si512(_mm512_srli_epi32(c0, 16), v_255);
        const __m512i v_fl = _mm512_srli_epi32(c0, 24);
        const __m512i v_cc = _mm512_and_si512(v_cs, v_15);
        const __m512i v_scale = _mm512_and_si512(_mm512_srli_epi32(v_cs, 4), v_3);

        const __m512i v_reg_raw = _mm512_and_si512(c1, v_255);
        const __m512i v_rm_raw = _mm512_and_si512(_mm512_srli_epi32(c1, 8), v_255);
        const __m512i v_idx_raw = _mm512_and_si512(_mm512_srli_epi32(c1, 16), v_255);
        const __m512i v_vv_raw = _mm512_srli_epi32(c1, 24);

        const __m512i v_op_clamped = _mm512_maskz_mov_epi32(km_std, v_op);
        const __m512i v_kind = b4_a1_lut128(b4_tbl_kind, v_op_clamped);
        const __m512i v_op0 = b4_a1_lut128(b4_tbl_op0, v_op_clamped);
        const __m512i v_aux = b4_a1_lut128(b4_tbl_aux, v_op_clamped);
        const __m512i v_tf = b4_a1_lut128(b4_tbl_flag, v_op_clamped);

        const __mmask16 km_mem = _mm512_mask_test_epi32_mask(km_std, v_fl, v_1);
        const __mmask16 km_store = _mm512_mask_test_epi32_mask(km_std, v_fl, v_2);
        const __mmask16 km_fimm = _mm512_mask_test_epi32_mask(km_std, v_fl, v_4);
        const __mmask16 km_rip = _mm512_mask_test_epi32_mask(km_mem, v_fl, v_8);
        const __mmask16 km_riplbl = _mm512_mask_test_epi32_mask(km_rip, v_fl, _mm512_set1_epi32(16));
        const __mmask16 km_w1 = _mm512_cmpeq_epi32_mask(v_w, v_1);
        const __mmask16 km_w2 = _mm512_cmpeq_epi32_mask(v_w, v_2);
        const __mmask16 km_w8 = _mm512_cmpeq_epi32_mask(v_w, v_8);

        const __mmask16 km_plain = _mm512_cmpeq_epi32_mask(v_kind, v_1);
        const __mmask16 km_pp = _mm512_cmpeq_epi32_mask(v_kind, v_2);
        const __mmask16 km_mov = _mm512_cmpeq_epi32_mask(v_kind, v_3);
        const __mmask16 km_movabs = _mm512_cmpeq_epi32_mask(v_kind, v_4);
        const __mmask16 km_alu = _mm512_cmpeq_epi32_mask(v_kind, v_5);
        const __mmask16 km_test = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(6));
        const __mmask16 km_shift = _mm512_cmpeq_epi32_mask(v_kind, v_7);
        const __mmask16 km_unary = _mm512_cmpeq_epi32_mask(v_kind, v_8);
        const __mmask16 km_imuli = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(10));
        const __mmask16 km_lock = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(11));
        const __mmask16 km_br = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(12));
        const __mmask16 km_call = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(13));
        const __mmask16 km_ind = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(14));
        const __mmask16 km_jmptbl = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(15));
        const __mmask16 km_bmi = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(16));
        const __mmask16 km_vex = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(17));
        const __mmask16 km_raw = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(18));
        const __mmask16 km_rawp = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(19));

        const __mmask16 km_jcc = _kand_mask16(km_br, _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_JCC)));
        const __mmask16 km_jmp = _kandn_mask16(km_jcc, km_br);
        const __mmask16 km_imm8_fit = _mm512_cmplt_epu32_mask(_mm512_add_epi32(c3, v_128), _mm512_set1_epi32(256));

        // Short-form predicates (#5239):
        //   - movb $imm8, %r8 (B0+r), movw/l $imm, %r (B8+r), movq $imm32>=0, %r64 -> movl $imm32, %r32 (B8+r, no REX.W)
        const __mmask16 km_mov_i = _kand_mask16(km_mov, km_fimm);
        const __mmask16 km_mov_i_reg = _kandn_mask16(km_mem, km_mov_i);
        const __mmask16 km_mov_b8 = _kand_mask16(km_mov_i_reg, _kor_mask16(~km_w8, _mm512_cmpge_epi32_mask(c3, v_zero)));
        const __mmask16 km_mov_sx64 = _kandn_mask16(km_mov_b8, km_mov_i_reg);

        //   - ALU imm: short imm8 (83 /ext ib), short acc (base+4/5 ib/id)
        const __mmask16 km_alu_i = _kand_mask16(km_alu, km_fimm);
        const __mmask16 km_alu_i8 = _kand_mask16(km_alu_i, _kandn_mask16(km_w1, km_imm8_fit));
        const __mmask16 km_rm0 = _mm512_testn_epi32_mask(v_rm_raw, v_15);
        const __mmask16 km_alu_acc = _kandn_mask16(km_mem | km_alu_i8, _kand_mask16(km_alu_i, km_rm0));
        const __mmask16 km_test_i = _kand_mask16(km_test, km_fimm);
        const __mmask16 km_test_acc = _kandn_mask16(km_mem, _kand_mask16(km_test_i, km_rm0));
        const __mmask16 km_sh_i = _kand_mask16(km_shift, km_fimm);
        const __mmask16 km_sh_1 = _kand_mask16(km_sh_i, _mm512_cmpeq_epi32_mask(_mm512_and_si512(c3, v_255), v_1));
        const __mmask16 km_imuli_8 = _kand_mask16(km_imuli, km_imm8_fit);

        //   - XCHG short form (90+r for 64-bit reg-reg when one operand is rax and other != rax)
        const __mmask16 km_xchg_any = _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_XCHG));
        const __mmask16 km_xchg_rr = _kandn_mask16(km_mem, km_xchg_any);
        const __mmask16 km_xchg_ax = _kand_mask16(_kand_mask16(km_xchg_rr, km_w8),
                                     _kand_mask16(_mm512_cmpneq_epi32_mask(v_reg_raw, v_rm_raw),
                                                  _kor_mask16(_mm512_testn_epi32_mask(v_reg_raw, v_15), km_rm0)));

        // Register selection for ModRM.reg / ModRM.rm / index / vvvv
        // Note: BLSR/BLSI store dest in vvvv and have ModRM.reg = ext (1 or 3).
        // VEX commutative/VMOVAPS swap when VEX2 would be saved (rm >= 8 && reg/vvvv < 8 && !mem).
        const __mmask16 km_vex_any = km_bmi | km_vex;
        const __mmask16 km_evex64 = _kand_mask16(_mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_VMOVUPS)), _mm512_cmpeq_epi32_mask(v_w, _mm512_set1_epi32(64)));
        const __mmask16 km_vex_only = _kandn_mask16(km_evex64, km_vex_any);
        const __mmask16 km_use_ext = km_alu_i | km_test_i | km_shift | km_unary | km_ind | km_jmptbl | km_mov_i |
                                     _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_SETCC)) |
                                     _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_BLSR)) |
                                     _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_BLSI));

        __m512i v_reg = _mm512_and_si512(v_reg_raw, v_15);
        __m512i v_rm = _mm512_and_si512(v_rm_raw, v_15);
        __m512i v_vv = _mm512_and_si512(v_vv_raw, v_15);
        // For XCHG short form, put the non-zero reg in v_rm
        v_rm = _mm512_mask_or_epi32(v_rm, km_xchg_ax, v_reg, v_rm);

        // VEX swap optimization (matches Clang shortest VEX2 encoding!)
        const __mmask16 km_vswap_cand = _kandn_mask16(km_mem, _kand_mask16(km_vex_only, _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_VEX_SWAP))));
        const __mmask16 km_vmovaps = _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_VMOVAPS));
        const __mmask16 km_rm_hi = _mm512_test_epi32_mask(v_rm, v_8);
        const __mmask16 km_vturn = _kand_mask16(_kand_mask16(km_vswap_cand, km_vmovaps), _kand_mask16(km_rm_hi, _mm512_testn_epi32_mask(v_reg, v_8)));
        const __mmask16 km_vcomm = _kand_mask16(_kandn_mask16(km_vmovaps, km_vswap_cand), _kand_mask16(km_rm_hi, _mm512_testn_epi32_mask(v_vv, v_8)));
        const __m512i old_rm = v_rm;
        v_rm = _mm512_mask_mov_epi32(_mm512_mask_mov_epi32(v_rm, km_vcomm, v_vv), km_vturn, v_reg);
        v_vv = _mm512_mask_mov_epi32(v_vv, km_vcomm, old_rm);
        v_reg = _mm512_mask_mov_epi32(v_reg, km_vturn, old_rm);

        // Memory addressing: ModRM + SIB + disp size
        const __mmask16 km_has_idx = _kand_mask16(km_mem, _mm512_cmpneq_epi32_mask(v_idx_raw, v_255)) | km_jmptbl;
        const __m512i v_idx = _mm512_and_si512(v_idx_raw, v_15);
        const __m512i v_base7 = _mm512_and_si512(v_rm, v_7);

        // Disp sizing: EVEX64 scales by 64, others by 1
        const __m512i v_d_shift = _mm512_maskz_mov_epi32(km_evex64, _mm512_set1_epi32(6));
        const __m512i v_dq = _mm512_srav_epi32(c2, v_d_shift);
        const __m512i v_dq8 = _mm512_srai_epi32(_mm512_slli_epi32(v_dq, 24), 24);
        const __mmask16 km_d8_ok = _mm512_mask_cmpeq_epi32_mask(km_mem, _mm512_sllv_epi32(v_dq8, v_d_shift), c2);
        const __mmask16 km_d_zero = _mm512_mask_testn_epi32_mask(km_mem, c2, c2);
        const __mmask16 km_d0 = _kandn_mask16(km_rip, _mm512_mask_cmpneq_epi32_mask(km_d_zero, v_base7, v_5));
        const __mmask16 km_d8 = _kandn_mask16(km_d0 | km_rip, km_d8_ok);
        const __mmask16 km_d32 = _kandn_mask16(km_d0 | km_d8, km_mem) | km_jmptbl;

        const __mmask16 km_sib = _kandn_mask16(km_rip, km_has_idx | _mm512_mask_cmpeq_epi32_mask(km_mem, v_base7, v_4)) | km_jmptbl;
        __m512i v_mod = _mm512_mask_mov_epi32(_mm512_set1_epi32(0xC0), km_mem | km_jmptbl, v_zero);
        v_mod = _mm512_mask_mov_epi32(v_mod, km_d8, _mm512_set1_epi32(0x40));
        v_mod = _mm512_mask_mov_epi32(v_mod, _kandn_mask16(km_rip | km_jmptbl, km_d32), _mm512_set1_epi32(0x80));

        // ModRM.reg field: either v_reg or opcode /ext
        __m512i v_ext = _mm512_and_si512(v_aux, v_7);
        v_ext = _mm512_mask_mov_epi32(v_ext, km_mov_i | km_test_i | _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_SETCC)), v_zero);
        v_ext = _mm512_mask_mov_epi32(v_ext, _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_BLSR)), v_1);
        v_ext = _mm512_mask_mov_epi32(v_ext, _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_BLSI)), v_3);
        const __m512i v_mrm_reg = _mm512_mask_mov_epi32(_mm512_and_si512(v_reg, v_7), km_use_ext, v_ext);
        __m512i v_mrm_rm = _mm512_mask_mov_epi32(v_base7, km_sib, v_4);
        v_mrm_rm = _mm512_mask_mov_epi32(v_mrm_rm, km_rip, v_5);
        const __m512i v_modrm = _mm512_ternarylogic_epi32(v_mod, _mm512_slli_epi32(v_mrm_reg, 3), v_mrm_rm, 0xFE);

        // SIB byte
        const __m512i v_sib_scale = _mm512_mask_mov_epi32(v_scale, km_jmptbl, v_3);
        const __m512i v_sib_idx = _mm512_mask_mov_epi32(_mm512_set1_epi32(4), km_has_idx, _mm512_and_si512(v_idx, v_7));
        const __m512i v_sib_base = _mm512_mask_mov_epi32(v_base7, km_jmptbl, v_5);
        const __m512i v_sib = _mm512_ternarylogic_epi32(_mm512_slli_epi32(v_sib_scale, 6), _mm512_slli_epi32(v_sib_idx, 3), v_sib_base, 0xFE);

        // Opcode byte computation
        __m512i v_opc = v_op0;
        // MOV: load w1 -> 8A, store -> 88(w1)/89, imm->mem -> C6(w1)/C7, mov_b8 -> B0(w1)/B8+rm, mov_sx64 -> C7
        v_opc = _mm512_mask_mov_epi32(v_opc, _kand_mask16(_kandn_mask16(km_store | km_fimm, km_mov), km_w1), _mm512_set1_epi32(0x8A));
        v_opc = _mm512_mask_mov_epi32(v_opc, _kand_mask16(km_mov, km_store), _mm512_mask_mov_epi32(_mm512_set1_epi32(0x89), km_w1, _mm512_set1_epi32(0x88)));
        v_opc = _mm512_mask_mov_epi32(v_opc, _kand_mask16(km_mov_i, km_mem), _mm512_mask_mov_epi32(_mm512_set1_epi32(0xC7), km_w1, _mm512_set1_epi32(0xC6)));
        v_opc = _mm512_mask_mov_epi32(v_opc, km_mov_sx64, _mm512_set1_epi32(0xC7));
        v_opc = _mm512_mask_or_epi32(v_opc, km_mov_b8, _mm512_mask_mov_epi32(_mm512_set1_epi32(0xB8), km_w1, _mm512_set1_epi32(0xB0)), v_base7);
        // PUSHPOP / MOVABS / XCHG_AX: op + rm7
        v_opc = _mm512_mask_or_epi32(v_opc, km_pp | km_movabs, v_op0, v_base7);
        v_opc = _mm512_mask_or_epi32(v_opc, km_xchg_ax, _mm512_set1_epi32(0x90), v_base7);
        // ALU: RM=base+3 (w1:base+2), MR=base+1 (w1:base+0), IMM: 80(w1)/83(i8)/81(i32), ACC: base+4(w1)/base+5
        const __m512i alu_rm_add = _mm512_mask_mov_epi32(_mm512_mask_mov_epi32(v_3, km_w1, v_2), km_store, _mm512_mask_mov_epi32(v_1, km_w1, v_zero));
        v_opc = _mm512_mask_add_epi32(v_opc, _kandn_mask16(km_fimm, km_alu), v_op0, alu_rm_add);
        v_opc = _mm512_mask_mov_epi32(v_opc, km_alu_i, _mm512_mask_mov_epi32(_mm512_set1_epi32(0x81), km_w1, _mm512_set1_epi32(0x80)));
        v_opc = _mm512_mask_mov_epi32(v_opc, km_alu_i8, _mm512_set1_epi32(0x83));
        v_opc = _mm512_mask_add_epi32(v_opc, km_alu_acc, v_op0, _mm512_mask_mov_epi32(v_5, km_w1, v_4));
        // TEST: reg-reg 84(w1)/85, imm F6(w1)/F7, acc A8(w1)/A9
        v_opc = _mm512_mask_mov_epi32(v_opc, _kand_mask16(_kandn_mask16(km_fimm, km_test), km_w1), _mm512_set1_epi32(0x84));
        v_opc = _mm512_mask_mov_epi32(v_opc, km_test_i, _mm512_mask_mov_epi32(_mm512_set1_epi32(0xF7), km_w1, _mm512_set1_epi32(0xF6)));
        v_opc = _mm512_mask_mov_epi32(v_opc, km_test_acc, _mm512_mask_mov_epi32(_mm512_set1_epi32(0xA9), km_w1, _mm512_set1_epi32(0xA8)));
        // SHIFT: CL -> D3, imm1 -> D1, imm8 -> C1 (and -1 for 8-bit SHIFT/UNARY/LOCK/XCHG!)
        v_opc = _mm512_mask_mov_epi32(v_opc, _kandn_mask16(km_fimm, km_shift), _mm512_set1_epi32(0xD3));
        v_opc = _mm512_mask_mov_epi32(v_opc, km_sh_1, _mm512_set1_epi32(0xD1));
        v_opc = _mm512_mask_sub_epi32(v_opc, _kand_mask16(km_w1, km_shift | km_unary | km_lock | km_xchg_any), v_opc, v_1);
        // IMUL_IMM: 6B if imm8 else 69
        v_opc = _mm512_mask_mov_epi32(v_opc, km_imuli_8, _mm512_set1_epi32(0x6B));
        // CC ops (SETCC, CMOVCC, JCC): op |= cc
        v_opc = _mm512_mask_or_epi32(v_opc, _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_CC)), v_opc, v_cc);
        // VEX store ops: VMOVS/VMOVUPS +1, VMOVD/VMOVQ +0x10; VMOVAPS turn +1
        const __mmask16 km_vstore = _kand_mask16(km_vex, _kand_mask16(km_store, _mm512_test_epi32_mask(v_aux, _mm512_set1_epi32(0x40))));
        const __mmask16 km_vmovdq = _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_VMOVD)) | _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_VMOVQ));
        v_opc = _mm512_mask_add_epi32(v_opc, km_vstore, v_opc, _mm512_mask_mov_epi32(v_1, km_vmovdq, _mm512_set1_epi32(0x10)));
        v_opc = _mm512_mask_add_epi32(v_opc, km_vturn, v_opc, v_1);
        // Encode-only mode (!relax): JMP is E9 rel32, JCC is 0F 80+cc rel32!
        if (!relax)
        {
            v_opc = _mm512_mask_mov_epi32(v_opc, km_jmp, _mm512_set1_epi32(0xE9));
            v_opc = _mm512_mask_or_epi32(v_opc, km_jcc, _mm512_set1_epi32(0x80), v_cc);
        }

        // Prefixes (Legacy 66/F0 + REX + 0F, VEX2/VEX3, EVEX64)
        const __mmask16 km_no_modrm = km_plain | km_pp | km_movabs | km_mov_b8 | km_alu_acc | km_test_acc | km_xchg_ax | km_br | km_call | km_raw | km_rawp;
        const __mmask16 km_rex_w = _kandn_mask16(km_mov_b8, _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_W64)) |
                                   _kand_mask16(km_w8, _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_W8))));
        const __mmask16 km_has_reg = _kandn_mask16(km_use_ext | km_no_modrm, km_std);
        const __mmask16 km_has_base = _kandn_mask16(km_plain | km_br | km_call | km_rip | km_jmptbl | km_alu_acc | km_test_acc | km_raw | km_rawp, km_std);
        const __m512i b_r = _mm512_maskz_and_epi32(km_has_reg, _mm512_srli_epi32(v_reg, 3), v_1);
        const __m512i b_x = _mm512_maskz_and_epi32(km_has_idx, _mm512_srli_epi32(v_idx, 3), v_1);
        const __m512i b_b = _mm512_maskz_and_epi32(km_has_base, _mm512_srli_epi32(v_rm, 3), v_1);
        const __m512i v_rex_bits = _mm512_or_si512(_mm512_maskz_mov_epi32(km_rex_w, v_8),
                                   _mm512_or_si512(_mm512_slli_epi32(b_r, 2), _mm512_or_si512(_mm512_slli_epi32(b_x, 1), b_b)));
        // Byte-reg REX requirement for spl/bpl/sil/dil (reg 4..7)
        const __mmask16 km_breg = _kand_mask16(km_has_reg, _kand_mask16(km_w1, _mm512_cmpge_epu32_mask(v_reg, v_4)));
        const __mmask16 km_brm = _kandn_mask16(km_mem, _kand_mask16(km_has_base, _kand_mask16(
                                 km_w1 | _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_BRM)), _mm512_cmpge_epu32_mask(v_rm, v_4))));
        const __mmask16 km_need_rex = _kandn_mask16(km_vex_any | km_raw | km_rawp, _mm512_test_epi32_mask(v_rex_bits, v_15) | km_breg | km_brm);
        const __mmask16 km_pf66 = _kand_mask16(km_w2, _kandn_mask16(km_vex_any | km_raw | km_rawp, km_std));
        const __mmask16 km_0f = _kandn_mask16(km_vex_any, _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_0F)) | (relax ? 0u : km_jcc));

        // Legacy head bytes [0..3]: pf0 (66 or F0), REX, 0F, 0
        const __m512i leg_pf0 = _mm512_mask_mov_epi32(_mm512_maskz_mov_epi32(km_pf66, _mm512_set1_epi32(0x66)), km_lock, _mm512_set1_epi32(0xF0));
        const __m512i h0_leg = _mm512_or_si512(leg_pf0,
                               _mm512_or_si512(_mm512_slli_epi32(_mm512_or_si512(v_rex_bits, _mm512_set1_epi32(0x40)), 8),
                               _mm512_set1_epi32(0x0F << 16)));

        // VEX2/VEX3/EVEX64 head bytes for Part 2 BMI/VEX ops
        __m512i h0_all = h0_leg;
        __mmask16 km_vex2 = 0u;
        if (BUSTER_UNLIKELY(km_vex_any != 0u))
        {
            const __mmask16 km_fp_pp = _mm512_test_epi32_mask(v_aux, v_4);
            const __mmask16 km_ucomi = _kand_mask16(km_fp_pp, _mm512_test_epi32_mask(v_aux, v_8));
            __m512i v_pp_v = _mm512_and_si512(v_aux, v_3);
            v_pp_v = _mm512_mask_mov_epi32(v_pp_v, km_fp_pp, _mm512_mask_mov_epi32(v_2, km_w8, v_3));
            v_pp_v = _mm512_mask_mov_epi32(v_pp_v, km_ucomi, _mm512_maskz_mov_epi32(km_w8, v_1));
            const __mmask16 km_vw = _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_W64)) |
                                    (_kandn_mask16(km_fp_pp, _mm512_test_epi32_mask(v_aux, v_8))) |
                                    _kand_mask16(km_w8, _mm512_test_epi32_mask(v_aux, _mm512_set1_epi32(0x10)));
            const __m512i v_vw = _mm512_maskz_mov_epi32(km_vw, v_1);
            const __m512i v_map = _mm512_mask_mov_epi32(v_1, km_bmi, v_2);
            const __mmask16 km_use_vv = _mm512_test_epi32_mask(v_aux, _mm512_set1_epi32(0x20));
            const __m512i v_v4 = _mm512_maskz_and_epi32(km_use_vv, v_vv, v_15);
            const __m512i v_vl = _mm512_maskz_mov_epi32(_mm512_cmpeq_epi32_mask(v_w, _mm512_set1_epi32(32)), v_1);
            km_vex2 = _kand_mask16(km_vex_only, _kandn_mask16(km_bmi | km_vw, _mm512_testn_epi32_mask(_mm512_or_si512(b_x, b_b), v_1)));

            const __m512i vx_p0 = _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_r, v_1), 7),
                                  _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_x, v_1), 6),
                                  _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_b, v_1), 5), v_map)));
            const __m512i vx_p1 = _mm512_or_si512(_mm512_slli_epi32(v_vw, 7),
                                  _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(v_v4, v_15), 3),
                                  _mm512_or_si512(_mm512_slli_epi32(v_vl, 2), v_pp_v)));
            const __m512i vx2_b = _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_r, v_1), 7),
                                  _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(v_v4, v_15), 3),
                                  _mm512_or_si512(_mm512_slli_epi32(v_vl, 2), v_pp_v)));
            const __m512i h0_v3 = _mm512_or_si512(_mm512_set1_epi32(0xC4 << 8),
                                  _mm512_or_si512(_mm512_slli_epi32(vx_p0, 16), _mm512_slli_epi32(vx_p1, 24)));
            const __m512i h0_v2 = _mm512_or_si512(_mm512_set1_epi32(0xC5 << 16), _mm512_slli_epi32(vx2_b, 24));
            h0_all = _mm512_mask_mov_epi32(h0_all, km_vex_only, _mm512_mask_mov_epi32(h0_v3, km_vex2, h0_v2));

            // EVEX64 for VMOVUPS width=64: 62 | (R'X'B'1_0001) | 7C | 48
            if (BUSTER_UNLIKELY(km_evex64 != 0u))
            {
                const __m512i ev_p0 = _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_r, v_1), 7),
                                      _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_x, v_1), 6),
                                      _mm512_or_si512(_mm512_slli_epi32(_mm512_xor_si512(b_b, v_1), 5), _mm512_set1_epi32(0x11))));
                const __m512i h0_ev = _mm512_or_si512(_mm512_set1_epi32(0x62),
                                      _mm512_or_si512(_mm512_slli_epi32(ev_p0, 8), _mm512_set1_epi32((0x7C << 16) | (0x48 << 24))));
                h0_all = _mm512_mask_mov_epi32(h0_all, km_evex64, h0_ev);
            }
        }

        h0 = h0_all;
        h1 = _mm512_or_si512(v_opc, _mm512_or_si512(_mm512_slli_epi32(v_modrm, 8), _mm512_slli_epi32(v_sib, 16)));

        // Tail words t0 (disp or imm or raw_lo) and t1 (imm beside mem, or movabs_hi, or raw_hi)
        const __mmask16 km_has_disp = km_d8 | km_d32;
        const __m512i v_disp_val = _mm512_maskz_mov_epi32(_kandn_mask16(km_rip | km_jmptbl, km_has_disp), _mm512_mask_mov_epi32(c2, km_d8, v_dq8));
        const __mmask16 km_t0_is_imm = _kandn_mask16(km_mem | km_jmptbl, km_fimm | km_imuli);
        t0 = _mm512_mask_mov_epi32(v_disp_val, km_t0_is_imm, c3);
        t0 = _mm512_mask_mov_epi32(t0, km_movabs | km_raw, c2);
        t1 = _mm512_maskz_mov_epi32(km_movabs | km_raw | _kand_mask16(km_mem, km_fimm | km_imuli), c3);

        // 16-bit byte mask m16:
        //   head bits [0..6]: pf0(0), rex/c4/ev1(1), 0f/v1/ev2(2), v2/ev3(3), opc(4), modrm(5), sib(6)
        //   tail bits [8..15]: t0[8..11], t1[12..15]
        __m512i m = _mm512_maskz_mov_epi32(_kandn_mask16(km_raw | km_rawp, km_std), _mm512_set1_epi32(0x10)); // opcode
        m = _mm512_mask_or_epi32(m, km_pf66 | km_lock, m, _mm512_set1_epi32(0x01));
        m = _mm512_mask_or_epi32(m, km_need_rex, m, _mm512_set1_epi32(0x02));
        m = _mm512_mask_or_epi32(m, km_0f, m, _mm512_set1_epi32(0x04));
        m = _mm512_mask_or_epi32(m, _kandn_mask16(km_vex2, km_vex_only), m, _mm512_set1_epi32(0x0E));
        m = _mm512_mask_or_epi32(m, km_vex2, m, _mm512_set1_epi32(0x0C));
        m = _mm512_mask_or_epi32(m, km_evex64, m, _mm512_set1_epi32(0x0F));
        m = _mm512_mask_or_epi32(m, _kandn_mask16(km_no_modrm, km_std), m, _mm512_set1_epi32(0x20));
        m = _mm512_mask_or_epi32(m, km_sib, m, _mm512_set1_epi32(0x40));

        // Tail mask for disp (bits 8..11)
        m = _mm512_mask_or_epi32(m, km_d8, m, _mm512_set1_epi32(0x0100));
        m = _mm512_mask_or_epi32(m, km_d32 | km_call | (relax ? 0u : km_br), m, _mm512_set1_epi32(0x0F00));
        if (relax)
        {
            m = _mm512_mask_or_epi32(m, km_br, m, _mm512_set1_epi32(0x0100));
        }

        // Tail mask for immediate: if km_mem -> bits 12..15, else bits 8..11
        const __mmask16 km_i_1 = km_alu_i8 | _kand_mask16(km_alu_i | km_test_i | km_mov_i, km_w1) | _kandn_mask16(km_sh_1, km_sh_i) | km_imuli_8;
        const __mmask16 km_i_2 = _kandn_mask16(km_i_1, _kand_mask16(km_alu_i | km_test_i | km_mov_i, km_w2));
        const __mmask16 km_i_4 = _kandn_mask16(km_i_1 | km_i_2 | km_sh_1, km_alu_i | km_test_i | km_mov_i | km_imuli);
        __m512i m_imm = _mm512_maskz_mov_epi32(km_i_1, _mm512_set1_epi32(0x01));
        m_imm = _mm512_mask_mov_epi32(m_imm, km_i_2, _mm512_set1_epi32(0x03));
        m_imm = _mm512_mask_mov_epi32(m_imm, km_i_4, _mm512_set1_epi32(0x0F));
        m = _mm512_or_si512(m, _mm512_mask_slli_epi32(_mm512_slli_epi32(m_imm, 8), km_mem, m_imm, 12));
        m = _mm512_mask_or_epi32(m, km_movabs, m, _mm512_set1_epi32(0xFF00));
        // RAW (1..8 bytes in t0:t1) and RAW_PATCH (4 bytes in t0)
        if (BUSTER_UNLIKELY((km_raw | km_rawp) != 0u))
        {
            const __m512i raw_m = _mm512_slli_epi32(_mm512_sub_epi32(_mm512_sllv_epi32(v_1, v_w), v_1), 8);
            m = _mm512_mask_mov_epi32(m, km_raw, raw_m);
            m = _mm512_mask_mov_epi32(m, km_rawp, _mm512_set1_epi32(0x0F00));
        }

        m16 = m;
        km_bm = km_br | km_riplbl | km_rawp;
        km_jm = km_jcc;
        km_rm = (_kandn_mask16(km_riplbl, km_rip)) | km_call | km_jmptbl;
    }

    if (BUSTER_UNLIKELY(km_wide != 0u))
    {
        b4_a1_encode_wide16(c0, c1, c2, km_wide, &h0, &h1, &t0, &t1, &m16, &km_rm);
    }

    m16 = _mm512_maskz_mov_epi32(km_live, m16);
    b4_a1_transpose_out(h0, h1, t0, t1, out4);
    _mm256_store_si256((__m256i*)(void*)out_m16, _mm512_cvtepi32_epi16(m16));
    *out_bm = (uint16_t)(km_bm & km_live);
    *out_jm = (uint16_t)(km_jm & km_live);
    *out_rm = (uint16_t)(km_rm & km_live);
}

#if B4_ARM == 1
static __attribute__((noinline)) void b4_arm1_lanes(const B4Job* job, B4Arm1Work* w, B4Result* res)
{
    const uint32_t n = job->insn_count;
    const bool relax = job->relax;
    uint32_t* const restrict op_off = w->op_off;
    uint32_t text = 0u;
    uint32_t nbr = 0u;
    uint32_t nrel = 0u;
    const __m512i zero = _mm512_setzero_si512();
    op_off[0] = 0u;

    for (uint32_t b = 0u; b < n; b += 16u)
    {
        const uint32_t batch = b / 16u;
        const uint32_t rem = n - b;
        const uint32_t bn = rem >= 16u ? 16u : rem;
        const __mmask16 km_live = (__mmask16)(bn == 16u ? 0xFFFFu : ((1u << bn) - 1u));
        __m512i out4[4];
        uint16_t m16[16] __attribute__((aligned(32)));
        uint16_t bm = 0u;
        uint16_t jm = 0u;
        uint16_t rm = 0u;

        b4_a1_encode16(job->insns + b, km_live, relax, out4, m16, &bm, &jm, &rm);

        if (!relax && job->out != NULL)
        {
            // Encode-only direct compress to output buffer: zero intermediate lane buffer!
            uint64_t m64[4];
            memcpy(m64, m16, 32u);
            uint8_t* dst = job->out + text;
            const uint32_t groups = (bn + 3u) / 4u;
            for (uint32_t g = 0u; g < groups; g += 1u)
            {
                _mm512_storeu_si512((void*)dst, _mm512_maskz_compress_epi8(m64[g], out4[g]));
                dst += __builtin_popcountll(m64[g]);
            }
            const __m256i mvec = _mm256_load_si256((const __m256i*)(const void*)m16);
            const __m512i len = _mm512_cvtepu16_epi32(_mm256_popcnt_epi16(mvec));
            const __m512i s1 = _mm512_add_epi32(len, _mm512_alignr_epi32(len, zero, 15));
            const __m512i s2 = _mm512_add_epi32(s1, _mm512_alignr_epi32(s1, zero, 14));
            const __m512i s4 = _mm512_add_epi32(s2, _mm512_alignr_epi32(s2, zero, 12));
            const __m512i ends = _mm512_add_epi32(s4, _mm512_alignr_epi32(s4, zero, 8));
            _mm512_storeu_si512((void*)(op_off + b + 1u), _mm512_add_epi32(ends, _mm512_set1_epi32((int)text)));
            text = (uint32_t)(dst - job->out);
        }
        else
        {
            uint8_t* const ldst = w->lanes + (size_t)b * 16u;
            _mm512_store_si512((void*)(ldst), out4[0]);
            _mm512_store_si512((void*)(ldst + 64u), out4[1]);
            _mm512_store_si512((void*)(ldst + 128u), out4[2]);
            _mm512_store_si512((void*)(ldst + 192u), out4[3]);
            const __m256i mvec = _mm256_load_si256((const __m256i*)(const void*)m16);
            _mm256_store_si256((__m256i*)(void*)(w->masks + b), mvec);
            const __m512i len = _mm512_cvtepu16_epi32(_mm256_popcnt_epi16(mvec));
            const __m512i s1 = _mm512_add_epi32(len, _mm512_alignr_epi32(len, zero, 15));
            const __m512i s2 = _mm512_add_epi32(s1, _mm512_alignr_epi32(s1, zero, 14));
            const __m512i s4 = _mm512_add_epi32(s2, _mm512_alignr_epi32(s2, zero, 12));
            const __m512i ends = _mm512_add_epi32(s4, _mm512_alignr_epi32(s4, zero, 8));
            _mm512_storeu_si512((void*)(op_off + b + 1u), _mm512_add_epi32(ends, _mm512_set1_epi32((int)text)));
            text = op_off[b + bn];
        }

        w->batch_br[batch] = nbr;
        w->batch_bm[batch] = bm;
        w->batch_jm[batch] = jm;
        w->batch_rm[batch] = rm;
        nbr += (uint32_t)__builtin_popcount((uint32_t)bm);
        nrel += (uint32_t)__builtin_popcount((uint32_t)rm);
    }
    const uint32_t batches = (n + 15u) / 16u;
    w->batch_br[batches] = nbr;
    w->batch_bm[batches] = 0u;
    res->bytes = text;
    res->branch_count = nbr;
    res->reloc_count = nrel;
}

static inline uint32_t b4_arm1_rank(const B4Arm1Work* w, uint32_t at)
{
    const uint32_t batch = at / 16u;
    const uint32_t before = (uint32_t)w->batch_bm[batch] & ((1u << (at & 15u)) - 1u);
    return w->batch_br[batch] + (uint32_t)__builtin_popcount(before);
}

static inline uint32_t b4_arm1_offset(const B4Arm1Work* w, uint32_t at, bool has_long)
{
    return w->op_off[at] + (has_long ? w->br_cum[b4_arm1_rank(w, at)] : 0u);
}

static __attribute__((noinline)) void b4_arm1_pack(const B4Job* job, B4Arm1Work* w, uint32_t nbr, bool has_long)
{
    const uint32_t n = job->insn_count;
    // Patch branch displacements and widen long branches in w->lanes / w->masks
    for (uint32_t k = 0u; k < nbr; k += 1u)
    {
        const uint32_t at = w->br_op[k];
        uint8_t* const lane = w->lanes + (size_t)at * 16u;
        const int32_t dist = w->br_final[k];
        memcpy(lane + 8u, &dist, 4u);
        if (has_long && ((w->br_long[k / 64u] >> (k & 63u)) & 1u) != 0u)
        {
            const bool is_jcc = ((w->batch_jm[at / 16u] >> (at & 15u)) & 1u) != 0u;
            if (is_jcc)
            {
                lane[2] = 0x0Fu;
                lane[4] = (uint8_t)(lane[4] + 0x10u);
                w->masks[at] |= 0x0E04u; // byte 2 (0F) + bytes 9..11 (rel32)
            }
            else
            {
                lane[4] = 0xE9u;
                w->masks[at] |= 0x0E00u; // bytes 9..11 (rel32)
            }
        }
    }

    uint8_t* dst = job->out;
    for (uint32_t b = 0u; b < n; b += 16u)
    {
        const uint32_t bn = n - b >= 16u ? 16u : n - b;
        const uint32_t groups = (bn + 3u) / 4u;
        const uint8_t* const lsrc = w->lanes + (size_t)b * 16u;
        uint64_t m64[4];
        memcpy(m64, w->masks + b, 32u);
        for (uint32_t g = 0u; g < groups; g += 1u)
        {
            const __m512i v = _mm512_load_si512((const void*)(lsrc + (size_t)g * 64u));
            _mm512_storeu_si512((void*)dst, _mm512_maskz_compress_epi8(m64[g], v));
            dst += __builtin_popcountll(m64[g]);
        }
    }
}

static __attribute__((noinline)) void b4_arm1_places(const B4Job* job, const B4Arm1Work* w, bool has_long)
{
    const uint32_t n = job->insn_count;
    if (job->label_off != NULL)
    {
        for (uint32_t l = 0u; l < job->label_count; l += 1u)
        {
            const uint32_t lop = job->label_op[l];
            job->label_off[l] = lop <= n ? b4_arm1_offset(w, lop, has_long) : 0u;
        }
    }
    if (job->fn_off != NULL)
    {
        for (uint32_t f = 0u; f < job->fn_off_count; f += 1u)
        {
            const uint32_t fop = job->fn_op[f];
            job->fn_off[f] = fop <= n ? b4_arm1_offset(w, fop, has_long) : 0u;
        }
    }
    B4Reloc* rel = job->relocs;
    for (uint32_t b = 0u; b < n; b += 16u)
    {
        uint32_t left = w->batch_rm[b / 16u];
        while (left != 0u)
        {
            const uint32_t at = b + (uint32_t)__builtin_ctz(left);
            left &= left - 1u;
            const B4Insn* const m = &job->insns[at];
            const uint32_t end = b4_arm1_offset(w, at + 1u, has_long);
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

static __attribute__((noinline)) B4Result b4_arm1_encode(const B4Job* job, B4Arm1Work* w)
{
    B4Result res;
    memset(&res, 0, sizeof(res));
    if (job->insn_count > w->cap)
    {
        res.status = 1u;
    }
    else if (job->insn_count != 0u)
    {
        b4_arm1_lanes(job, w, &res);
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
                for (uint32_t b = 0u; b < job->insn_count; b += 16u)
                {
                    uint32_t left = w->batch_bm[b / 16u];
                    const uint32_t jm = w->batch_jm[b / 16u];
                    while (left != 0u)
                    {
                        const uint32_t bit = (uint32_t)__builtin_ctz(left);
                        const uint32_t at = b + bit;
                        left &= left - 1u;
                        const uint32_t lbl = (uint32_t)insns[at].imm;
                        const uint32_t to = lbl < job->label_count ? lop[lbl] : 0u;
                        const bool is_br = insns[at].op == WF_ENC_JMP || insns[at].op == WF_ENC_JCC;
                        w->br_op[k] = at;
                        w->br_dist[k] = (int32_t)(op_off[to] - op_off[at + 1u]) + (is_br ? 0 : insns[at].disp);
                        w->br_rank[k] = b4_arm1_rank(w, to);
                        w->br_grow[k] = is_br ? (3u + ((jm >> bit) & 1u)) : 0u;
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
                b4_arm1_pack(job, w, res.branch_count, has_long);
            }
        }
        else if (res.branch_count != 0u && job->out != NULL)
        {
            // Encode-only mode: branches already have rel32 slots in job->out; patch direct targets in one pass.
            const B4Insn* const insns = job->insns;
            const uint32_t* const lop = job->label_op;
            const uint32_t* const op_off = w->op_off;
            for (uint32_t b = 0u; b < job->insn_count; b += 16u)
            {
                uint32_t left = w->batch_bm[b / 16u];
                while (left != 0u)
                {
                    const uint32_t at = b + (uint32_t)__builtin_ctz(left);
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
            b4_arm1_places(job, w, has_long);
        }
    }
    return res;
}
#endif
