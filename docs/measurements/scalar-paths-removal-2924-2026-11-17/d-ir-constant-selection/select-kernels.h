// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

typedef struct { uint64_t words[8]; } IrSimdValue;

static uint64_t ir_simd_lane_read(const IrSimdValue* value, uint32_t bits, uint32_t lane)
{
    const uint32_t first = lane * bits;
    const uint64_t word = value->words[first / 64] >> (first % 64);
    const uint64_t result = bits == 64 ? word : word & ((UINT64_C(1) << bits) - 1);
    return result;
}

static void ir_simd_lane_write(IrSimdValue* value, uint32_t bits, uint32_t lane, uint64_t lane_value)
{
    const uint32_t first = lane * bits;
    const uint64_t mask = bits == 64 ? UINT64_MAX : (UINT64_C(1) << bits) - 1;
    value->words[first / 64] = (value->words[first / 64] & ~(mask << (first % 64))) | ((lane_value & mask) << (first % 64));
}



static __attribute__((noinline)) void prior_select(uint32_t bits, uint32_t width, const IrSimdValue operands[3], IrSimdValue* output)
{
    IrSimdValue staged = { 0 };
        for (uint32_t lane = 0; lane < bits / width; lane += 1)
        {
            const uint32_t selected = (operands[0].words[0] & (UINT64_C(1) << lane)) != 0 ? 1 : 2;
            ir_simd_lane_write(&staged, width, lane, ir_simd_lane_read(operands + selected, width, lane));
        }
    *output = staged;
}

static __attribute__((noinline)) void packed_select(uint32_t bits, uint32_t width, const IrSimdValue operands[3], IrSimdValue* output)
{
    IrSimdValue staged = { 0 };
        const uint64_t mask = operands[0].words[0];
        const __mmask8 words = (1u << (bits / 64)) - 1u;
        const __m512i on = _mm512_loadu_si512(operands[1].words);
        const __m512i off = _mm512_loadu_si512(operands[2].words);
        __m512i selected;
        switch (width)
        {
            case 8: selected = _mm512_mask_blend_epi8(mask, off, on); break;
            case 16: selected = _mm512_mask_blend_epi16(mask, off, on); break;
            case 32: selected = _mm512_mask_blend_epi32(mask, off, on); break;
            default: selected = _mm512_mask_blend_epi64(mask, off, on); break;
        }
        _mm512_storeu_si512(staged.words, _mm512_maskz_mov_epi64(words, selected));
    *output = staged;
}
