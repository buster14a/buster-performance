// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// S. A vector compiler for straight-line groups of assignments. Convert a
// run of source-order statements to columns of base, optional member, type,
// displacement and opcode. Perform the lookups and conversions for all live
// lanes. Stop at the first uncertain lane. Interleave compressed output only
// once, never change the order of effects. No training or saved statements.

#ifndef BUSTER_STRIPE_COUNT
#define BUSTER_STRIPE_COUNT 0
#endif
#ifndef BUSTER_STRIPE_MIN
#define BUSTER_STRIPE_MIN 2
#endif

typedef struct Stripe Stripe;
struct Stripe
{
    __m256i word;
    __m256i offset;
    __m512i pointer;
    __mmask8 follow;
    __mmask8 valid;
};

static inline __attribute__((always_inline)) __m256i stripe_lo(__m512i v)
{
    return _mm512_cvtepi64_epi32(v);
}

static inline __attribute__((always_inline)) __m256i stripe_hi(__m512i v)
{
    return _mm512_cvtepi64_epi32(_mm512_srli_epi64(v, 32));
}

static inline __attribute__((always_inline)) __m512i stripe_join(__m256i a, __m256i b)
{
    return _mm512_or_si512(_mm512_cvtepu32_epi64(a), _mm512_slli_epi64(_mm512_cvtepu32_epi64(b), 32));
}

static inline __attribute__((always_inline)) __mmask8 stripe_test(__m256i a, uint32_t mask)
{
    return _mm256_test_epi32_mask(a, _mm256_set1_epi32((int)mask));
}

// Operand locations passed here have already been checked against the
// bounded window and the grammar. Never gather a literal as a name.
static inline __attribute__((always_inline)) Stripe stripe_operand(
    const WfEngine* e, const uint32_t* data, __m256i location, __mmask8 live, __mmask8 literal,
    __mmask8 project, __mmask8 arrow, uint32_t workreg)
{
    const __m256i z = _mm256_setzero_si256();
    const __m256i low4 = _mm256_set1_epi32(15);
    const __m256i id = _mm256_mmask_i32gather_epi32(z, live, location, data, 4);
    const __mmask8 readable = live & ~literal & _mm256_cmplt_epu32_mask(id, _mm256_set1_epi32((int)e->ident_cap));
    const __m512i binding = _mm512_mask_i32gather_epi64(_mm512_setzero_si512(), readable, id, e->binds, 8);
    const __m256i base = stripe_lo(binding);
    const __m256i off = stripe_hi(binding);
    const __m256i reg = _mm256_and_si256(base, low4);
    Stripe s;
    s.valid = live & (literal | stripe_test(base, BUSTER_WF_VAL_FAST_LOCAL));
    s.offset = _mm256_mask_mov_epi32(off, literal, id);
    s.word = _mm256_mask_mov_epi32(base, literal, _mm256_set1_epi32((2 << 8) | BUSTER_WF_VAL_IMM));
    s.pointer = _mm512_setzero_si512();
    s.follow = 0u;
    if (project)
    {
        const __m256i fid = _mm256_mmask_i32gather_epi32(z, project, location, data + 2, 4);
        const __m256i sid = _mm256_and_si256(_mm256_srli_epi32(base, 8 + BUSTER_WF_TY_ID_SHIFT), _mm256_set1_epi32(0x1fff));
        const __m256i key = _mm256_or_si256(_mm256_slli_epi32(sid, 19), _mm256_and_si256(fid, _mm256_set1_epi32(0x7ffff)));
        const __m256i hash = _mm256_mullo_epi32(key, _mm256_set1_epi32((int)UINT32_C(0x9e3779b1)));
        const __m256i pair = _mm256_slli_epi32(_mm256_srli_epi32(hash, 32 - BUSTER_WF_MEMB_L1_SHIFT), 1);
        const __m256i tags = _mm256_mmask_i32gather_epi32(z, project, pair, e->member_l1, 8);
        const __m512i fields = _mm512_mask_i32gather_epi64(_mm512_setzero_si512(), project, pair,
                                                           (const uint8_t*)e->member_l1 + 8, 8);
        // No resolution that could materialize a missing type or touch
        // a lazy index. DOT contributes the base displacement. ARROW
        // uses either the existing pointer or a scratch register.
        const __mmask8 bad = stripe_test(base, BUSTER_WF_VAL_IMM | (BUSTER_WF_TY_ARRAY << 8)) |
                             ~stripe_test(base, BUSTER_WF_TY_STRUCT << 8) |
                             _mm256_cmpneq_epi32_mask(tags, key) | _mm256_cmpeq_epi32_mask(sid, z);
        s.valid &= ~(project & bad);
        s.follow = arrow & stripe_test(base, BUSTER_WF_VAL_LVAL);
        const __m256i resolved = _mm256_mask_mov_epi32(reg, s.follow, _mm256_set1_epi32((int)workreg));
        const __m256i stack = _mm256_maskz_mov_epi32(project & ~arrow, _mm256_and_si256(base, _mm256_set1_epi32(BUSTER_WF_VAL_STACK)));
        const __m256i target = _mm256_or_si256(stripe_lo(fields), _mm256_or_si256(stack, resolved));
        s.word = _mm256_mask_mov_epi32(s.word, project, target);
        const __m256i disp = _mm256_mask_add_epi32(stripe_hi(fields), project & ~arrow, stripe_hi(fields), off);
        s.offset = _mm256_mask_mov_epi32(s.offset, project, disp);
        const __m256i op = _mm256_or_si256(_mm256_set1_epi32((int)(WF_MOP_LOAD_DISP | (3u << 6) | (workreg << 8))),
                                           _mm256_slli_epi32(reg, 12));
        s.pointer = stripe_join(op, off);
    }
    return s;
}

// Interleave four columns of eight operations. A bit belongs to a physical
// operation, not a lane. The sum of the populations advances the cursor.
static inline __attribute__((always_inline)) uint32_t stripe_output(
    uint64_t* out, __m512i a, __m512i b, __m512i c, __m512i d, uint32_t flags)
{
    const __m512i front = _mm512_setr_epi64(0, 8, 1, 9, 2, 10, 3, 11);
    const __m512i back = _mm512_setr_epi64(4, 12, 5, 13, 6, 14, 7, 15);
    const __m512i low = _mm512_setr_epi64(0, 1, 8, 9, 2, 3, 10, 11);
    const __m512i high = _mm512_setr_epi64(4, 5, 12, 13, 6, 7, 14, 15);
    const __m512i ab = _mm512_permutex2var_epi64(a, front, b);
    const __m512i cd = _mm512_permutex2var_epi64(c, front, d);
    _mm512_mask_compressstoreu_epi64(out, (__mmask8)flags, _mm512_permutex2var_epi64(ab, low, cd));
    _mm512_mask_compressstoreu_epi64(out + __builtin_popcount(flags & 255u), (__mmask8)(flags >> 8),
                                     _mm512_permutex2var_epi64(ab, high, cd));
    if ((flags >> 16) != 0u)
    {
        const __m512i tail1 = _mm512_permutex2var_epi64(a, back, b);
        const __m512i tail2 = _mm512_permutex2var_epi64(c, back, d);
        _mm512_mask_compressstoreu_epi64(out + __builtin_popcount(flags & 65535u), (__mmask8)(flags >> 16),
                                         _mm512_permutex2var_epi64(tail1, low, tail2));
        _mm512_mask_compressstoreu_epi64(out + __builtin_popcount(flags & 16777215u), (__mmask8)(flags >> 24),
                                         _mm512_permutex2var_epi64(tail1, high, tail2));
    }
    return (uint32_t)__builtin_popcount(flags);
}

static inline __attribute__((always_inline)) uint32_t stripe_commit(
    WfEngine* e, const Stripe l, const Stripe r, __mmask8 simple, __mmask8 literals)
{
    const __m256i z = _mm256_setzero_si256();
    const __m256i one = _mm256_set1_epi32(1);
    const __m256i three = _mm256_set1_epi32(3);
    const __m256i seven = _mm256_set1_epi32(7);
    const __m256i low4 = _mm256_set1_epi32(15);
    const __m256i lt = _mm256_srli_epi32(l.word, 8);
    const __m256i rt = _mm256_srli_epi32(r.word, 8);
    const __mmask8 lp = stripe_test(lt, BUSTER_WF_TY_PTR_MASK);
    const __mmask8 rp = stripe_test(rt, BUSTER_WF_TY_PTR_MASK);
    const __m256i lsz = _mm256_mask_mov_epi32(_mm256_and_si256(lt, three), lp, three);
    const __m256i rsz = _mm256_mask_mov_epi32(_mm256_and_si256(rt, three), rp, three);
    const __mmask8 lreg = ~stripe_test(l.word, BUSTER_WF_VAL_LVAL);
    const __mmask8 rreg = ~stripe_test(r.word, BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM);
    const __m256i lb = _mm256_and_si256(l.word, low4);
    const __m256i rb = _mm256_and_si256(r.word, low4);
    const __mmask8 wide = _mm256_cmpeq_epi32_mask(lsz, three);
    const __mmask8 zext = literals & wide;
    const __mmask8 reject = (lp & stripe_test(lt, BUSTER_WF_TY_ARRAY)) | (~lp & stripe_test(lt, ~7u)) |
                             (rp & stripe_test(rt, BUSTER_WF_TY_ARRAY)) | (~rp & stripe_test(rt, ~7u)) |
                             stripe_test(l.word, BUSTER_WF_VAL_IMM) | (~literals & stripe_test(r.word, BUSTER_WF_VAL_IMM)) |
                             (wide & ~literals & _mm256_cmpneq_epi32_mask(rsz, three)) |
                             (lreg & _mm256_cmplt_epu32_mask(lsz, _mm256_set1_epi32(2))) |
                             (~simple & stripe_test(_mm256_sllv_epi32(one, lb), (uint32_t)BUSTER_WF_PUSH_MOVE_REGS));
    const __mmask8 safe = l.valid & r.valid & ~reject;
    const uint32_t rows = (uint32_t)__builtin_ctz(256u | ((uint32_t)~safe & 255u));
    const __mmask8 mask = (__mmask8)((1u << rows) - 1u);
    if (rows != 0u)
    {
        // Statement form may use the source register for a memory
        // destination. The general expression form requests RAX.
        const __m256i dst = _mm256_mask_mov_epi32(_mm256_maskz_mov_epi32(simple & rreg, rb), lreg, lb);
        const __mmask8 need = (lreg | ~simple | ~rreg) &
            _mm256_cmpneq_epi32_mask(_mm256_and_si256(r.word, _mm256_set1_epi32(63)), dst);
        const __m256i cls = _mm256_mask_mov_epi32(_mm256_and_si256(rt, seven), rp, three);
        const __m256i form = _mm256_and_si256(_mm256_srli_epi32(r.word, 1), _mm256_set1_epi32(24));
        const __m256i ld = _mm256_mmask_i32gather_epi32(z, mask, _mm256_or_si256(cls, form), wf_load_mop_lut, 4);
        const __m256i opcode = _mm256_mask_mov_epi32(ld, zext, _mm256_set1_epi32(WF_MOP_MOV_RI32 | (3u << 6)));
        const __m256i dst_bits = _mm256_slli_epi32(dst, 8);
        const __m256i store = _mm256_and_si256(_mm256_srlv_epi32(_mm256_set1_epi32((int)UINT32_C(0xe4a4a6a5)),
                                                                 _mm256_slli_epi32(lsz, 3)), _mm256_set1_epi32(255));
        const __m256i x = _mm256_or_si256(opcode, _mm256_or_si256(dst_bits, _mm256_slli_epi32(rb, 12)));
        const __m256i y = _mm256_or_si256(store, _mm256_or_si256(dst_bits, _mm256_slli_epi32(lb, 12)));
        const uint32_t flags = _pdep_u32(l.follow & mask, UINT32_C(0x11111111)) |
                               _pdep_u32(r.follow & mask, UINT32_C(0x22222222)) |
                               _pdep_u32(need & mask, UINT32_C(0x44444444)) |
                               _pdep_u32(~lreg & mask, UINT32_C(0x88888888));
        const uint32_t used = stripe_output(e->mops + e->mop_count, l.pointer, r.pointer,
                                            stripe_join(x, r.offset), stripe_join(y, l.offset), flags);
        e->mop_count += used;
#if BUSTER_STRIPE_COUNT
        work.output += used;
#endif
    }
    return rows;
}

// Classify all positions by the same grammar. At most one field hop on
// either side, to bound dependent gathers. The first gap, non-ordinary
// statement or end of the body terminates the strip. A scalar reader owns
// everything that remains from the first uncommitted position.
BUSTER_WF_WARM
static uint32_t stripe_run(WfEngine* e, const WfTile* t, uint32_t p, uint32_t end)
{
#if BUSTER_STRIPE_COUNT
    ++work.probes;
#endif
    const uint32_t room = end - p;
    const uint64_t valid = room >= 64u ? UINT64_MAX : ((UINT64_C(1) << room) - 1u);
    const __m512i k = _mm512_maskz_loadu_epi8(valid, t->kind + p);
    const uint64_t id = _mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(WF_TOK_IDENT)) & valid;
    const uint64_t num = _mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(WF_TOK_INT)) & valid;
    const uint64_t ender = _mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(WF_TOK_SEMI)) & valid;
    const uint64_t assign = _mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(WF_TOK_ASSIGN)) & valid;
    const uint64_t arrow = _mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(WF_TOK_ARROW)) & valid;
    const uint64_t hop = arrow | (_mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(WF_TOK_DOT)) & valid);
    const uint64_t field = id & (hop >> 1) & (id >> 2);
    const uint64_t short_r = (id | num) & (ender >> 1);
    const uint64_t long_r = field & (ender >> 3);
    const uint64_t short_l = id & (assign >> 1);
    const uint64_t long_l = field & (assign >> 3);
    const uint64_t a = short_l & (short_r >> 2);
    const uint64_t b = short_l & (long_r >> 2);
    const uint64_t c = long_l & (short_r >> 4);
    const uint64_t d = long_l & (long_r >> 4);
    const uint64_t hits = a | b | c | d;
    uint32_t done = 0u;
    if ((hits & 1u) != 0u)
    {
        const uint64_t next = (a << 4) | ((b | c) << 6) | (d << 8);
        // Any statement start in this grammar must coincide with the
        // previous end. A suffix such as 'field = v;' can look like a
        // start, so keep only position zero and positions after ';'.
        const uint64_t slots = hits & ((ender << 1) | 1u);
        const uint64_t breaks = (slots ^ next) & ((ender << 1) & ~UINT64_C(1));
        uint64_t span = slots & (breaks ? ((breaks & -breaks) - 1u) : UINT64_MAX);
        const uint32_t n = (uint32_t)__builtin_popcountll(span);
        const uint32_t length = n < 8u ? n : 8u;
        const __mmask8 live = (__mmask8)((1u << length) - 1u);
#if BUSTER_STRIPE_COUNT
        ++work.nonempty;
        work.matched += length;
#endif
        if (length >= BUSTER_STRIPE_MIN)
        {
            const __mmask8 left_field = (__mmask8)_pext_u64(c | d, span) & live;
            const __mmask8 right_field = (__mmask8)_pext_u64(b | d, span) & live;
            const __mmask8 left_arrow = (__mmask8)_pext_u64(arrow >> 1, span) & left_field;
            const __mmask8 right_arrow = (__mmask8)_pext_u64(((arrow >> 3) & b) | ((arrow >> 5) & d), span) & right_field;
            const __mmask8 immediate = (__mmask8)_pext_u64(((num >> 2) & a) | ((num >> 4) & c), span) & live;
            const __mmask8 simple = (__mmask8)_pext_u64(a, span) & live;
            const __m512i idx = _mm512_setr_epi32(0x03020100, 0x07060504, 0x0b0a0908, 0x0f0e0d0c, 0x13121110, 0x17161514, 0x1b1a1918, 0x1f1e1d1c,
                                                   0x23222120, 0x27262524, 0x2b2a2928, 0x2f2e2d2c, 0x33323130, 0x37363534, 0x3b3a3938, 0x3f3e3d3c);
            const __m256i ls = _mm256_cvtepu8_epi32(_mm512_castsi512_si128(_mm512_maskz_compress_epi8(span, idx)));
            const __m256i rs = _mm256_add_epi32(ls, _mm256_mask_mov_epi32(_mm256_set1_epi32(2), left_field, _mm256_set1_epi32(4)));
            const Stripe l = stripe_operand(e, t->data + p, ls, live, 0, left_field, left_arrow, wf_sreg[0]);
            const Stripe r = stripe_operand(e, t->data + p, rs, live, immediate, right_field, right_arrow, wf_sreg[1]);
            const uint32_t rows = stripe_commit(e, l, r, simple, immediate);
            const uint32_t taken = (1u << rows) - 1u;
            const uint32_t ordinary = taken & ~simple;
            if (ordinary)
            {
                const uint32_t last = 31u - (uint32_t)__builtin_clz(ordinary);
                e->stmt_p = p + (uint32_t)__builtin_ctzll(_pdep_u64(1u << last, span));
            }
            done = 4u * rows + 2u * ((uint32_t)__builtin_popcount(left_field & taken) + (uint32_t)__builtin_popcount(right_field & taken));
#if BUSTER_STRIPE_COUNT
            work.applied += rows;
            work.accepted += rows != 0u;
            work.seats += done;
            work.long_run += rows >= 4u ? rows : 0u;
            work.member += (uint32_t)__builtin_popcount(ordinary);
#endif
        }
    }
    return done;
}
