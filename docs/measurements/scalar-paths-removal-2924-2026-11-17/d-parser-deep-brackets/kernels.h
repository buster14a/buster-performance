// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

#define BUSTER_BAKED_FRONTEND
#define BUSTER_INLINE static inline __attribute__((always_inline))
#define BUSTER_PARSE_NONE UINT32_MAX

typedef struct ParseShifts ParseShifts;
struct ParseShifts
{
    __m512i up8[6];
    __m512i down8[6];
    __m512i up16[5];
    __m512i down16[5];
    __m512i lanes8;
    __m512i lanes16;
    // Shift up by 2 taking lanes 0 and 1 of the second source below that.
    __m512i up2_with_fill;
    // For K4 with the stack's top in registers: byte lanes reversed (lane i gets 63 - i), and every lane 63; with
    // _mm512_maskz_permutexvar_epi8 under BUSTER_PARSE_WORD_BYTES, half h of a byte vector as 16-bit lanes in order
    // (words) and in the order _mm512_unpacklo_epi16 and _mm512_unpackhi_epi16 put back in order as 32-bit lanes
    // (unpacked: word 8l + k gets byte 32h + 4l + k, word 8l + 4 + k byte 32h + 16 + 4l + k); and under
    // BUSTER_PARSE_DWORD_BYTES, quarter q as 32-bit lanes.
    __m512i reverse8;
    __m512i last8;
    __m512i words[2];
    __m512i unpacked[2];
    __m512i dwords[4];
};
typedef struct ParseBracketBlock ParseBracketBlock;
struct ParseBracketBlock
{
    uint8_t opener_lanes[64];
    int8_t relative_depths[64];
    uint64_t open;
    // Absolute depth at lane zero. A scalar block clamps a closer at zero; the bit marks that closer.
    uint32_t base_depth;
    uint64_t clamps;
} __attribute__((aligned(64)));


static BUSTER_BAKED_FRONTEND ParseShifts parse_shifts;

static void parse_shifts_init(void)
{
    for (uint32_t k = 0; k < 6; k += 1)
    {
        uint8_t up[64];
        uint8_t down[64];
        const uint32_t s = 1u << k;
        for (uint32_t i = 0; i < 64; i += 1)
        {
            up[i] = (uint8_t)(i >= s ? i - s : 64);
            down[i] = (uint8_t)(i + s < 64 ? i + s : 64);
        }
        parse_shifts.up8[k] = _mm512_loadu_si512(up);
        parse_shifts.down8[k] = _mm512_loadu_si512(down);
    }
    for (uint32_t k = 0; k < 5; k += 1)
    {
        uint16_t up[32];
        uint16_t down[32];
        const uint32_t s = 1u << k;
        for (uint32_t i = 0; i < 32; i += 1)
        {
            up[i] = (uint16_t)(i >= s ? i - s : 32);
            down[i] = (uint16_t)(i + s < 32 ? i + s : 32);
        }
        parse_shifts.up16[k] = _mm512_loadu_si512(up);
        parse_shifts.down16[k] = _mm512_loadu_si512(down);
    }
    uint8_t lanes8[64];
    uint16_t lanes16[32];
    for (uint32_t i = 0; i < 64; i += 1)
    {
        lanes8[i] = (uint8_t)i;
    }
    for (uint32_t i = 0; i < 32; i += 1)
    {
        lanes16[i] = (uint16_t)i;
    }
    parse_shifts.lanes8 = _mm512_loadu_si512(lanes8);
    parse_shifts.lanes16 = _mm512_loadu_si512(lanes16);
    uint8_t up2[64];
    for (uint32_t i = 0; i < 64; i += 1)
    {
        up2[i] = (uint8_t)(i >= 2 ? i - 2 : 64 + i);
    }
    parse_shifts.up2_with_fill = _mm512_loadu_si512(up2);
    uint8_t reverse8[64];
    uint8_t last8[64];
    for (uint32_t i = 0; i < 64; i += 1)
    {
        reverse8[i] = (uint8_t)(63 - i);
        last8[i] = 63;
    }
    parse_shifts.reverse8 = _mm512_loadu_si512(reverse8);
    parse_shifts.last8 = _mm512_loadu_si512(last8);
    for (uint32_t h = 0; h < 2; h += 1)
    {
        uint8_t words[64];
        uint8_t unpacked[64];
        for (uint32_t w = 0; w < 32; w += 1)
        {
            const uint32_t l = w / 8;
            const uint32_t k = w % 8;
            words[2 * w] = (uint8_t)(32 * h + w);
            words[2 * w + 1] = 0;
            unpacked[2 * w] = (uint8_t)(k < 4 ? 32 * h + 4 * l + k : 32 * h + 16 + 4 * l + k - 4);
            unpacked[2 * w + 1] = 0;
        }
        parse_shifts.words[h] = _mm512_loadu_si512(words);
        parse_shifts.unpacked[h] = _mm512_loadu_si512(unpacked);
    }
    for (uint32_t q = 0; q < 4; q += 1)
    {
        uint8_t dwords[64];
        for (uint32_t d = 0; d < 16; d += 1)
        {
            dwords[4 * d] = (uint8_t)(16 * q + d);
            dwords[4 * d + 1] = 0;
            dwords[4 * d + 2] = 0;
            dwords[4 * d + 3] = 0;
        }
        parse_shifts.dwords[q] = _mm512_loadu_si512(dwords);
    }
}

BUSTER_INLINE __m512i parse_up8(__m512i x, uint32_t k, __m512i fill)
{
    return _mm512_permutex2var_epi8(x, parse_shifts.up8[k], fill);
}

BUSTER_INLINE __m512i parse_down8(__m512i x, uint32_t k, __m512i fill)
{
    return _mm512_permutex2var_epi8(x, parse_shifts.down8[k], fill);
}

// The nearest previous lane whose key is below the lane's threshold, in byte lanes (keys and thresholds unsigned): the
// lane index, or a negative byte (bit 7 set) if no earlier lane in the vector qualifies. The windows of the doubling
// table are built with shifts and vpminub, and searched with in-register permutes: 32, 16, 8, 4, 2 and 1 lanes back.
BUSTER_INLINE __m512i parse_previous_smaller8(__m512i keys, __m512i thresholds)
{
    const __m512i fill = _mm512_set1_epi8((char)0xFF);
    const __m512i one = _mm512_set1_epi8(1);
    __m512i windows[6];
    windows[0] = keys;
    for (uint32_t k = 1; k < 6; k += 1)
    {
        windows[k] = _mm512_min_epu8(windows[k - 1], parse_up8(windows[k - 1], k - 1, fill));
    }
    __m512i p = _mm512_sub_epi8(parse_shifts.lanes8, one);
    for (int32_t k = 5; k >= 0; k -= 1)
    {
        const __m512i v = _mm512_permutexvar_epi8(p, windows[k]);
        // 0 where every key in the window is at or above the threshold, so the search moves past it.
        const __m512i below = _mm512_min_epu8(_mm512_subs_epu8(thresholds, v), one);
        const __m512i step = _mm512_set1_epi8((char)(1 << k));
        p = _mm512_sub_epi8(p, _mm512_andnot_si512(_mm512_sub_epi8(_mm512_setzero_si512(), below), step));
    }
    return p;
}

// ---------------------------------------------------------------------------------------------------------------------
// K1 in AVX-512

// The inclusive prefix sum of signed bytes, in six shifted adds.
BUSTER_INLINE __m512i parse_prefix_sum8(__m512i x)
{
    const __m512i zero = _mm512_setzero_si512();
    for (uint32_t k = 0; k < 6; k += 1)
    {
        x = _mm512_add_epi8(x, parse_up8(x, k, zero));
    }
    return x;
}



__attribute__((noinline)) static bool parse_brackets_block_scalar(const uint8_t* codes, const int8_t* deltas, uint32_t begin, uint32_t end, uint64_t* clamps, uint32_t* enclosing,
                                        uint32_t* open_stack, int64_t* depth)
{
    bool balanced = true;
    for (uint32_t i = begin; i < end; i += 1)
    {
        const int8_t delta = deltas[codes[i]];
        enclosing[i] = *depth > 0 ? open_stack[*depth - 1] : BUSTER_PARSE_NONE;
        if (delta > 0)
        {
            open_stack[*depth] = i;
        }
        *depth += delta;
        balanced &= *depth >= 0;
        *clamps |= (uint64_t)(*depth < 0) << (i - begin);
        *depth = *depth < 0 ? 0 : *depth;
    }
    return balanced;
}

// K1 in AVX-512, 64 tokens a block in byte lanes. The depth is a prefix sum of the deltas; a token's enclosing opener is
// the nearest previous token whose depth before it is lower, found in the block with parse_previous_smaller8 and before
// it in open_stack (the open opener at each depth), of which the 16 entries below the block's starting depth are one
// vpermd away. `open_stack` needs an entry per depth the input reaches, and 16 of BUSTER_PARSE_NONE below depth 0. Each
// block's view goes to `blocks` (ParseBracketBlock), for K2. Returns false if a closer has no opener or a group is still
// open at the end.
static bool parse_brackets_parent(const uint8_t* codes, const int8_t* deltas, uint32_t count, uint32_t* enclosing, uint32_t* open_stack,
                                  ParseBracketBlock* blocks)
{
    const __m512i delta_low = _mm512_loadu_si512(deltas);
    const __m512i delta_high = _mm512_loadu_si512(deltas + 64);
    const __m512i bias = _mm512_set1_epi8(64);
    const __m512i fill = _mm512_set1_epi8(0x7F);
    const __m512i none = _mm512_set1_epi32((int)BUSTER_PARSE_NONE);
    int64_t base = 0;
    bool balanced = true;
    for (uint32_t block = 0; block < count; block += 64)
    {
        const __m512i code = _mm512_loadu_si512(codes + block);
        const __m512i delta = _mm512_permutex2var_epi8(delta_low, code, delta_high);
        const __m512i after = parse_prefix_sum8(delta);
        const __m512i before = _mm512_sub_epi8(after, delta);
        const __m512i keys = _mm512_add_epi8(before, bias);
        const __m512i p = parse_previous_smaller8(keys, keys);
        const __mmask64 found = _mm512_cmplt_epu8_mask(p, _mm512_set1_epi8(64));
        const uint32_t live = count - block < 64 ? count - block : 64;
        const __mmask64 live_mask = live == 64 ? ~(__mmask64)0 : (((__mmask64)1 << live) - 1);
        // The block's view for K2, which needs nothing from before the block: a lane whose opener isn't in the block has
        // it before the block, and the openers still open at its end are those that no token from them on in the block
        // leaves at a lower depth than theirs.
        __m512i suffix = after;
        for (uint32_t k = 0; k < 6; k += 1)
        {
            suffix = _mm512_min_epi8(suffix, parse_down8(suffix, k, fill));
        }
        const __mmask64 openers = _mm512_cmpgt_epi8_mask(delta, _mm512_setzero_si512()) & live_mask;
        uint64_t open = openers & _mm512_cmpeq_epi8_mask(suffix, after);
        ParseBracketBlock* view = &blocks[block / 64];
        _mm512_store_si512(view->opener_lanes, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xFF), found & live_mask, p));
        _mm512_store_si512(view->relative_depths, _mm512_maskz_mov_epi8(live_mask, before));
        view->open = open;
        view->base_depth = (uint32_t)base;
        view->clamps = 0;
        // Tokens whose opener is before the block are at or below its starting depth; at most 15 depths below it the
        // vector path handles them.
        const __mmask64 deep = _mm512_mask_cmplt_epi8_mask(~found & live_mask, before, _mm512_set1_epi8(-15));
        if (deep != 0)
        {
            balanced &= parse_brackets_block_scalar(codes, deltas, block, block + live, &view->clamps, enclosing, open_stack, &base);
        }
        else
        {
            // The open openers at the 16 depths below the block's start (open_stack has BUSTER_PARSE_DEPTH_PADDING entries
            // of no opener below depth 0).
            const __m512i below_vector = _mm512_loadu_si512(open_stack + base - 16);
            const __m512i block_vector = _mm512_set1_epi32((int)block);
            for (uint32_t q = 0; q < 4; q += 1)
            {
                const __m128i p_quarter = q == 0 ? _mm512_extracti32x4_epi32(p, 0) : q == 1 ? _mm512_extracti32x4_epi32(p, 1) :
                                          q == 2 ? _mm512_extracti32x4_epi32(p, 2) : _mm512_extracti32x4_epi32(p, 3);
                const __m128i before_quarter = q == 0 ? _mm512_extracti32x4_epi32(before, 0) : q == 1 ? _mm512_extracti32x4_epi32(before, 1) :
                                               q == 2 ? _mm512_extracti32x4_epi32(before, 2) : _mm512_extracti32x4_epi32(before, 3);
                const __m512i relative = _mm512_cvtepi8_epi32(before_quarter);
                const __m512i inside = _mm512_add_epi32(block_vector, _mm512_cvtepu8_epi32(p_quarter));
                const __m512i outside = _mm512_permutexvar_epi32(_mm512_add_epi32(relative, _mm512_set1_epi32(15)), below_vector);
                const __mmask16 found_quarter = (__mmask16)(found >> (16 * q));
                _mm512_storeu_si512(enclosing + block + 16 * q, _mm512_mask_blend_epi32(found_quarter, outside, inside));
            }
            (void)none;
            // The openers still open at the block's end, onto open_stack, each at its depth before it (#892). A delta is
            // -1, 0 or 1, so those depths are consecutive from the first's: a later open opener's is at least the depth after
            // an earlier one, which it never goes below, and the last opener at a depth between them is open too. So the
            // block's positions of `open`, compressed, are open_stack's entries from the first's depth, a quarter of the
            // block at a time, each store masked to its quarter's openers. The loop over them a lane at a time ran its
            // number of openers, mispredicted at most blocks on the 9700X.
            int8_t before_bytes[64];
            _mm512_storeu_si512(before_bytes, before);
            uint32_t* pushed = open_stack + base + before_bytes[open != 0 ? (uint32_t)__builtin_ctzll(open) : 0];
            for (uint32_t q = 0; q < 4; q += 1)
            {
                const __mmask16 quarter = (__mmask16)(open >> (16 * q));
                const uint32_t opened = (uint32_t)__builtin_popcount(quarter);
                const __m512i positions = _mm512_add_epi32(block_vector, _mm512_setr_epi32((int)(16 * q), (int)(16 * q + 1), (int)(16 * q + 2), (int)(16 * q + 3),
                                                                                            (int)(16 * q + 4), (int)(16 * q + 5), (int)(16 * q + 6), (int)(16 * q + 7),
                                                                                            (int)(16 * q + 8), (int)(16 * q + 9), (int)(16 * q + 10), (int)(16 * q + 11),
                                                                                            (int)(16 * q + 12), (int)(16 * q + 13), (int)(16 * q + 14), (int)(16 * q + 15)));
                _mm512_mask_storeu_epi32(pushed, (__mmask16)_bzhi_u32(0xffffu, opened), _mm512_maskz_compress_epi32(quarter, positions));
                pushed += opened;
            }
            int8_t after_bytes[64];
            _mm512_storeu_si512(after_bytes, after);
            const __mmask64 negative = _mm512_cmplt_epi8_mask(_mm512_add_epi8(after, _mm512_set1_epi8((char)(base < 64 ? base : 64))), _mm512_setzero_si512()) & live_mask;
            balanced &= base >= 64 || negative == 0;
            base += after_bytes[live - 1];
            base = base < 0 ? 0 : base;
        }
    }
    blocks[(count + 63) / 64].base_depth = 0;
    return balanced && base == 0;
}


// A block can reach 64 entries below its starting depth. The depth padding already supplies no opener below
// zero. After a clamp, any lane above zero has an opener in this block. A lane at zero still resolves to the
// padding because its raw depth equals the running minimum. Count new minima below the floor for K2 and
// for the stack writes: all clamps precede the first opener that survives the block.
__attribute__((noinline)) static bool parse_brackets_deep(__m512i before, __m512i after, __m512i previous, __mmask64 found,
                                                        uint32_t begin, uint32_t live, ParseBracketBlock* view, uint32_t* enclosing,
                                                        uint32_t* open_stack, int64_t* depth)
{
    const __m512i zero = _mm512_setzero_si512();
    const __mmask64 active = _bzhi_u64(UINT64_MAX, live);
    const int64_t base = *depth;
    const __m512i floor = _mm512_set1_epi8((char)-(base < 64 ? base : 64));
    if (_mm512_mask_cmplt_epi8_mask(active, after, floor) != 0)
    {
        __m512i minimum = _mm512_min_epi8(before, zero);
        for (uint32_t k = 0; k < 6; k += 1)
        {
            minimum = _mm512_min_epi8(minimum, parse_up8(minimum, k, zero));
        }
        view->clamps = _mm512_mask_cmplt_epi8_mask(active, after, floor) & _mm512_cmplt_epi8_mask(after, minimum);
    }
    const int32_t clamped = __builtin_popcountll(view->clamps);
    const __m512i first = _mm512_set1_epi32((int)begin);
    const __m512i bottom0 = _mm512_loadu_si512(open_stack + base - 64);
    const __m512i bottom1 = _mm512_loadu_si512(open_stack + base - 48);
    const __m512i top0 = _mm512_loadu_si512(open_stack + base - 32);
    const __m512i top1 = _mm512_loadu_si512(open_stack + base - 16);
    uint32_t* pushed = open_stack + base;
    if (view->open != 0)
    {
        const uint32_t earliest = (uint32_t)__builtin_ctzll(view->open);
        const __m128i byte = _mm512_castsi512_si128(_mm512_permutexvar_epi8(_mm512_set1_epi8((char)earliest), before));
        pushed += (int8_t)_mm_cvtsi128_si32(byte) + clamped;
    }
    for (uint32_t q = 0; 16 * q < live; q += 1)
    {
        const uint32_t lane = 16 * q;
        const __m128i offsets = q == 0 ? _mm512_castsi512_si128(before) : q == 1 ? _mm512_extracti32x4_epi32(before, 1) :
                                q == 2 ? _mm512_extracti32x4_epi32(before, 2) : _mm512_extracti32x4_epi32(before, 3);
        const __m128i local = q == 0 ? _mm512_castsi512_si128(previous) : q == 1 ? _mm512_extracti32x4_epi32(previous, 1) :
                              q == 2 ? _mm512_extracti32x4_epi32(previous, 2) : _mm512_extracti32x4_epi32(previous, 3);
        const __m512i index = _mm512_add_epi32(_mm512_cvtepi8_epi32(offsets), _mm512_set1_epi32(63));
        const __mmask16 top = _mm512_cmpge_epi32_mask(index, _mm512_set1_epi32(32));
        const __m512i bottom = _mm512_permutex2var_epi32(bottom0, index, bottom1);
        const __m512i parent = _mm512_mask_mov_epi32(bottom, top, _mm512_permutex2var_epi32(top0, index, top1));
        const __m512i result = _mm512_mask_add_epi32(parent, (__mmask16)(found >> lane), first, _mm512_cvtepu8_epi32(local));
        _mm512_mask_storeu_epi32(enclosing + begin + lane, (__mmask16)(active >> lane), result);
        const __mmask16 open = (__mmask16)(view->open >> lane);
        const __m512i positions = _mm512_add_epi32(_mm512_set1_epi32((int)(begin + lane)), _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15));
        _mm512_mask_compressstoreu_epi32(pushed, open, positions);
        pushed += __builtin_popcount(open);
    }
    const __m128i last = _mm512_castsi512_si128(_mm512_permutexvar_epi8(_mm512_set1_epi8((char)(live - 1)), after));
    *depth = base + (int8_t)_mm_cvtsi128_si32(last) + clamped;
    return view->clamps == 0;
}

// K1 in AVX-512, 64 tokens a block in byte lanes. The depth is a prefix sum of the deltas; a token's enclosing opener is
// the nearest previous token whose depth before it is lower, found in the block with parse_previous_smaller8 and before
// it in open_stack (the open opener at each depth), of which the 16 entries below the block's starting depth are one
// vpermd away. `open_stack` needs an entry per depth the input reaches, and 16 of BUSTER_PARSE_NONE below depth 0. Each
// block's view goes to `blocks` (ParseBracketBlock), for K2. Returns false if a closer has no opener or a group is still
// open at the end.
static bool parse_brackets_avx512(const uint8_t* codes, const int8_t* deltas, uint32_t count, uint32_t* enclosing, uint32_t* open_stack,
                                  ParseBracketBlock* blocks)
{
    const __m512i delta_low = _mm512_loadu_si512(deltas);
    const __m512i delta_high = _mm512_loadu_si512(deltas + 64);
    const __m512i bias = _mm512_set1_epi8(64);
    const __m512i fill = _mm512_set1_epi8(0x7F);
    const __m512i none = _mm512_set1_epi32((int)BUSTER_PARSE_NONE);
    int64_t base = 0;
    bool balanced = true;
    for (uint32_t block = 0; block < count; block += 64)
    {
        const __m512i code = _mm512_loadu_si512(codes + block);
        const __m512i delta = _mm512_permutex2var_epi8(delta_low, code, delta_high);
        const __m512i after = parse_prefix_sum8(delta);
        const __m512i before = _mm512_sub_epi8(after, delta);
        const __m512i keys = _mm512_add_epi8(before, bias);
        const __m512i p = parse_previous_smaller8(keys, keys);
        const __mmask64 found = _mm512_cmplt_epu8_mask(p, _mm512_set1_epi8(64));
        const uint32_t live = count - block < 64 ? count - block : 64;
        const __mmask64 live_mask = live == 64 ? ~(__mmask64)0 : (((__mmask64)1 << live) - 1);
        // The block's view for K2, which needs nothing from before the block: a lane whose opener isn't in the block has
        // it before the block, and the openers still open at its end are those that no token from them on in the block
        // leaves at a lower depth than theirs.
        __m512i suffix = after;
        for (uint32_t k = 0; k < 6; k += 1)
        {
            suffix = _mm512_min_epi8(suffix, parse_down8(suffix, k, fill));
        }
        const __mmask64 openers = _mm512_cmpgt_epi8_mask(delta, _mm512_setzero_si512()) & live_mask;
        uint64_t open = openers & _mm512_cmpeq_epi8_mask(suffix, after);
        ParseBracketBlock* view = &blocks[block / 64];
        _mm512_store_si512(view->opener_lanes, _mm512_mask_mov_epi8(_mm512_set1_epi8((char)0xFF), found & live_mask, p));
        _mm512_store_si512(view->relative_depths, _mm512_maskz_mov_epi8(live_mask, before));
        view->open = open;
        view->base_depth = (uint32_t)base;
        view->clamps = 0;
        // Tokens whose opener is before the block are at or below its starting depth; at most 15 depths below it the
        // vector path handles them.
        const __mmask64 deep = _mm512_mask_cmplt_epi8_mask(~found & live_mask, before, _mm512_set1_epi8(-15));
        if (deep != 0)
        {
            balanced &= parse_brackets_deep(before, after, p, found, block, live, view, enclosing, open_stack, &base);
        }
        else
        {
            // The open openers at the 16 depths below the block's start (open_stack has BUSTER_PARSE_DEPTH_PADDING entries
            // of no opener below depth 0).
            const __m512i below_vector = _mm512_loadu_si512(open_stack + base - 16);
            const __m512i block_vector = _mm512_set1_epi32((int)block);
            for (uint32_t q = 0; q < 4; q += 1)
            {
                const __m128i p_quarter = q == 0 ? _mm512_extracti32x4_epi32(p, 0) : q == 1 ? _mm512_extracti32x4_epi32(p, 1) :
                                          q == 2 ? _mm512_extracti32x4_epi32(p, 2) : _mm512_extracti32x4_epi32(p, 3);
                const __m128i before_quarter = q == 0 ? _mm512_extracti32x4_epi32(before, 0) : q == 1 ? _mm512_extracti32x4_epi32(before, 1) :
                                               q == 2 ? _mm512_extracti32x4_epi32(before, 2) : _mm512_extracti32x4_epi32(before, 3);
                const __m512i relative = _mm512_cvtepi8_epi32(before_quarter);
                const __m512i inside = _mm512_add_epi32(block_vector, _mm512_cvtepu8_epi32(p_quarter));
                const __m512i outside = _mm512_permutexvar_epi32(_mm512_add_epi32(relative, _mm512_set1_epi32(15)), below_vector);
                const __mmask16 found_quarter = (__mmask16)(found >> (16 * q));
                _mm512_storeu_si512(enclosing + block + 16 * q, _mm512_mask_blend_epi32(found_quarter, outside, inside));
            }
            (void)none;
            // The openers still open at the block's end, onto open_stack, each at its depth before it (#892). A delta is
            // -1, 0 or 1, so those depths are consecutive from the first's: a later open opener's is at least the depth after
            // an earlier one, which it never goes below, and the last opener at a depth between them is open too. So the
            // block's positions of `open`, compressed, are open_stack's entries from the first's depth, a quarter of the
            // block at a time, each store masked to its quarter's openers. The loop over them a lane at a time ran its
            // number of openers, mispredicted at most blocks on the 9700X.
            int8_t before_bytes[64];
            _mm512_storeu_si512(before_bytes, before);
            uint32_t* pushed = open_stack + base + before_bytes[open != 0 ? (uint32_t)__builtin_ctzll(open) : 0];
            for (uint32_t q = 0; q < 4; q += 1)
            {
                const __mmask16 quarter = (__mmask16)(open >> (16 * q));
                const uint32_t opened = (uint32_t)__builtin_popcount(quarter);
                const __m512i positions = _mm512_add_epi32(block_vector, _mm512_setr_epi32((int)(16 * q), (int)(16 * q + 1), (int)(16 * q + 2), (int)(16 * q + 3),
                                                                                            (int)(16 * q + 4), (int)(16 * q + 5), (int)(16 * q + 6), (int)(16 * q + 7),
                                                                                            (int)(16 * q + 8), (int)(16 * q + 9), (int)(16 * q + 10), (int)(16 * q + 11),
                                                                                            (int)(16 * q + 12), (int)(16 * q + 13), (int)(16 * q + 14), (int)(16 * q + 15)));
                _mm512_mask_storeu_epi32(pushed, (__mmask16)_bzhi_u32(0xffffu, opened), _mm512_maskz_compress_epi32(quarter, positions));
                pushed += opened;
            }
            int8_t after_bytes[64];
            _mm512_storeu_si512(after_bytes, after);
            const __mmask64 negative = _mm512_cmplt_epi8_mask(_mm512_add_epi8(after, _mm512_set1_epi8((char)(base < 64 ? base : 64))), _mm512_setzero_si512()) & live_mask;
            balanced &= base >= 64 || negative == 0;
            base += after_bytes[live - 1];
            base = base < 0 ? 0 : base;
        }
    }
    blocks[(count + 63) / 64].base_depth = 0;
    return balanced && base == 0;
}
