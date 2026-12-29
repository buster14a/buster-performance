/* C17. Linux ELF AMD64 SSE2, little-endian lanes. */
#if FORM == 2
#include <emmintrin.h>
#endif
#if BUSTER_CASE == 1
#define DIRECT __builtin_ia32_psllwi128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psllwi128)
#error builtin not reported
#endif
#define PUBLIC _mm_slli_epi16
#define WIDTH 16
#define DIRECTION 1
#define SCALAR 1
#elif BUSTER_CASE == 2
#define DIRECT __builtin_ia32_psrlwi128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psrlwi128)
#error builtin not reported
#endif
#define PUBLIC _mm_srli_epi16
#define WIDTH 16
#define DIRECTION 2
#define SCALAR 1
#elif BUSTER_CASE == 3
#define DIRECT __builtin_ia32_psrawi128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psrawi128)
#error builtin not reported
#endif
#define PUBLIC _mm_srai_epi16
#define WIDTH 16
#define DIRECTION 3
#define SCALAR 1
#elif BUSTER_CASE == 4
#define DIRECT __builtin_ia32_pslldi128
#if FORM == 4 && !__has_builtin(__builtin_ia32_pslldi128)
#error builtin not reported
#endif
#define PUBLIC _mm_slli_epi32
#define WIDTH 32
#define DIRECTION 1
#define SCALAR 1
#elif BUSTER_CASE == 5
#define DIRECT __builtin_ia32_psrldi128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psrldi128)
#error builtin not reported
#endif
#define PUBLIC _mm_srli_epi32
#define WIDTH 32
#define DIRECTION 2
#define SCALAR 1
#elif BUSTER_CASE == 6
#define DIRECT __builtin_ia32_psradi128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psradi128)
#error builtin not reported
#endif
#define PUBLIC _mm_srai_epi32
#define WIDTH 32
#define DIRECTION 3
#define SCALAR 1
#elif BUSTER_CASE == 7
#define DIRECT __builtin_ia32_psllqi128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psllqi128)
#error builtin not reported
#endif
#define PUBLIC _mm_slli_epi64
#define WIDTH 64
#define DIRECTION 1
#define SCALAR 1
#elif BUSTER_CASE == 8
#define DIRECT __builtin_ia32_psrlqi128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psrlqi128)
#error builtin not reported
#endif
#define PUBLIC _mm_srli_epi64
#define WIDTH 64
#define DIRECTION 2
#define SCALAR 1
#elif BUSTER_CASE == 9
#define DIRECT __builtin_ia32_psllw128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psllw128)
#error builtin not reported
#endif
#define PUBLIC _mm_sll_epi16
#define WIDTH 16
#define DIRECTION 1
#define SCALAR 0
#elif BUSTER_CASE == 10
#define DIRECT __builtin_ia32_psrlw128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psrlw128)
#error builtin not reported
#endif
#define PUBLIC _mm_srl_epi16
#define WIDTH 16
#define DIRECTION 2
#define SCALAR 0
#elif BUSTER_CASE == 11
#define DIRECT __builtin_ia32_psraw128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psraw128)
#error builtin not reported
#endif
#define PUBLIC _mm_sra_epi16
#define WIDTH 16
#define DIRECTION 3
#define SCALAR 0
#elif BUSTER_CASE == 12
#define DIRECT __builtin_ia32_pslld128
#if FORM == 4 && !__has_builtin(__builtin_ia32_pslld128)
#error builtin not reported
#endif
#define PUBLIC _mm_sll_epi32
#define WIDTH 32
#define DIRECTION 1
#define SCALAR 0
#elif BUSTER_CASE == 13
#define DIRECT __builtin_ia32_psrld128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psrld128)
#error builtin not reported
#endif
#define PUBLIC _mm_srl_epi32
#define WIDTH 32
#define DIRECTION 2
#define SCALAR 0
#elif BUSTER_CASE == 14
#define DIRECT __builtin_ia32_psrad128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psrad128)
#error builtin not reported
#endif
#define PUBLIC _mm_sra_epi32
#define WIDTH 32
#define DIRECTION 3
#define SCALAR 0
#elif BUSTER_CASE == 15
#define DIRECT __builtin_ia32_psllq128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psllq128)
#error builtin not reported
#endif
#define PUBLIC _mm_sll_epi64
#define WIDTH 64
#define DIRECTION 1
#define SCALAR 0
#elif BUSTER_CASE == 16
#define DIRECT __builtin_ia32_psrlq128
#if FORM == 4 && !__has_builtin(__builtin_ia32_psrlq128)
#error builtin not reported
#endif
#define PUBLIC _mm_srl_epi64
#define WIDTH 64
#define DIRECTION 2
#define SCALAR 0
#else
#error case
#endif

typedef unsigned long long U64;
#if WIDTH == 16
typedef short V __attribute__((vector_size(16)));
typedef unsigned short Lane;
#define ARG ((V){ -2, 1, -32768, 0, 0x7fff, 0x1122, -13, -1 })
#elif WIDTH == 32
typedef int V __attribute__((vector_size(16)));
typedef unsigned Lane;
#define ARG ((V){ -2, 1, -2147483647 - 1, 0x11223344 })
#else
typedef long long V __attribute__((vector_size(16)));
typedef unsigned long long Lane;
#define ARG ((V){ -2, 0x1122334455667788LL })
#endif

#if FORM == 4
int main(void) { return 0; }
#else

static int check(V actual, U64 n)
{
    V input = ARG;
    const U64 mask = 0xffffffffffffffffULL >> (64 - WIDTH);
    for (unsigned i = 0; i < 128 / WIDTH; ++i) {
        U64 x = (Lane)input[i];
        U64 want;
#if DIRECTION == 1
        want = n >= WIDTH ? 0 : (x << n) & mask;
#elif DIRECTION == 2
        want = n >= WIDTH ? 0 : x >> n;
#else
        U64 fill = (x >> (WIDTH - 1)) ? mask : 0;
        want = n >= WIDTH ? fill : (x >> n) | (fill ^ (fill >> n));
#endif
        if ((Lane)actual[i] != want) return 1;
    }
    return 0;
}
#if FORM == 3
#if SCALAR
static V stored = DIRECT(ARG, 7);
#else
static V stored = DIRECT(ARG, ((V){ 7 }));
#endif
int main(void) { return check(stored, 7); }
#else
static int reads;
static int counts;
static volatile U64 source_count;
static V source(void) { ++reads; return ARG; }
#if SCALAR
static int amount(void) { ++counts; return (int)source_count; }
#else
static V amount(void)
{
    U64 count[2] = { source_count, 0x8877665544332211ULL };
    V result;
    ++counts;
    __builtin_memcpy(&result, count, 16);
    return result;
}
#endif
int main(void)
{
    const U64 cases[] = { 0, 1, 7, 15, 16, 17, 31, 32, 33, 63, 64, 65, 255, 256, 257, 2147483647,
#if !SCALAR
        0x100000000ULL, 0x100000001ULL, 0xffffffffffffffffULL,
#endif
    };
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        source_count = cases[i];
#if FORM == 1
        V got = DIRECT(source(), amount());
#elif FORM == 2
#if SCALAR
        V got = (V)PUBLIC((__m128i)source(), amount());
#else
        V got = (V)PUBLIC((__m128i)source(), (__m128i)amount());
#endif
#else
#error form
#endif
        if (counts != (int)i + 1 || reads != (int)i + 1) return 50;
        if (check(got, cases[i])) return (int)i + 1;
    }
    return 0;
}
#endif
#endif
