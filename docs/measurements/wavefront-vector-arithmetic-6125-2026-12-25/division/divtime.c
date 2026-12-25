// Integer division of lanes through floating point: exact? Against C's operators.
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>
#include <linux/perf_event.h>

static inline __m512i join32(__m256i lo, __m256i hi) { return _mm512_inserti64x4(_mm512_castsi256_si512(lo), hi, 1); }

// 32 bits: two halves in double precision
static __m512i div_s32(__m512i a, __m512i b)
{
    __m512d al = _mm512_cvtepi32_pd(_mm512_castsi512_si256(a)), ah = _mm512_cvtepi32_pd(_mm512_extracti64x4_epi64(a, 1));
    __m512d bl = _mm512_cvtepi32_pd(_mm512_castsi512_si256(b)), bh = _mm512_cvtepi32_pd(_mm512_extracti64x4_epi64(b, 1));
    return join32(_mm512_cvttpd_epi32(_mm512_div_pd(al, bl)), _mm512_cvttpd_epi32(_mm512_div_pd(ah, bh)));
}
static __m512i div_u32(__m512i a, __m512i b)
{
    __m512d al = _mm512_cvtepu32_pd(_mm512_castsi512_si256(a)), ah = _mm512_cvtepu32_pd(_mm512_extracti64x4_epi64(a, 1));
    __m512d bl = _mm512_cvtepu32_pd(_mm512_castsi512_si256(b)), bh = _mm512_cvtepu32_pd(_mm512_extracti64x4_epi64(b, 1));
    return join32(_mm512_cvttpd_epu32(_mm512_div_pd(al, bl)), _mm512_cvttpd_epu32(_mm512_div_pd(ah, bh)));
}
// 16 bits: two halves in single precision
static __m512i div_s16(__m512i a, __m512i b)
{
    __m512 al = _mm512_cvtepi32_ps(_mm512_cvtepi16_epi32(_mm512_castsi512_si256(a))), ah = _mm512_cvtepi32_ps(_mm512_cvtepi16_epi32(_mm512_extracti64x4_epi64(a, 1)));
    __m512 bl = _mm512_cvtepi32_ps(_mm512_cvtepi16_epi32(_mm512_castsi512_si256(b))), bh = _mm512_cvtepi32_ps(_mm512_cvtepi16_epi32(_mm512_extracti64x4_epi64(b, 1)));
    return join32(_mm512_cvtepi32_epi16(_mm512_cvttps_epi32(_mm512_div_ps(al, bl))), _mm512_cvtepi32_epi16(_mm512_cvttps_epi32(_mm512_div_ps(ah, bh))));
}
static __m512i div_u16(__m512i a, __m512i b)
{
    __m512 al = _mm512_cvtepi32_ps(_mm512_cvtepu16_epi32(_mm512_castsi512_si256(a))), ah = _mm512_cvtepi32_ps(_mm512_cvtepu16_epi32(_mm512_extracti64x4_epi64(a, 1)));
    __m512 bl = _mm512_cvtepi32_ps(_mm512_cvtepu16_epi32(_mm512_castsi512_si256(b))), bh = _mm512_cvtepi32_ps(_mm512_cvtepu16_epi32(_mm512_extracti64x4_epi64(b, 1)));
    return join32(_mm512_cvtepi32_epi16(_mm512_cvttps_epi32(_mm512_div_ps(al, bl))), _mm512_cvtepi32_epi16(_mm512_cvttps_epi32(_mm512_div_ps(ah, bh))));
}
// 64 bits, unsigned: a quotient that is never too large, one more for what is left, then at most 1
static __m512i div_u64(__m512i a, __m512i b, __m512i* rem)
{
    const __m512d less = _mm512_set1_pd(1.0 - 0x1p-50);
    const __m512d db = _mm512_cvtepu64_pd(b);
    __m512i q0 = _mm512_cvttpd_epu64(_mm512_mul_pd(_mm512_div_pd(_mm512_cvtepu64_pd(a), db), less));
    __m512i r0 = _mm512_sub_epi64(a, _mm512_mullo_epi64(q0, b));
    __m512i q1 = _mm512_cvttpd_epu64(_mm512_mul_pd(_mm512_div_pd(_mm512_cvtepu64_pd(r0), db), less));
    __m512i r1 = _mm512_sub_epi64(r0, _mm512_mullo_epi64(q1, b));
    __mmask8 k = _mm512_cmp_epu64_mask(r1, b, _MM_CMPINT_NLT);
    __m512i q = _mm512_add_epi64(q0, q1);
    *rem = _mm512_mask_sub_epi64(r1, k, r1, b);
    return _mm512_mask_sub_epi64(q, k, q, _mm512_set1_epi64(-1));
}
// 64 bits, signed: by magnitudes
static __m512i div_s64(__m512i a, __m512i b, __m512i* rem)
{
    const __m512i zero = _mm512_setzero_si512();
    __m512i r;
    __m512i q = div_u64(_mm512_abs_epi64(a), _mm512_abs_epi64(b), &r);
    __mmask8 kq = _mm512_cmp_epi64_mask(_mm512_xor_si512(a, b), zero, _MM_CMPINT_LT);
    __mmask8 kr = _mm512_cmp_epi64_mask(a, zero, _MM_CMPINT_LT);
    *rem = _mm512_mask_sub_epi64(r, kr, zero, r);
    return _mm512_mask_sub_epi64(q, kq, zero, q);
}

static uint64_t st = 0x9E3779B97F4A7C15u;
static uint64_t rnd(void) { st ^= st << 13; st ^= st >> 7; st ^= st << 17; return st * 0x2545F4914F6CDD1Du; }
// values of every size, near powers of two, near multiples
static uint64_t pick(void)
{
    uint64_t r = rnd(), v = rnd() >> (r & 63);
    switch ((r >> 6) & 7)
    {
        case 0: v = (UINT64_C(1) << ((r >> 9) & 63)) + ((r >> 15) & 7) - 3; break;
        case 1: v = ~(rnd() >> (32 + ((r >> 9) & 31))); break;
        case 2: v = (r >> 9) & 15; break;
        default: break;
    }
    return v;
}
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

#define N 2048
static int counter(void)
{
    struct perf_event_attr at = { .type = PERF_TYPE_HARDWARE, .size = sizeof at, .config = PERF_COUNT_HW_CPU_CYCLES, .exclude_kernel = 1, .exclude_hv = 1 };
    return (int)syscall(SYS_perf_event_open, &at, 0, -1, -1, 0);
}
static uint64_t read_counter(int fd) { uint64_t v = 0; if (fd < 0) return __rdtsc(); if (read(fd, &v, sizeof v) != sizeof v) v = 0; return v; }
static int by_value(const void* a, const void* b) { const double x = *(const double*)a, y = *(const double*)b; return x < y ? -1 : x > y; }
static uint64_t a[N] __attribute__((aligned(64))), b[N] __attribute__((aligned(64))), o[N] __attribute__((aligned(64))), p[N] __attribute__((aligned(64)));
typedef void (*Kernel)(void*, const void*, const void*, int);
#define K(NAME) (Kernel)(void*)NAME
static const struct { const char* name; int bytes; Kernel k[3]; } rows[] = {
    { "u64", 8, { K(scalar_u64), K(lanes_u64), K(fp_u64) } }, { "s64", 8, { K(scalar_s64), K(lanes_s64), K(fp_s64) } },
    { "u32", 4, { K(scalar_u32), 0, K(fp_u32) } }, { "s32", 4, { K(scalar_s32), 0, K(fp_s32) } },
    { "u16", 2, { K(scalar_u16), 0, K(fp_u16) } }, { "s16", 2, { K(scalar_s16), 0, K(fp_s16) } },
};
int main(void)
{
    const int fd = counter();
    if (fd < 0) printf("no counter: time stamps\n");
    printf("type\tvalues\tscalar loop\teach lane\tthrough floating point\tcycles an element, median of 31 runs over %d bytes\n", 8 * N);
    int bad = 0;
    for (int small = 0; small < 2; small++)
        for (unsigned r = 0; r < sizeof rows / sizeof rows[0]; r++)
        {
            const int n = 8 * N / rows[r].bytes, bits = 8 * rows[r].bytes;
            unsigned char* pa = (unsigned char*)a; unsigned char* pb = (unsigned char*)b;
            for (int i = 0; i < n; i++)
            {
                uint64_t x = rnd() >> (64 - bits), y = rnd() >> (64 - bits + (rnd() % (unsigned)bits));
                if (small) { x = rnd() % 1000; y = 1 + rnd() % 100; if (bits == 8) x &= 127; }
                if (y == 0) y = 1;
                if (rows[r].name[0] == 's' && y == (UINT64_MAX >> (64 - bits))) y = 3;
                memcpy(pa + i * rows[r].bytes, &x, (size_t)rows[r].bytes); memcpy(pb + i * rows[r].bytes, &y, (size_t)rows[r].bytes);
            }
            printf("%s\t%s", rows[r].name, small ? "below 1000 by 1 to 100" : "all sizes");
            for (int k = 0; k < 3; k++)
            {
                double t[31];
                if (!rows[r].k[k]) { printf("\t"); continue; }
                for (int j = 0; j < 31; j++)
                {
                    const uint64_t c0 = read_counter(fd);
                    for (int m = 0; m < 20; m++) rows[r].k[k](o, a, b, n);
                    t[j] = (double)(read_counter(fd) - c0) / (20.0 * n);
                }
                qsort(t, 31, sizeof t[0], by_value);
                if (k == 0) memcpy(p, o, sizeof p); else bad += memcmp(p, o, sizeof p) != 0;
                printf("\t%.2f", t[15]);
            }
            printf("\n");
        }
    printf("%d results differ from the scalar loop's\n", bad);
    return bad;
}
