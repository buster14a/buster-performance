// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Bake-Off B4 (#5525 Opt-10.2) — Arm 2: Hybrid 16-wide 8B-lane scalar fast path + 16B VEX/EVEX/long side path.
//
// Fast path (km_side == 0): encodes 16 scalar instructions into 16 x 8B lanes (128 B + 16 B masks = 144 B/batch,
// half of Arm 1's footprint), interleaves with 2x VPERMT2D, and packs 8 instructions per VPCOMPRESSB (2 compresses
// per 16 instructions instead of 4!). Branch widening (JMP 5B, JCC 6B) happens in-place inside the 8B lane!
// Side path (km_side != 0): any batch containing a VEX/EVEX/Part-3/MOVABS/LOCK/mem+imm/>4B-head instruction routes
// into a 16B-lane side slab (zero #5287 overflow, exact 16B lane encoding).
#pragma once

#include "b4_arm1.c"

typedef struct B4Arm2Work B4Arm2Work;
struct B4Arm2Work
{
    uint32_t cap;
    uint32_t side_cap;     // max side-path 16-insn batches
    uint32_t side_used;
    uint8_t* lanes8;       // 8 bytes per insn (128 B per 16-insn fast batch)
    uint8_t* masks8;       // 8-bit byte mask per insn (16 B per 16-insn fast batch)
    uint32_t* batch_side;  // UINT32_MAX if fast 8B batch, else index into side_lanes16 / side_masks16
    uint8_t* side_lanes16; // 256 B per side batch
    uint16_t* side_masks16;// 32 B per side batch
    uint32_t* op_off;
    uint32_t* batch_br;
    uint16_t* batch_bm;
    uint16_t* batch_jm;
    uint16_t* batch_rm;
    uint32_t* br_op;
    int32_t* br_dist;
    int32_t* br_final;
    uint32_t* br_rank;
    uint32_t* br_grow;
    uint32_t* br_cum;
    uint64_t* br_long;
};

static bool b4_arm2_work_init(B4Arm2Work* w, uint32_t cap)
{
    const uint32_t batches = cap / 16u + 4u;
    const uint32_t n = batches * 16u;
    memset(w, 0, sizeof(*w));
    w->side_cap = batches; // worst-case (e.g. Part 3 100% EVEX) every batch can take the 16B side path
    w->lanes8 = (uint8_t*)b4_alloc_aligned((size_t)n * 8u);
    w->masks8 = (uint8_t*)b4_alloc_aligned((size_t)n);
    w->batch_side = (uint32_t*)b4_alloc_aligned((size_t)batches * sizeof(uint32_t));
    w->side_lanes16 = (uint8_t*)b4_alloc_aligned((size_t)w->side_cap * 256u);
    w->side_masks16 = (uint16_t*)b4_alloc_aligned((size_t)w->side_cap * 16u * sizeof(uint16_t));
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
    const bool ok = w->lanes8 != NULL && w->masks8 != NULL && w->batch_side != NULL && w->side_lanes16 != NULL &&
                    w->side_masks16 != NULL && w->op_off != NULL && w->batch_br != NULL && w->batch_bm != NULL &&
                    w->batch_jm != NULL && w->batch_rm != NULL && w->br_op != NULL && w->br_dist != NULL &&
                    w->br_final != NULL && w->br_rank != NULL && w->br_grow != NULL && w->br_cum != NULL &&
                    w->br_long != NULL;
    w->cap = ok ? cap : 0u;
    return ok;
}

static void b4_arm2_work_free(B4Arm2Work* w)
{
    free(w->lanes8);
    free(w->masks8);
    free(w->batch_side);
    free(w->side_lanes16);
    free(w->side_masks16);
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

static __attribute__((noinline)) void b4_arm2_lanes(const B4Job* job, B4Arm2Work* w, B4Result* res)
{
    const uint32_t n = job->insn_count;
    const bool relax = job->relax;
    uint32_t* const restrict op_off = w->op_off;
    uint32_t text = 0u;
    uint32_t nbr = 0u;
    uint32_t nrel = 0u;
    uint32_t side_used = 0u;

    const __m512i idx_01 = _mm512_setr_epi32(0, 4, 8, 12, 16, 20, 24, 28, 1, 5, 9, 13, 17, 21, 25, 29);
    const __m512i idx_23 = _mm512_setr_epi32(2, 6, 10, 14, 18, 22, 26, 30, 3, 7, 11, 15, 19, 23, 27, 31);
    const __m512i v_ilo = _mm512_setr_epi32(0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23);
    const __m512i v_ihi = _mm512_setr_epi32(8, 24, 9, 25, 10, 26, 11, 27, 12, 28, 13, 29, 14, 30, 15, 31);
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

    op_off[0] = 0u;
    for (uint32_t b = 0u; b < n; b += 16u)
    {
        const uint32_t batch = b / 16u;
        const uint32_t rem = n - b;
        const uint32_t bn = rem >= 16u ? 16u : rem;
        const __mmask16 km_live = (__mmask16)(bn == 16u ? 0xFFFFu : ((1u << bn) - 1u));
        const B4Insn* const src = job->insns + b;

        const __m512i r0 = _mm512_loadu_si512((const void*)(src));
        const __m512i r1 = _mm512_loadu_si512((const void*)(src + 4));
        const __m512i r2 = _mm512_loadu_si512((const void*)(src + 8));
        const __m512i r3 = _mm512_loadu_si512((const void*)(src + 12));

        const __m512i t01 = _mm512_permutex2var_epi32(r0, idx_01, r1);
        const __m512i t23 = _mm512_permutex2var_epi32(r2, idx_01, r3);
        const __m512i u01 = _mm512_permutex2var_epi32(r0, idx_23, r1);
        const __m512i u23 = _mm512_permutex2var_epi32(r2, idx_23, r3);
        const __m512i c0 = _mm512_shuffle_i32x4(t01, t23, 0x44);
        const __m512i c1 = _mm512_shuffle_i32x4(t01, t23, 0xEE);
        const __m512i c2 = _mm512_shuffle_i32x4(u01, u23, 0x44);
        const __m512i c3 = _mm512_shuffle_i32x4(u01, u23, 0xEE);

        const __m512i v_op = _mm512_and_si512(c0, v_255);
        const __mmask16 km_wide = _mm512_mask_cmpge_epu32_mask(km_live, v_op, v_128);
        const __m512i v_op_clamped = _mm512_maskz_mov_epi32(_kandn_mask16(km_wide, km_live), v_op);
        const __m512i v_tf = b4_a1_lut128(b4_tbl_flag, v_op_clamped);
        const __m512i v_w = _mm512_and_si512(_mm512_srli_epi32(c0, 8), v_255);
        const __m512i v_fl = _mm512_srli_epi32(c0, 24);
        const __m512i v_kind = b4_a1_lut128(b4_tbl_kind, v_op_clamped);

        const __mmask16 km_mem = _mm512_mask_test_epi32_mask(km_live, v_fl, v_1);
        const __mmask16 km_fimm = _mm512_mask_test_epi32_mask(km_live, v_fl, v_4);
        const __mmask16 km_rip = _mm512_mask_test_epi32_mask(km_mem, v_fl, v_8);
        const __mmask16 km_w2 = _mm512_mask_cmpeq_epi32_mask(km_live, v_w, v_2);
        const __mmask16 km_imuli = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(10));
        const __mmask16 km_jmptbl = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(15));
        const __mmask16 km_raw = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(18));
        const __m512i v_rm_raw = _mm512_and_si512(_mm512_srli_epi32(c1, 8), v_255);
        const __m512i v_idx_raw = _mm512_and_si512(_mm512_srli_epi32(c1, 16), v_255);
        const __m512i v_base7 = _mm512_and_si512(v_rm_raw, v_7);
        const __mmask16 km_has_idx = _kand_mask16(km_mem, _mm512_cmpneq_epi32_mask(v_idx_raw, v_255)) | km_jmptbl;
        const __mmask16 km_sib = _kandn_mask16(km_rip, km_has_idx | _mm512_mask_cmpeq_epi32_mask(km_mem, v_base7, v_4)) | km_jmptbl;
        const __mmask16 km_0f_tbl = _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_0F));
        const __mmask16 km_pf66_cand = _kandn_mask16(km_raw, km_w2);

        // Route to 16B side path ONLY when an instruction genuinely needs >4B head or >4B tail or VEX/EVEX/MOVABS/LOCK:
        const __mmask16 km_side =
            km_wide | _mm512_mask_test_epi32_mask(km_live, v_tf, _mm512_set1_epi32(B4_TF_WIDE)) |
            _kand_mask16(km_mem, km_fimm | km_imuli) |
            _kand_mask16(km_0f_tbl, km_sib | km_pf66_cand) |
            _kand_mask16(km_pf66_cand, km_sib) |
            _kand_mask16(km_raw, _mm512_cmpgt_epu32_mask(v_w, v_4));

        if (BUSTER_LIKELY(km_side == 0u))
        {
            // FAST PATH: 16 x 8-byte lanes (lo32=head[0..3], hi32=tail[0..3]), 2x VPERMT2D + 2x VPCOMPRESSB!
            const __m512i v_cs = _mm512_and_si512(_mm512_srli_epi32(c0, 16), v_255);
            const __m512i v_cc = _mm512_and_si512(v_cs, v_15);
            const __m512i v_scale = _mm512_and_si512(_mm512_srli_epi32(v_cs, 4), v_3);
            const __m512i v_reg_raw = _mm512_and_si512(c1, v_255);
            const __m512i v_op0 = b4_a1_lut128(b4_tbl_op0, v_op_clamped);
            const __m512i v_aux = b4_a1_lut128(b4_tbl_aux, v_op_clamped);

            const __mmask16 km_store = _mm512_mask_test_epi32_mask(km_live, v_fl, v_2);
            const __mmask16 km_riplbl = _mm512_mask_test_epi32_mask(km_rip, v_fl, _mm512_set1_epi32(16));
            const __mmask16 km_w1 = _mm512_cmpeq_epi32_mask(v_w, v_1);
            const __mmask16 km_w8 = _mm512_cmpeq_epi32_mask(v_w, v_8);

            const __mmask16 km_plain = _mm512_cmpeq_epi32_mask(v_kind, v_1);
            const __mmask16 km_pp = _mm512_cmpeq_epi32_mask(v_kind, v_2);
            const __mmask16 km_mov = _mm512_cmpeq_epi32_mask(v_kind, v_3);
            const __mmask16 km_alu = _mm512_cmpeq_epi32_mask(v_kind, v_5);
            const __mmask16 km_test = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(6));
            const __mmask16 km_shift = _mm512_cmpeq_epi32_mask(v_kind, v_7);
            const __mmask16 km_unary = _mm512_cmpeq_epi32_mask(v_kind, v_8);
            const __mmask16 km_br = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(12));
            const __mmask16 km_call = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(13));
            const __mmask16 km_ind = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(14));
            const __mmask16 km_rawp = _mm512_cmpeq_epi32_mask(v_kind, _mm512_set1_epi32(19));

            const __mmask16 km_jcc = _kand_mask16(km_br, _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_JCC)));
            const __mmask16 km_jmp = _kandn_mask16(km_jcc, km_br);
            const __mmask16 km_imm8_fit = _mm512_cmplt_epu32_mask(_mm512_add_epi32(c3, v_128), _mm512_set1_epi32(256));

            const __mmask16 km_mov_i = _kand_mask16(km_mov, km_fimm); // !mem guaranteed on fast path!
            const __mmask16 km_mov_b8 = _kand_mask16(km_mov_i, _kor_mask16(~km_w8, _mm512_cmpge_epi32_mask(c3, v_zero)));
            const __mmask16 km_mov_sx64 = _kandn_mask16(km_mov_b8, km_mov_i);
            const __mmask16 km_alu_i = _kand_mask16(km_alu, km_fimm);
            const __mmask16 km_alu_i8 = _kand_mask16(km_alu_i, _kandn_mask16(km_w1, km_imm8_fit));
            const __mmask16 km_rm0 = _mm512_testn_epi32_mask(v_rm_raw, v_15);
            const __mmask16 km_alu_acc = _kandn_mask16(km_alu_i8, _kand_mask16(km_alu_i, km_rm0));
            const __mmask16 km_test_i = _kand_mask16(km_test, km_fimm);
            const __mmask16 km_test_acc = _kand_mask16(km_test_i, km_rm0);
            const __mmask16 km_sh_i = _kand_mask16(km_shift, km_fimm);
            const __mmask16 km_sh_1 = _kand_mask16(km_sh_i, _mm512_cmpeq_epi32_mask(_mm512_and_si512(c3, v_255), v_1));
            const __mmask16 km_imuli_8 = _kand_mask16(km_imuli, km_imm8_fit);

            const __mmask16 km_xchg_any = _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_XCHG));
            const __mmask16 km_xchg_ax = _kand_mask16(_kand_mask16(_kandn_mask16(km_mem, km_xchg_any), km_w8),
                                         _kand_mask16(_mm512_cmpneq_epi32_mask(v_reg_raw, v_rm_raw),
                                                      _kor_mask16(_mm512_testn_epi32_mask(v_reg_raw, v_15), km_rm0)));

            const __mmask16 km_use_ext = km_alu_i | km_test_i | km_shift | km_unary | km_ind | km_jmptbl | km_mov_i |
                                         _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_SETCC));

            const __m512i v_reg = _mm512_and_si512(v_reg_raw, v_15);
            __m512i v_rm = _mm512_and_si512(v_rm_raw, v_15);
            v_rm = _mm512_mask_or_epi32(v_rm, km_xchg_ax, v_reg, v_rm);
            const __m512i v_rm7 = _mm512_and_si512(v_rm, v_7);
            const __m512i v_idx = _mm512_and_si512(v_idx_raw, v_15);

            // Disp sizing (scalar only -> scale = 1)
            const __mmask16 km_d_zero = _mm512_mask_testn_epi32_mask(km_mem, c2, c2);
            const __mmask16 km_d8_ok = _mm512_mask_cmplt_epu32_mask(km_mem, _mm512_add_epi32(c2, v_128), _mm512_set1_epi32(256));
            const __mmask16 km_d0 = _kandn_mask16(km_rip, _mm512_mask_cmpneq_epi32_mask(km_d_zero, v_rm7, v_5));
            const __mmask16 km_d8 = _kandn_mask16(km_d0 | km_rip, km_d8_ok);
            const __mmask16 km_d32 = _kandn_mask16(km_d0 | km_d8, km_mem) | km_jmptbl;

            __m512i v_mod = _mm512_mask_mov_epi32(_mm512_set1_epi32(0xC0), km_mem | km_jmptbl, v_zero);
            v_mod = _mm512_mask_mov_epi32(v_mod, km_d8, _mm512_set1_epi32(0x40));
            v_mod = _mm512_mask_mov_epi32(v_mod, _kandn_mask16(km_rip | km_jmptbl, km_d32), _mm512_set1_epi32(0x80));

            __m512i v_ext = _mm512_and_si512(v_aux, v_7);
            v_ext = _mm512_mask_mov_epi32(v_ext, km_mov_i | km_test_i | _mm512_cmpeq_epi32_mask(v_op, _mm512_set1_epi32(WF_ENC_SETCC)), v_zero);
            const __m512i v_mrm_reg = _mm512_mask_mov_epi32(_mm512_and_si512(v_reg, v_7), km_use_ext, v_ext);
            __m512i v_mrm_rm = _mm512_mask_mov_epi32(v_rm7, km_sib, v_4);
            v_mrm_rm = _mm512_mask_mov_epi32(v_mrm_rm, km_rip, v_5);
            const __m512i v_modrm = _mm512_ternarylogic_epi32(v_mod, _mm512_slli_epi32(v_mrm_reg, 3), v_mrm_rm, 0xFE);

            const __m512i v_sib_scale = _mm512_mask_mov_epi32(v_scale, km_jmptbl, v_3);
            const __m512i v_sib_idx = _mm512_mask_mov_epi32(_mm512_set1_epi32(4), km_has_idx, _mm512_and_si512(v_idx, v_7));
            const __m512i v_sib_base = _mm512_mask_mov_epi32(v_rm7, km_jmptbl, v_5);
            const __m512i v_sib = _mm512_ternarylogic_epi32(_mm512_slli_epi32(v_sib_scale, 6), _mm512_slli_epi32(v_sib_idx, 3), v_sib_base, 0xFE);

            // Opcode
            __m512i v_opc = v_op0;
            v_opc = _mm512_mask_mov_epi32(v_opc, _kand_mask16(_kandn_mask16(km_store | km_fimm, km_mov), km_w1), _mm512_set1_epi32(0x8A));
            v_opc = _mm512_mask_mov_epi32(v_opc, _kand_mask16(km_mov, km_store), _mm512_mask_mov_epi32(_mm512_set1_epi32(0x89), km_w1, _mm512_set1_epi32(0x88)));
            v_opc = _mm512_mask_mov_epi32(v_opc, km_mov_sx64, _mm512_set1_epi32(0xC7));
            v_opc = _mm512_mask_or_epi32(v_opc, km_mov_b8, _mm512_mask_mov_epi32(_mm512_set1_epi32(0xB8), km_w1, _mm512_set1_epi32(0xB0)), v_rm7);
            v_opc = _mm512_mask_or_epi32(v_opc, km_pp, v_op0, v_rm7);
            v_opc = _mm512_mask_or_epi32(v_opc, km_xchg_ax, _mm512_set1_epi32(0x90), v_rm7);
            const __m512i alu_rm_add = _mm512_mask_mov_epi32(_mm512_mask_mov_epi32(v_3, km_w1, v_2), km_store, _mm512_mask_mov_epi32(v_1, km_w1, v_zero));
            v_opc = _mm512_mask_add_epi32(v_opc, _kandn_mask16(km_fimm, km_alu), v_op0, alu_rm_add);
            v_opc = _mm512_mask_mov_epi32(v_opc, km_alu_i, _mm512_mask_mov_epi32(_mm512_set1_epi32(0x81), km_w1, _mm512_set1_epi32(0x80)));
            v_opc = _mm512_mask_mov_epi32(v_opc, km_alu_i8, _mm512_set1_epi32(0x83));
            v_opc = _mm512_mask_add_epi32(v_opc, km_alu_acc, v_op0, _mm512_mask_mov_epi32(v_5, km_w1, v_4));
            v_opc = _mm512_mask_mov_epi32(v_opc, _kand_mask16(_kandn_mask16(km_fimm, km_test), km_w1), _mm512_set1_epi32(0x84));
            v_opc = _mm512_mask_mov_epi32(v_opc, km_test_i, _mm512_mask_mov_epi32(_mm512_set1_epi32(0xF7), km_w1, _mm512_set1_epi32(0xF6)));
            v_opc = _mm512_mask_mov_epi32(v_opc, km_test_acc, _mm512_mask_mov_epi32(_mm512_set1_epi32(0xA9), km_w1, _mm512_set1_epi32(0xA8)));
            v_opc = _mm512_mask_mov_epi32(v_opc, _kandn_mask16(km_fimm, km_shift), _mm512_set1_epi32(0xD3));
            v_opc = _mm512_mask_mov_epi32(v_opc, km_sh_1, _mm512_set1_epi32(0xD1));
            v_opc = _mm512_mask_sub_epi32(v_opc, _kand_mask16(km_w1, km_shift | km_unary | km_xchg_any), v_opc, v_1);
            v_opc = _mm512_mask_mov_epi32(v_opc, km_imuli_8, _mm512_set1_epi32(0x6B));
            v_opc = _mm512_mask_or_epi32(v_opc, _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_CC)), v_opc, v_cc);
            if (!relax)
            {
                v_opc = _mm512_mask_mov_epi32(v_opc, km_jmp, _mm512_set1_epi32(0xE9));
                v_opc = _mm512_mask_or_epi32(v_opc, km_jcc, _mm512_set1_epi32(0x80), v_cc);
            }

            // Prefixes
            const __mmask16 km_no_modrm = km_plain | km_pp | km_mov_b8 | km_alu_acc | km_test_acc | km_xchg_ax | km_br | km_call | km_raw | km_rawp;
            const __mmask16 km_rex_w = _kandn_mask16(km_mov_b8, _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_W64)) |
                                       _kand_mask16(km_w8, _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_W8))));
            const __mmask16 km_has_reg = _kandn_mask16(km_use_ext | km_no_modrm, km_live);
            const __mmask16 km_has_base = _kandn_mask16(km_plain | km_br | km_call | km_rip | km_jmptbl | km_alu_acc | km_test_acc | km_raw | km_rawp, km_live);
            const __m512i b_r = _mm512_maskz_and_epi32(km_has_reg, _mm512_srli_epi32(v_reg, 3), v_1);
            const __m512i b_x = _mm512_maskz_and_epi32(km_has_idx, _mm512_srli_epi32(v_idx, 3), v_1);
            const __m512i b_b = _mm512_maskz_and_epi32(km_has_base, _mm512_srli_epi32(v_rm, 3), v_1);
            const __m512i v_rex_bits = _mm512_or_si512(_mm512_maskz_mov_epi32(km_rex_w, v_8),
                                       _mm512_or_si512(_mm512_slli_epi32(b_r, 2), _mm512_or_si512(_mm512_slli_epi32(b_x, 1), b_b)));
            const __mmask16 km_breg = _kand_mask16(km_has_reg, _kand_mask16(km_w1, _mm512_cmpge_epu32_mask(v_reg, v_4)));
            const __mmask16 km_brm = _kandn_mask16(km_mem, _kand_mask16(km_has_base, _kand_mask16(
                                     km_w1 | _mm512_test_epi32_mask(v_tf, _mm512_set1_epi32(B4_TF_BRM)), _mm512_cmpge_epu32_mask(v_rm, v_4))));
            const __mmask16 km_need_rex = _kandn_mask16(km_raw | km_rawp, _mm512_test_epi32_mask(v_rex_bits, v_15) | km_breg | km_brm);
            const __mmask16 km_pf66 = _kandn_mask16(km_raw | km_rawp, km_w2);
            const __mmask16 km_0f = km_0f_tbl | (relax ? 0u : km_jcc);
            const __m512i v_rex = _mm512_or_si512(v_rex_bits, _mm512_set1_epi32(0x40));

            // Pack 4-byte head into out_lo:
            //   Normal (!pf66 & !sib): [0]=REX, [1]=0F,  [2]=opc,   [3]=ModRM
            //   pf66   (pf66 & !sib):  [0]=66,  [1]=REX, [2]=opc,   [3]=ModRM
            //   sib    (sib & !pf66):  [0]=REX, [1]=opc, [2]=ModRM, [3]=SIB
            __m512i out_lo = _mm512_or_si512(v_rex, _mm512_or_si512(_mm512_set1_epi32(0x0F << 8),
                             _mm512_or_si512(_mm512_slli_epi32(v_opc, 16), _mm512_slli_epi32(v_modrm, 24))));
            if (BUSTER_UNLIKELY(km_pf66 != 0u))
            {
                const __m512i lo_66 = _mm512_or_si512(_mm512_set1_epi32(0x66), _mm512_or_si512(_mm512_slli_epi32(v_rex, 8),
                                      _mm512_or_si512(_mm512_slli_epi32(v_opc, 16), _mm512_slli_epi32(v_modrm, 24))));
                out_lo = _mm512_mask_mov_epi32(out_lo, km_pf66, lo_66);
            }
            if (BUSTER_UNLIKELY(km_sib != 0u))
            {
                const __m512i lo_sib = _mm512_or_si512(v_rex, _mm512_or_si512(_mm512_slli_epi32(v_opc, 8),
                                       _mm512_or_si512(_mm512_slli_epi32(v_modrm, 16), _mm512_slli_epi32(v_sib, 24))));
                out_lo = _mm512_mask_mov_epi32(out_lo, km_sib, lo_sib);
            }

            // Pack 4-byte tail into out_hi: disp, imm, or raw
            const __mmask16 km_has_disp = km_d8 | km_d32;
            __m512i out_hi = _mm512_maskz_mov_epi32(_kandn_mask16(km_rip | km_jmptbl, km_has_disp), c2);
            out_hi = _mm512_mask_mov_epi32(out_hi, km_fimm | km_imuli, c3);
            out_hi = _mm512_mask_mov_epi32(out_hi, km_raw, c2);

            // 8-bit byte mask per lane (bits 0..3 = head, bits 4..7 = tail)
            const __mmask16 km_has_mrm = _kandn_mask16(km_no_modrm, km_live);
            __m512i m = _mm512_maskz_mov_epi32(_kandn_mask16(km_raw | km_rawp, km_live), _mm512_set1_epi32(0x04)); // opc at bit 2
            m = _mm512_mask_or_epi32(m, km_need_rex, m, v_1);   // REX at bit 0
            m = _mm512_mask_or_epi32(m, km_0f, m, v_2);         // 0F at bit 1
            m = _mm512_mask_or_epi32(m, km_has_mrm, m, v_8);    // ModRM at bit 3
            if (BUSTER_UNLIKELY(km_pf66 != 0u))
            {
                // [0]=66(1), [1]=REX(2), [2]=opc(4), [3]=ModRM(8)
                __m512i m66 = _mm512_set1_epi32(0x05);
                m66 = _mm512_mask_or_epi32(m66, km_need_rex, m66, v_2);
                m66 = _mm512_mask_or_epi32(m66, km_has_mrm, m66, v_8);
                m = _mm512_mask_mov_epi32(m, km_pf66, m66);
            }
            if (BUSTER_UNLIKELY(km_sib != 0u))
            {
                // [0]=REX(1), [1]=opc(2), [2]=ModRM(4), [3]=SIB(8)
                __m512i ms = _mm512_set1_epi32(0x0E);
                ms = _mm512_mask_or_epi32(ms, km_need_rex, ms, v_1);
                m = _mm512_mask_mov_epi32(m, km_sib, ms);
            }

            // Tail mask (bits 4..7)
            const __mmask16 km_i_1 = km_alu_i8 | _kand_mask16(km_alu_i | km_test_i | km_mov_i, km_w1) | _kandn_mask16(km_sh_1, km_sh_i) | km_imuli_8;
            const __mmask16 km_i_2 = _kandn_mask16(km_i_1, _kand_mask16(km_alu_i | km_test_i | km_mov_i, km_w2));
            const __mmask16 km_i_4 = _kandn_mask16(km_i_1 | km_i_2 | km_sh_1, km_alu_i | km_test_i | km_mov_i | km_imuli);
            m = _mm512_mask_or_epi32(m, km_d8 | km_i_1 | (relax ? km_br : 0u), m, _mm512_set1_epi32(0x10));
            m = _mm512_mask_or_epi32(m, km_i_2, m, _mm512_set1_epi32(0x30));
            m = _mm512_mask_or_epi32(m, km_d32 | km_i_4 | km_call | (relax ? 0u : km_br), m, _mm512_set1_epi32(0xF0));
            if (BUSTER_UNLIKELY((km_raw | km_rawp) != 0u))
            {
                const __m512i raw_m = _mm512_slli_epi32(_mm512_sub_epi32(_mm512_sllv_epi32(v_1, v_w), v_1), 4);
                m = _mm512_mask_mov_epi32(m, km_raw, raw_m);
                m = _mm512_mask_mov_epi32(m, km_rawp, _mm512_set1_epi32(0xF0));
            }

            const __m128i m8 = _mm512_cvtepi32_epi8(_mm512_maskz_mov_epi32(km_live, m));
            const __m512i w0 = _mm512_permutex2var_epi32(out_lo, v_ilo, out_hi);
            const __m512i w1 = _mm512_permutex2var_epi32(out_lo, v_ihi, out_hi);

            // Fast 128-bit byte prefix sum (sum <= 128 fits in uint8_t!)
            const __m128i len_b16 = _mm_popcnt_epi8(m8);
            const __m128i ps1 = _mm_add_epi8(len_b16, _mm_slli_si128(len_b16, 1));
            const __m128i ps2 = _mm_add_epi8(ps1, _mm_slli_si128(ps1, 2));
            const __m128i ps3 = _mm_add_epi8(ps2, _mm_slli_si128(ps2, 4));
            const __m128i inc_b16 = _mm_add_epi8(ps3, _mm_slli_si128(ps3, 8));
            _mm512_storeu_si512((void*)(op_off + b + 1u), _mm512_add_epi32(_mm512_cvtepu8_epi32(inc_b16), _mm512_set1_epi32((int)text)));

            if (!relax && job->out != NULL)
            {
                // Encode-only direct compress: ONLY 2 VPCOMPRESSB for 16 instructions!!
                const uint64_t k0 = (uint64_t)_mm_cvtsi128_si64(m8);
                const uint64_t k1 = (uint64_t)_mm_extract_epi64(m8, 1);
                uint8_t* const dst = job->out + text;
                const uint32_t n0 = (uint32_t)__builtin_popcountll(k0);
                _mm512_storeu_si512((void*)dst, _mm512_maskz_compress_epi8(k0, w0));
                if (bn > 8u)
                {
                    _mm512_storeu_si512((void*)(dst + n0), _mm512_maskz_compress_epi8(k1, w1));
                }
                text = op_off[b + bn];
            }
            else
            {
                uint8_t* const ldst = w->lanes8 + (size_t)b * 8u;
                _mm512_store_si512((void*)ldst, w0);
                _mm512_store_si512((void*)(ldst + 64u), w1);
                _mm_store_si128((__m128i*)(void*)(w->masks8 + b), m8);
                text = op_off[b + bn];
            }

            const uint16_t bm = (uint16_t)(km_br | km_riplbl | km_rawp);
            const uint16_t jm = (uint16_t)km_jcc;
            const uint16_t rm = (uint16_t)(_kandn_mask16(km_riplbl, km_rip) | km_call | km_jmptbl);
            w->batch_side[batch] = UINT32_MAX;
            w->batch_br[batch] = nbr;
            w->batch_bm[batch] = bm;
            w->batch_jm[batch] = jm;
            w->batch_rm[batch] = rm;
            nbr += (uint32_t)__builtin_popcount((uint32_t)bm);
            nrel += (uint32_t)__builtin_popcount((uint32_t)rm);
        }
        else
        {
            // SIDE PATH: 16B-lane encoding (zero #5287 overflow!)
            __m512i out4[4];
            uint16_t m16[16] __attribute__((aligned(32)));
            uint16_t bm = 0u;
            uint16_t jm = 0u;
            uint16_t rm = 0u;
            b4_a1_encode16(src, km_live, relax, out4, m16, &bm, &jm, &rm);

            const __m256i mvec = _mm256_load_si256((const __m256i*)(const void*)m16);
            const __m512i len = _mm512_cvtepu16_epi32(_mm256_popcnt_epi16(mvec));
            const __m512i s1 = _mm512_add_epi32(len, _mm512_alignr_epi32(len, v_zero, 15));
            const __m512i s2 = _mm512_add_epi32(s1, _mm512_alignr_epi32(s1, v_zero, 14));
            const __m512i s4 = _mm512_add_epi32(s2, _mm512_alignr_epi32(s2, v_zero, 12));
            const __m512i ends = _mm512_add_epi32(s4, _mm512_alignr_epi32(s4, v_zero, 8));
            _mm512_storeu_si512((void*)(op_off + b + 1u), _mm512_add_epi32(ends, _mm512_set1_epi32((int)text)));

            if (!relax && job->out != NULL)
            {
                uint64_t m64[4];
                memcpy(m64, m16, 32u);
                uint8_t* dst = job->out + text;
                const uint32_t groups = (bn + 3u) / 4u;
                for (uint32_t g = 0u; g < groups; g += 1u)
                {
                    _mm512_storeu_si512((void*)dst, _mm512_maskz_compress_epi8(m64[g], out4[g]));
                    dst += __builtin_popcountll(m64[g]);
                }
                w->batch_side[batch] = UINT32_MAX;
                text = (uint32_t)(dst - job->out);
            }
            else
            {
                const uint32_t slot = side_used++;
                uint8_t* const sdst = w->side_lanes16 + (size_t)slot * 256u;
                _mm512_store_si512((void*)(sdst), out4[0]);
                _mm512_store_si512((void*)(sdst + 64u), out4[1]);
                _mm512_store_si512((void*)(sdst + 128u), out4[2]);
                _mm512_store_si512((void*)(sdst + 192u), out4[3]);
                _mm256_store_si256((__m256i*)(void*)(w->side_masks16 + (size_t)slot * 16u), mvec);
                w->batch_side[batch] = slot;
                text = op_off[b + bn];
            }
            w->batch_br[batch] = nbr;
            w->batch_bm[batch] = bm;
            w->batch_jm[batch] = jm;
            w->batch_rm[batch] = rm;
            nbr += (uint32_t)__builtin_popcount((uint32_t)bm);
            nrel += (uint32_t)__builtin_popcount((uint32_t)rm);
        }
    }
    const uint32_t batches = (n + 15u) / 16u;
    w->side_used = side_used;
    w->batch_br[batches] = nbr;
    w->batch_bm[batches] = 0u;
    res->bytes = text;
    res->branch_count = nbr;
    res->reloc_count = nrel;
}

static inline uint32_t b4_arm2_rank(const B4Arm2Work* w, uint32_t at)
{
    const uint32_t batch = at / 16u;
    const uint32_t before = (uint32_t)w->batch_bm[batch] & ((1u << (at & 15u)) - 1u);
    return w->batch_br[batch] + (uint32_t)__builtin_popcount(before);
}

static inline uint32_t b4_arm2_offset(const B4Arm2Work* w, uint32_t at, bool has_long)
{
    return w->op_off[at] + (has_long ? w->br_cum[b4_arm2_rank(w, at)] : 0u);
}

static __attribute__((noinline)) void b4_arm2_pack(const B4Job* job, B4Arm2Work* w, uint32_t nbr, bool has_long)
{
    const uint32_t n = job->insn_count;
    // Patch branches inside either the 8B fast lane or 16B side lane!
    for (uint32_t k = 0u; k < nbr; k += 1u)
    {
        const uint32_t at = w->br_op[k];
        const uint32_t batch = at / 16u;
        const uint32_t slot = w->batch_side[batch];
        const int32_t dist = w->br_final[k];
        const bool is_long = has_long && ((w->br_long[k / 64u] >> (k & 63u)) & 1u) != 0u;
        if (BUSTER_LIKELY(slot == UINT32_MAX))
        {
            uint8_t* const lane = w->lanes8 + (size_t)at * 8u;
            memcpy(lane + 4u, &dist, 4u);
            if (is_long)
            {
                const bool is_jcc = ((w->batch_jm[batch] >> (at & 15u)) & 1u) != 0u;
                if (is_jcc)
                {
                    lane[1] = 0x0Fu;
                    lane[2] = (uint8_t)(lane[2] + 0x10u);
                    w->masks8[at] |= 0xE2u; // bit 1 (0F) + bits 5..7 (rel32)
                }
                else
                {
                    lane[2] = 0xE9u;
                    w->masks8[at] |= 0xE0u; // bits 5..7 (rel32)
                }
            }
        }
        else
        {
            const uint32_t lane_idx = at & 15u;
            uint8_t* const lane = w->side_lanes16 + (size_t)slot * 256u + (size_t)lane_idx * 16u;
            memcpy(lane + 8u, &dist, 4u);
            if (is_long)
            {
                const bool is_jcc = ((w->batch_jm[batch] >> lane_idx) & 1u) != 0u;
                uint16_t* const mp = &w->side_masks16[(size_t)slot * 16u + lane_idx];
                if (is_jcc)
                {
                    lane[2] = 0x0Fu;
                    lane[4] = (uint8_t)(lane[4] + 0x10u);
                    *mp |= 0x0E04u;
                }
                else
                {
                    lane[4] = 0xE9u;
                    *mp |= 0x0E00u;
                }
            }
        }
    }

    uint8_t* dst = job->out;
    for (uint32_t b = 0u; b < n; b += 16u)
    {
        const uint32_t batch = b / 16u;
        const uint32_t bn = n - b >= 16u ? 16u : n - b;
        const uint32_t slot = w->batch_side[batch];
        if (BUSTER_LIKELY(slot == UINT32_MAX))
        {
            // Fast path: 8 instructions per VPCOMPRESSB -> ONLY 2 compresses per 16 instructions!
            const uint8_t* const lsrc = w->lanes8 + (size_t)b * 8u;
            uint64_t k0 = 0u;
            uint64_t k1 = 0u;
            memcpy(&k0, w->masks8 + b, 8u);
            const __m512i v0 = _mm512_load_si512((const void*)lsrc);
            _mm512_storeu_si512((void*)dst, _mm512_maskz_compress_epi8(k0, v0));
            dst += __builtin_popcountll(k0);
            if (bn > 8u)
            {
                memcpy(&k1, w->masks8 + b + 8u, 8u);
                const __m512i v1 = _mm512_load_si512((const void*)(lsrc + 64u));
                _mm512_storeu_si512((void*)dst, _mm512_maskz_compress_epi8(k1, v1));
                dst += __builtin_popcountll(k1);
            }
        }
        else
        {
            const uint32_t groups = (bn + 3u) / 4u;
            const uint8_t* const ssrc = w->side_lanes16 + (size_t)slot * 256u;
            uint64_t m64[4];
            memcpy(m64, w->side_masks16 + (size_t)slot * 16u, 32u);
            for (uint32_t g = 0u; g < groups; g += 1u)
            {
                const __m512i v = _mm512_load_si512((const void*)(ssrc + (size_t)g * 64u));
                _mm512_storeu_si512((void*)dst, _mm512_maskz_compress_epi8(m64[g], v));
                dst += __builtin_popcountll(m64[g]);
            }
        }
    }
}

static __attribute__((noinline)) void b4_arm2_places(const B4Job* job, const B4Arm2Work* w, bool has_long)
{
    const uint32_t n = job->insn_count;
    if (job->label_off != NULL)
    {
        for (uint32_t l = 0u; l < job->label_count; l += 1u)
        {
            const uint32_t lop = job->label_op[l];
            job->label_off[l] = lop <= n ? b4_arm2_offset(w, lop, has_long) : 0u;
        }
    }
    if (job->fn_off != NULL)
    {
        for (uint32_t f = 0u; f < job->fn_off_count; f += 1u)
        {
            const uint32_t fop = job->fn_op[f];
            job->fn_off[f] = fop <= n ? b4_arm2_offset(w, fop, has_long) : 0u;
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
            const uint32_t end = b4_arm2_offset(w, at + 1u, has_long);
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

static __attribute__((noinline)) B4Result b4_arm2_encode(const B4Job* job, B4Arm2Work* w)
{
    B4Result res;
    memset(&res, 0, sizeof(res));
    if (job->insn_count > w->cap)
    {
        res.status = 1u;
    }
    else if (job->insn_count != 0u)
    {
        b4_arm2_lanes(job, w, &res);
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
                        w->br_rank[k] = b4_arm2_rank(w, to);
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
                b4_arm2_pack(job, w, res.branch_count, has_long);
            }
        }
        else if (res.branch_count != 0u && job->out != NULL)
        {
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
            b4_arm2_places(job, w, has_long);
        }
    }
    return res;
}
