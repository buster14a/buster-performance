// What K-Gang would write for a gang of LANES = 16 * R lanes, R registers of 32-bit values: one gang a turn, one accumulator
// a lane, fusing where the plain loop does. Nothing is unrolled, blocked or given further accumulators.
// The forms of the last turns: mc a masked copy of the body, fm the body always masked, sr the serial loop. After turns of more
// than one register: sk a masked copy that stops after the last register with an element, nt a masked loop of one register.
#define NAME(kernel, form) S0_CAT(S0_CAT(kernel, form), LANES)
#define EACH(r) _Pragma("clang loop unroll(full)") for (uint32_t r = 0; r < R; r += 1)

// The lanes that are there when LEFT elements are left: under LANES of them in `of`, any number in `upto`.
S0_INLINE void NAME(lanes, bits)(__mmask16 k[R], uint64_t bits)
{
    EACH(r)
    {
        k[r] = (__mmask16)(bits >> (16u * r));
    }
}

S0_INLINE void NAME(lanes, of)(__mmask16 k[R], size_t left)
{
    NAME(lanes, bits)(k, _bzhi_u64(UINT64_MAX, (uint32_t)left));
}

S0_INLINE void NAME(lanes, upto)(__mmask16 k[R], size_t left)
{
    NAME(lanes, bits)(k, _bzhi_u64(UINT64_MAX, (uint32_t)(left < 64u ? left : 64u)));
}

// One kernel in each form. SETUP declares what the turns need, TURN(all) does the lanes from I on, TURN16(j, r) those of
// k16 from J on, in register R, FINISH ends a reduction and SERIAL is the plain loop's body.
#define HEAD(name, form, ret, params, setup) \
    S0_KERNEL ret NAME(name, form) params \
    { \
        __mmask16 k[R] = { 0 }; \
        size_t i = 0; \
        const size_t whole = n & ~(size_t)(LANES - 1); \
        (void)whole; \
        setup
#define FORM_MC(name, ret, params, setup, turn, turn16, finish, serial, result) \
    HEAD(name, mc, ret, params, setup) \
        for (; i < whole; i += LANES) \
        { \
            turn(true); \
        } \
        if (i < n) \
        { \
            NAME(lanes, of)(k, n - i); \
            turn(false); \
        } \
        finish \
        return result; \
    }
#define FORM_FM(name, ret, params, setup, turn, turn16, finish, serial, result) \
    HEAD(name, fm, ret, params, setup) \
        const __m512i end = _mm512_set1_epi32((int)n); \
        __m512i at = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15); \
        for (; i < n; i += LANES) \
        { \
            k[0] = _mm512_cmplt_epu32_mask(at, end); \
            at = _mm512_add_epi32(at, _mm512_set1_epi32(16)); \
            turn(false); \
        } \
        finish \
        return result; \
    }
#define FORM_SR(name, ret, params, setup, turn, turn16, finish, serial, result) \
    HEAD(name, sr, ret, params, setup) \
        for (; i < whole; i += LANES) \
        { \
            turn(true); \
        } \
        finish \
        for (; i < n; i += 1) \
        { \
            serial; \
        } \
        return result; \
    }
#define FORM_NT(name, ret, params, setup, turn, turn16, finish, serial, result) \
    HEAD(name, nt, ret, params, setup) \
        for (; i < whole; i += LANES) \
        { \
            turn(true); \
        } \
        for (; i < n; i += 16) \
        { \
            __mmask16 k16[1]; \
            lanes_upto_16(k16, n - i); \
            turn16(i, 0); \
        } \
        finish \
        return result; \
    }
#define FORM_SK(name, ret, params, setup, turn, turn16, finish, serial, result) \
    HEAD(name, sk, ret, params, setup) \
        for (; i < whole; i += LANES) \
        { \
            turn(true); \
        } \
        const size_t left = n - i; \
        NAME(lanes, of)(k, left); \
        EACH(r) \
        { \
            if (left <= 16u * r) \
            { \
                break; \
            } \
            const __mmask16 k16[1] = { k[r] }; \
            turn16(i + 16u * r, r); \
        } \
        finish \
        return result; \
    }
#if R == 1
#define FORMS(...) FORM_MC(__VA_ARGS__) FORM_FM(__VA_ARGS__) FORM_SR(__VA_ARGS__)
#else
#define FORMS(...) FORM_MC(__VA_ARGS__) FORM_NT(__VA_ARGS__) FORM_SK(__VA_ARGS__)
#endif

// ---------------------------------------------------------------- y += a * x

S0_INLINE void NAME(axpy, turn)(float* y, const float* x, __m512 a, const __mmask16 k[R], bool all)
{
    __m512 vx[R];
    __m512 vy[R];
    EACH(r)
    {
        vx[r] = all ? _mm512_loadu_ps(x + 16u * r) : _mm512_maskz_loadu_ps(k[r], x + 16u * r);
    }
    EACH(r)
    {
        vy[r] = all ? _mm512_loadu_ps(y + 16u * r) : _mm512_maskz_loadu_ps(k[r], y + 16u * r);
    }
    EACH(r)
    {
        vy[r] = _mm512_fmadd_ps(a, vx[r], vy[r]);
    }
    EACH(r)
    {
        if (all)
        {
            _mm512_storeu_ps(y + 16u * r, vy[r]);
        }
        else
        {
            _mm512_mask_storeu_ps(y + 16u * r, k[r], vy[r]);
        }
    }
}

#define AXPY_TURN(all) NAME(axpy, turn)(y + i, x + i, va, k, all)
#define AXPY_TURN16(j, r) axpy_turn_16(y + (j), x + (j), va, k16, false)
FORMS(axpy, void, (float* restrict y, const float* restrict x, float a, size_t n), const __m512 va = _mm512_set1_ps(a);,
      AXPY_TURN, AXPY_TURN16, , y[i] += a * x[i], )
#undef AXPY_TURN16
#undef AXPY_TURN

// ---------------------------------------------------------------- s += x * y

S0_INLINE void NAME(dot, turn)(__m512 acc[R], const float* x, const float* y, const __mmask16 k[R], bool all, bool fused)
{
    __m512 vx[R];
    __m512 vy[R];
    EACH(r)
    {
        vx[r] = all ? _mm512_loadu_ps(x + 16u * r) : _mm512_maskz_loadu_ps(k[r], x + 16u * r);
    }
    EACH(r)
    {
        vy[r] = all ? _mm512_loadu_ps(y + 16u * r) : _mm512_maskz_loadu_ps(k[r], y + 16u * r);
    }
    EACH(r)
    {
        if (fused)
        {
            acc[r] = all ? _mm512_fmadd_ps(vx[r], vy[r], acc[r]) : _mm512_mask3_fmadd_ps(vx[r], vy[r], acc[r], k[r]);
        }
        else
        {
            const __m512 p = _mm512_mul_ps(vx[r], vy[r]);
            acc[r] = all ? _mm512_add_ps(acc[r], p) : _mm512_mask_add_ps(acc[r], k[r], acc[r], p);
        }
    }
}

// The lanes' sums, halves on halves, then the initial value.
S0_INLINE float NAME(dot, total)(float s, __m512 acc[R])
{
#if R == 4
    acc[0] = _mm512_add_ps(acc[0], acc[2]);
    acc[1] = _mm512_add_ps(acc[1], acc[3]);
#endif
#if R >= 2
    acc[0] = _mm512_add_ps(acc[0], acc[1]);
#endif
    const __m256 v8 = _mm256_add_ps(_mm512_castps512_ps256(acc[0]), _mm512_extractf32x8_ps(acc[0], 1));
    const __m128 v4 = _mm_add_ps(_mm256_castps256_ps128(v8), _mm256_extractf128_ps(v8, 1));
    const __m128 v2 = _mm_add_ps(v4, _mm_movehl_ps(v4, v4));
    const __m128 v1 = _mm_add_ss(v2, _mm_movehdup_ps(v2));
    return s + _mm_cvtss_f32(v1);
}

#define DOT_PARAMS (float s, const float* restrict x, const float* restrict y, size_t n)
#define DOT_SETUP \
    __m512 acc[R]; \
    EACH(r) \
    { \
        acc[r] = _mm512_set1_ps(-0.0f); \
    }
#define DOT_TURN(all) NAME(dot, turn)(acc, x + i, y + i, k, all, true)
#define DOT2_TURN(all) NAME(dot, turn)(acc, x + i, y + i, k, all, false)
#define DOT_TURN16(j, r) dot_turn_16(acc + (r), x + (j), y + (j), k16, false, true)
#define DOT2_TURN16(j, r) dot_turn_16(acc + (r), x + (j), y + (j), k16, false, false)
FORMS(dot, float, DOT_PARAMS, DOT_SETUP, DOT_TURN, DOT_TURN16,
      s = NAME(dot, total)(s, acc);, s += x[i] * y[i], s)
#pragma STDC FP_CONTRACT OFF
FORMS(dot2, float, DOT_PARAMS, DOT_SETUP, DOT2_TURN, DOT2_TURN16,
      s = NAME(dot, total)(s, acc);, s += x[i] * y[i], s)
#pragma STDC FP_CONTRACT DEFAULT
#undef DOT2_TURN16
#undef DOT_TURN16
#undef DOT2_TURN
#undef DOT_TURN
#undef DOT_SETUP
#undef DOT_PARAMS

// ---------------------------------------------------------------- s += a, bytes to 32 bits

S0_INLINE void NAME(sum, turn)(__m512i acc[R], const uint8_t* a, const __mmask16 k[R], bool all)
{
    EACH(r)
    {
        const __m128i b = all ? _mm_loadu_si128((const __m128i*)(a + 16u * r)) : _mm_maskz_loadu_epi8(k[r], a + 16u * r);
        acc[r] = _mm512_add_epi32(acc[r], _mm512_cvtepu8_epi32(b));
    }
}

S0_INLINE uint32_t NAME(sum, total)(uint32_t s, __m512i acc[R])
{
#if R == 4
    acc[0] = _mm512_add_epi32(acc[0], acc[2]);
    acc[1] = _mm512_add_epi32(acc[1], acc[3]);
#endif
#if R >= 2
    acc[0] = _mm512_add_epi32(acc[0], acc[1]);
#endif
    const __m256i v8 = _mm256_add_epi32(_mm512_castsi512_si256(acc[0]), _mm512_extracti32x8_epi32(acc[0], 1));
    const __m128i v4 = _mm_add_epi32(_mm256_castsi256_si128(v8), _mm256_extracti128_si256(v8, 1));
    const __m128i v2 = _mm_add_epi32(v4, _mm_unpackhi_epi64(v4, v4));
    const __m128i v1 = _mm_add_epi32(v2, _mm_shuffle_epi32(v2, 1));
    return s + (uint32_t)_mm_cvtsi128_si32(v1);
}

#define SUM_SETUP \
    __m512i acc[R]; \
    EACH(r) \
    { \
        acc[r] = _mm512_setzero_si512(); \
    }
#define SUM_TURN(all) NAME(sum, turn)(acc, a + i, k, all)
#define SUM_TURN16(j, r) sum_turn_16(acc + (r), a + (j), k16, false)
FORMS(sum, uint32_t, (uint32_t s, const uint8_t* restrict a, size_t n), SUM_SETUP, SUM_TURN, SUM_TURN16,
      s = NAME(sum, total)(s, acc);, s += a[i], s)
#undef SUM_TURN16
#undef SUM_TURN
#undef SUM_SETUP

// ---------------------------------------------------------------- the blend of two byte arrays, in 32-bit lanes

S0_INLINE void NAME(blend, turn)(uint8_t* out, const uint8_t* a, const uint8_t* b, __m512i w, __m512i v, const __mmask16 k[R], bool all)
{
    __m512i x[R];
    EACH(r)
    {
        const __m128i pa = all ? _mm_loadu_si128((const __m128i*)(a + 16u * r)) : _mm_maskz_loadu_epi8(k[r], a + 16u * r);
        const __m128i pb = all ? _mm_loadu_si128((const __m128i*)(b + 16u * r)) : _mm_maskz_loadu_epi8(k[r], b + 16u * r);
        const __m512i xa = _mm512_mullo_epi32(_mm512_cvtepu8_epi32(pa), w);
        const __m512i xb = _mm512_mullo_epi32(_mm512_cvtepu8_epi32(pb), v);
        x[r] = _mm512_srli_epi32(_mm512_add_epi32(xa, xb), 8);
    }
    EACH(r)
    {
        if (all)
        {
            _mm_storeu_si128((__m128i*)(out + 16u * r), _mm512_cvtepi32_epi8(x[r]));
        }
        else
        {
            _mm512_mask_cvtepi32_storeu_epi8(out + 16u * r, k[r], x[r]);
        }
    }
}

#define BLEND_SETUP \
    const __m512i vw = _mm512_set1_epi32((int)w); \
    const __m512i vv = _mm512_set1_epi32((int)(256u - w));
#define BLEND_TURN(all) NAME(blend, turn)(out + i, a + i, b + i, vw, vv, k, all)
#define BLEND_TURN16(j, r) blend_turn_16(out + (j), a + (j), b + (j), vw, vv, k16, false)
FORMS(blend, void, (uint8_t* restrict out, const uint8_t* restrict a, const uint8_t* restrict b, uint32_t w, size_t n), BLEND_SETUP,
      BLEND_TURN, BLEND_TURN16, , out[i] = (uint8_t)((a[i] * w + b[i] * (256u - w)) >> 8), )
#undef BLEND_TURN16
#undef BLEND_TURN
#undef BLEND_SETUP

// ---------------------------------------------------------------- held out: clamp

S0_INLINE void NAME(clamp, turn)(int32_t* out, const int32_t* a, __m512i lo, __m512i hi, const __mmask16 k[R], bool all)
{
    EACH(r)
    {
        const __m512i x = all ? _mm512_loadu_si512(a + 16u * r) : _mm512_maskz_loadu_epi32(k[r], a + 16u * r);
        const __m512i y = _mm512_min_epi32(_mm512_max_epi32(x, lo), hi);
        if (all)
        {
            _mm512_storeu_si512(out + 16u * r, y);
        }
        else
        {
            _mm512_mask_storeu_epi32(out + 16u * r, k[r], y);
        }
    }
}

#define CLAMP_SETUP \
    const __m512i vlo = _mm512_set1_epi32(lo); \
    const __m512i vhi = _mm512_set1_epi32(hi);
#define CLAMP_TURN(all) NAME(clamp, turn)(out + i, a + i, vlo, vhi, k, all)
#define CLAMP_TURN16(j, r) clamp_turn_16(out + (j), a + (j), vlo, vhi, k16, false)
FORMS(clamp, void, (int32_t* restrict out, const int32_t* restrict a, int32_t lo, int32_t hi, size_t n), CLAMP_SETUP, CLAMP_TURN,
      CLAMP_TURN16, , const int32_t x = a[i] < lo ? lo : a[i]; out[i] = x > hi ? hi : x, )
#undef CLAMP_TURN16
#undef CLAMP_TURN
#undef CLAMP_SETUP

// ---------------------------------------------------------------- one row of a matrix product: each lane sums over k

S0_INLINE void NAME(row, turn)(float* c, const float* a, const float* b, size_t stride, size_t inner, const __mmask16 k[R], bool all)
{
    __m512 s[R];
    EACH(r)
    {
        s[r] = _mm512_setzero_ps();
    }
    for (size_t q = 0; q < inner; q += 1)
    {
        const __m512 x = _mm512_set1_ps(a[q]);
        EACH(r)
        {
            const float* const p = b + q * stride + 16u * r;
            s[r] = _mm512_fmadd_ps(x, all ? _mm512_loadu_ps(p) : _mm512_maskz_loadu_ps(k[r], p), s[r]);
        }
    }
    EACH(r)
    {
        if (all)
        {
            _mm512_storeu_ps(c + 16u * r, s[r]);
        }
        else
        {
            _mm512_mask_storeu_ps(c + 16u * r, k[r], s[r]);
        }
    }
}

S0_KERNEL void NAME(row, mc)(float* restrict c, const float* restrict a, const float* restrict b, size_t stride, size_t inner, size_t n)
{
    size_t j = 0;
    __mmask16 k[R] = { 0 };
    const size_t whole = n & ~(size_t)(LANES - 1);
    for (; j < whole; j += LANES)
    {
        NAME(row, turn)(c + j, a, b + j, stride, inner, k, true);
    }
    if (j < n)
    {
        NAME(lanes, of)(k, n - j);
        NAME(row, turn)(c + j, a, b + j, stride, inner, k, false);
    }
}

// ---------------------------------------------------------------- the filter: a claim of 1 under a mask, and a store there

S0_KERNEL size_t NAME(filter, mc)(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t)
{
    const __m512i vt = _mm512_set1_epi32((int)t);
    size_t at = 0;
    for (size_t i = 0; i < n; i += LANES)
    {
        __mmask16 k[R];
        __mmask16 m[R];
        __m512i x[R];
        NAME(lanes, upto)(k, n - i);
        EACH(r)
        {
            x[r] = _mm512_maskz_loadu_epi32(k[r], in + i + 16u * r);
            m[r] = _mm512_mask_cmplt_epu32_mask(k[r], x[r], vt);
        }
        EACH(r)
        {
            const uint32_t count = (uint32_t)_mm_popcnt_u32(m[r]);
            _mm512_mask_storeu_epi32(out + at, (__mmask16)_bzhi_u32(0xFFFFu, count), _mm512_maskz_compress_epi32(m[r], x[r]));
            at += count;
        }
    }
    return at;
}

// ---------------------------------------------------------------- loops of a different length in each lane, masked

S0_INLINE bool NAME(any, of)(const __mmask16 k[R])
{
#if R == 4
    return (_kortestz_mask16_u8(_kor_mask16(k[0], k[1]), _kor_mask16(k[2], k[3]))) == 0;
#elif R == 2
    return _kortestz_mask16_u8(k[0], k[1]) == 0;
#else
    return _kortestz_mask16_u8(k[0], k[0]) == 0;
#endif
}

typedef struct NAME(Escape, State) NAME(Escape, State);
struct NAME(Escape, State)
{
    __m512 cr[R];
    __m512 ci[R];
    __m512 zr[R];
    __m512 zi[R];
    __m512i count[R];
};

// The test at the top of the plain loop's body, then the rest of it for every lane.
S0_INLINE void NAME(escape, test)(NAME(Escape, State)* s, __mmask16 live[R])
{
    const __m512 four = _mm512_set1_ps(4.0f);
    EACH(r)
    {
        const __m512 mag = _mm512_fmadd_ps(s->zr[r], s->zr[r], _mm512_mul_ps(s->zi[r], s->zi[r]));
        live[r] = _mm512_mask_cmp_ps_mask(live[r], mag, four, _CMP_NGT_UQ);
    }
}

S0_INLINE void NAME(escape, step)(NAME(Escape, State)* s, const __mmask16 live[R])
{
    const __m512i one = _mm512_set1_epi32(1);
    EACH(r)
    {
        const __m512 nr = _mm512_fmsub_ps(s->zr[r], s->zr[r], _mm512_mul_ps(s->zi[r], s->zi[r]));
        const __m512 ni = _mm512_mul_ps(_mm512_add_ps(s->zr[r], s->zr[r]), s->zi[r]);
        s->count[r] = _mm512_mask_add_epi32(s->count[r], live[r], s->count[r], one);
        s->zr[r] = _mm512_add_ps(s->cr[r], nr);
        s->zi[r] = _mm512_add_ps(s->ci[r], ni);
    }
}

S0_KERNEL void NAME(escape, fm)(const float* restrict cx, const float* restrict cy, uint32_t* restrict out, size_t n)
{
    for (size_t i = 0; i < n; i += LANES)
    {
        NAME(Escape, State) s;
        __mmask16 k[R];
        __mmask16 live[R];
        NAME(lanes, upto)(k, n - i);
        EACH(r)
        {
            s.cr[r] = _mm512_maskz_loadu_ps(k[r], cx + i + 16u * r);
            s.ci[r] = _mm512_maskz_loadu_ps(k[r], cy + i + 16u * r);
            s.zr[r] = s.cr[r];
            s.zi[r] = s.ci[r];
            s.count[r] = _mm512_setzero_si512();
            live[r] = k[r];
        }
        for (uint32_t t = 0; t < S0_LIMIT; t += 1)
        {
            NAME(escape, test)(&s, live);
            if (!NAME(any, of)(live))
            {
                break;
            }
            NAME(escape, step)(&s, live);
        }
        EACH(r)
        {
            _mm512_mask_storeu_epi32(out + i + 16u * r, k[r], s.count[r]);
        }
    }
}

typedef struct NAME(Gcd, State) NAME(Gcd, State);
struct NAME(Gcd, State)
{
    __m512i a[R];
    __m512i b[R];
};

S0_INLINE void NAME(gcd, step)(NAME(Gcd, State)* s, const __mmask16 live[R])
{
    EACH(r)
    {
        const __m512i rem = s0_mod(s->a[r], s->b[r]);
        s->a[r] = _mm512_mask_mov_epi32(s->a[r], live[r], s->b[r]);
        s->b[r] = _mm512_mask_mov_epi32(s->b[r], live[r], rem);
    }
}

S0_KERNEL void NAME(gcd, fm)(const uint32_t* restrict pa, const uint32_t* restrict pb, uint32_t* restrict out, size_t n)
{
    for (size_t i = 0; i < n; i += LANES)
    {
        NAME(Gcd, State) s;
        __mmask16 k[R];
        __mmask16 live[R];
        NAME(lanes, upto)(k, n - i);
        EACH(r)
        {
            s.a[r] = _mm512_maskz_loadu_epi32(k[r], pa + i + 16u * r);
            s.b[r] = _mm512_maskz_loadu_epi32(k[r], pb + i + 16u * r);
            live[r] = k[r];
        }
        for (;;)
        {
            EACH(r)
            {
                live[r] = _mm512_mask_test_epi32_mask(live[r], s.b[r], s.b[r]);
            }
            if (!NAME(any, of)(live))
            {
                break;
            }
            NAME(gcd, step)(&s, live);
        }
        EACH(r)
        {
            _mm512_mask_storeu_epi32(out + i + 16u * r, k[r], s.a[r]);
        }
    }
}

typedef struct NAME(Lookup, State) NAME(Lookup, State);
struct NAME(Lookup, State)
{
    __m512i key[R];
    __m512i e[R];
};

S0_INLINE __m512i NAME(lookup, start)(const Chains* t, __m512i key, __mmask16 k, __m512i old)
{
    const __m512i h = _mm512_srl_epi32(_mm512_mullo_epi32(key, _mm512_set1_epi32((int)UINT32_C(2654435761))), _mm_cvtsi32_si128((int)t->shift));
    return _mm512_mask_i32gather_epi32(old, k, h, t->head, 4);
}

// e != NONE && key[e] != key, for the lanes of LIVE.
S0_INLINE void NAME(lookup, test)(const Chains* t, const NAME(Lookup, State)* s, __mmask16 live[R])
{
    EACH(r)
    {
        const __mmask16 there = _mm512_mask_cmpneq_epi32_mask(live[r], s->e[r], _mm512_set1_epi32(-1));
        const __m512i found = _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), there, s->e[r], t->key, 4);
        live[r] = _mm512_mask_cmpneq_epi32_mask(there, found, s->key[r]);
    }
}

S0_INLINE void NAME(lookup, step)(const Chains* t, NAME(Lookup, State)* s, const __mmask16 live[R])
{
    EACH(r)
    {
        s->e[r] = _mm512_mask_i32gather_epi32(s->e[r], live[r], s->e[r], t->next, 4);
    }
}

S0_KERNEL void NAME(lookup, fm)(const Chains* restrict t, const uint32_t* restrict keys, uint32_t* restrict out, size_t n)
{
    for (size_t i = 0; i < n; i += LANES)
    {
        NAME(Lookup, State) s;
        __mmask16 k[R];
        __mmask16 live[R];
        NAME(lanes, upto)(k, n - i);
        EACH(r)
        {
            s.key[r] = _mm512_maskz_loadu_epi32(k[r], keys + i + 16u * r);
            s.e[r] = NAME(lookup, start)(t, s.key[r], k[r], _mm512_setzero_si512());
            live[r] = k[r];
        }
        for (;;)
        {
            NAME(lookup, test)(t, &s, live);
            if (!NAME(any, of)(live))
            {
                break;
            }
            NAME(lookup, step)(t, &s, live);
        }
        EACH(r)
        {
            _mm512_mask_storeu_epi32(out + i + 16u * r, k[r], s.e[r]);
        }
    }
}

// ---------------------------------------------------------------- the same loops with lane refill
//
// A lane that has finished waits until IDLE lanes of the gang do; then their results go to their places and the next elements
// come in, in order. SCATTER: by vpscatterdd, or else by a store a lane.

S0_INLINE uint32_t NAME(live, count)(const __mmask16 k[R])
{
    uint64_t bits = 0;
    EACH(r)
    {
        bits |= (uint64_t)k[r] << (16u * r);
    }
    return (uint32_t)_mm_popcnt_u64(bits);
}

// The elements for the lanes of IDLE: which of them get one, and in *AT the number of elements used so far.
S0_INLINE __mmask16 NAME(refill, take)(__mmask16 idle, size_t left)
{
    return (__mmask16)_pdep_u32(_bzhi_u32(0xFFFFu, (uint32_t)(left < 16u ? left : 16u)), idle);
}

#define REFILL(kernel, State_, args, load, test, step, result) \
    S0_INLINE void NAME(kernel, refill)(args, uint32_t* restrict out, size_t n, uint32_t idle, bool scatter) \
    { \
        const __m512i iota = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15); \
        NAME(State_, State) s; \
        __m512i id[R]; \
        __mmask16 full[R]; \
        __mmask16 live[R]; \
        size_t next = 0; \
        memset(&s, 0, sizeof(s)); \
        EACH(r) \
        { \
            id[r] = _mm512_setzero_si512(); \
            full[r] = 0; \
            live[r] = 0; \
        } \
        for (;;) \
        { \
            test; \
            const uint32_t count = NAME(live, count)(live); \
            if (count <= (next < n ? LANES - idle : 0u)) \
            { \
                EACH(r) \
                { \
                    const __mmask16 done = (__mmask16)(full[r] & ~live[r]); \
                    const __m512i res = result; \
                    if (scatter) \
                    { \
                        _mm512_mask_i32scatter_epi32(out, done, id[r], res, 4); \
                    } \
                    else \
                    { \
                        uint32_t to[16] __attribute__((aligned(64))); \
                        uint32_t what[16] __attribute__((aligned(64))); \
                        const uint32_t m = (uint32_t)_mm_popcnt_u32(done); \
                        _mm512_store_si512(to, _mm512_maskz_compress_epi32(done, id[r])); \
                        _mm512_store_si512(what, _mm512_maskz_compress_epi32(done, res)); \
                        for (uint32_t q = 0; q < m; q += 1) \
                        { \
                            out[to[q]] = what[q]; \
                        } \
                    } \
                    const __mmask16 in = NAME(refill, take)((__mmask16)~live[r], n - next); \
                    id[r] = _mm512_mask_expand_epi32(id[r], in, _mm512_add_epi32(iota, _mm512_set1_epi32((int)next))); \
                    load; \
                    next += (uint32_t)_mm_popcnt_u32(in); \
                    full[r] = (__mmask16)(live[r] | in); \
                    live[r] = full[r]; \
                } \
                if (!NAME(any, of)(live)) \
                { \
                    break; \
                } \
                continue; \
            } \
            step; \
        } \
    }

#define ESCAPE_ARGS const float *restrict cx, const float *restrict cy
REFILL(escape, Escape, ESCAPE_ARGS,
       s.cr[r] = _mm512_mask_expandloadu_ps(s.cr[r], in, cx + next);
       s.ci[r] = _mm512_mask_expandloadu_ps(s.ci[r], in, cy + next);
       s.zr[r] = _mm512_mask_mov_ps(s.zr[r], in, s.cr[r]);
       s.zi[r] = _mm512_mask_mov_ps(s.zi[r], in, s.ci[r]);
       s.count[r] = _mm512_mask_mov_epi32(s.count[r], in, _mm512_setzero_si512()),
       NAME(escape, test)(&s, live);
       EACH(r)
       {
           live[r] = _mm512_mask_cmplt_epu32_mask(live[r], s.count[r], _mm512_set1_epi32(S0_LIMIT));
       },
       NAME(escape, step)(&s, live),
       s.count[r])

#define GCD_ARGS const uint32_t *restrict pa, const uint32_t *restrict pb
REFILL(gcd, Gcd, GCD_ARGS,
       s.a[r] = _mm512_mask_expandloadu_epi32(s.a[r], in, pa + next);
       s.b[r] = _mm512_mask_expandloadu_epi32(s.b[r], in, pb + next),
       EACH(r)
       {
           live[r] = _mm512_mask_test_epi32_mask(live[r], s.b[r], s.b[r]);
       },
       NAME(gcd, step)(&s, live),
       s.a[r])

#define LOOKUP_ARGS const Chains *restrict t, const uint32_t *restrict keys
REFILL(lookup, Lookup, LOOKUP_ARGS,
       s.key[r] = _mm512_mask_expandloadu_epi32(s.key[r], in, keys + next);
       s.e[r] = NAME(lookup, start)(t, s.key[r], in, s.e[r]),
       NAME(lookup, test)(t, &s, live),
       NAME(lookup, step)(t, &s, live),
       s.e[r])

#define REFILLS(suffix, idle, scatter) \
    S0_KERNEL void NAME(escape, suffix)(ESCAPE_ARGS, uint32_t* restrict out, size_t n) \
    { \
        NAME(escape, refill)(cx, cy, out, n, idle, scatter); \
    } \
    S0_KERNEL void NAME(gcd, suffix)(GCD_ARGS, uint32_t* restrict out, size_t n) \
    { \
        NAME(gcd, refill)(pa, pb, out, n, idle, scatter); \
    } \
    S0_KERNEL void NAME(lookup, suffix)(LOOKUP_ARGS, uint32_t* restrict out, size_t n) \
    { \
        NAME(lookup, refill)(t, keys, out, n, idle, scatter); \
    }
REFILLS(rq_i, LANES / 4u, true)
REFILLS(rh_i, LANES / 2u, true)
REFILLS(rt_i, LANES * 3u / 4u, true)
REFILLS(rq_m, LANES / 4u, false)
REFILLS(rh_m, LANES / 2u, false)
REFILLS(rt_m, LANES * 3u / 4u, false)

#undef REFILLS
#undef LOOKUP_ARGS
#undef GCD_ARGS
#undef ESCAPE_ARGS
#undef REFILL
#undef FORMS
#undef FORM_SK
#undef FORM_NT
#undef FORM_SR
#undef FORM_FM
#undef FORM_MC
#undef HEAD
#undef EACH
#undef NAME
