// out[i] = a[i] / b[i] over N elements: a loop of scalar divisions, one division for each lane with the divisor of a lane that isn't there
// made 1, and the way through floating point. All lanes are there.
#define SCALAR(NAME, T) __attribute__((noinline)) void scalar_##NAME(T* restrict o, const T* a, const T* b, int n) \
    { _Pragma("clang loop vectorize(disable) interleave(disable)") for (int i = 0; i < n; i++) o[i] = (T)(a[i] / b[i]); }
SCALAR(u64, uint64_t) SCALAR(s64, int64_t) SCALAR(u32, uint32_t) SCALAR(s32, int32_t) SCALAR(u16, uint16_t) SCALAR(s16, int16_t)

// each lane out of the vectors, through a general register, and back in
#define LANES64(NAME, T) __attribute__((noinline)) void lanes_##NAME(T* restrict o, const T* a, const T* b, int n) \
{ \
    const __m512i one = _mm512_set1_epi64(1); \
    for (int i = 0; i < n; i += 8) \
    { \
        __mmask8 there = 0xFF; __asm__("" : "+k"(there)); \
        const __m512i va = _mm512_loadu_si512(a + i), vb = _mm512_mask_blend_epi64(there, one, _mm512_loadu_si512(b + i)); \
        __m128i q[4]; \
        for (int j = 0; j < 4; j++) \
        { \
            const __m128i xa = j == 0 ? _mm512_extracti64x2_epi64(va, 0) : j == 1 ? _mm512_extracti64x2_epi64(va, 1) : j == 2 ? _mm512_extracti64x2_epi64(va, 2) : _mm512_extracti64x2_epi64(va, 3); \
            const __m128i xb = j == 0 ? _mm512_extracti64x2_epi64(vb, 0) : j == 1 ? _mm512_extracti64x2_epi64(vb, 1) : j == 2 ? _mm512_extracti64x2_epi64(vb, 2) : _mm512_extracti64x2_epi64(vb, 3); \
            q[j] = _mm_insert_epi64(_mm_cvtsi64_si128((long long)((T)_mm_cvtsi128_si64(xa) / (T)_mm_cvtsi128_si64(xb))), (long long)((T)_mm_extract_epi64(xa, 1) / (T)_mm_extract_epi64(xb, 1)), 1); \
        } \
        _mm512_storeu_si512(o + i, _mm512_inserti64x4(_mm512_castsi256_si512(_mm256_set_m128i(q[1], q[0])), _mm256_set_m128i(q[3], q[2]), 1)); \
    } \
}
LANES64(u64, uint64_t) LANES64(s64, int64_t)

__attribute__((noinline)) void fp_u64(uint64_t* restrict o, const uint64_t* a, const uint64_t* b, int n)
{ for (int i = 0; i < n; i += 8) { __m512i r; _mm512_storeu_si512(o + i, div_u64(_mm512_loadu_si512(a + i), _mm512_loadu_si512(b + i), &r)); } }
__attribute__((noinline)) void fp_s64(int64_t* restrict o, const int64_t* a, const int64_t* b, int n)
{ for (int i = 0; i < n; i += 8) { __m512i r; _mm512_storeu_si512(o + i, div_s64(_mm512_loadu_si512(a + i), _mm512_loadu_si512(b + i), &r)); } }
__attribute__((noinline)) void fp_u32(uint32_t* restrict o, const uint32_t* a, const uint32_t* b, int n)
{ for (int i = 0; i < n; i += 16) _mm512_storeu_si512(o + i, div_u32(_mm512_loadu_si512(a + i), _mm512_loadu_si512(b + i))); }
__attribute__((noinline)) void fp_s32(int32_t* restrict o, const int32_t* a, const int32_t* b, int n)
{ for (int i = 0; i < n; i += 16) _mm512_storeu_si512(o + i, div_s32(_mm512_loadu_si512(a + i), _mm512_loadu_si512(b + i))); }
__attribute__((noinline)) void fp_u16(uint16_t* restrict o, const uint16_t* a, const uint16_t* b, int n)
{ for (int i = 0; i < n; i += 32) _mm512_storeu_si512(o + i, div_u16(_mm512_loadu_si512(a + i), _mm512_loadu_si512(b + i))); }
__attribute__((noinline)) void fp_s16(int16_t* restrict o, const int16_t* a, const int16_t* b, int n)
{ for (int i = 0; i < n; i += 32) _mm512_storeu_si512(o + i, div_s16(_mm512_loadu_si512(a + i), _mm512_loadu_si512(b + i))); }
