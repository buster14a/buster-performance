// loops.c: four loops written with intrinsics, and the first two with operators. `loops NAME ROUNDS` runs one over 4 KiB.
#include <immintrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NOINLINE __attribute__((noinline))
#define AVX2 __attribute__((target("avx2"), noinline))
typedef __v16qi B;
typedef __v2di Q;
NOINLINE unsigned mix16(unsigned char* to, const unsigned char* a, const unsigned char* b, long n)
{
    const __m128i one = _mm_set1_epi8(1);
    for (long i = 0; i < n; i += 16)
    {
        const __m128i x = _mm_loadu_si128((const __m128i_u*)(a + i));
        const __m128i y = _mm_loadu_si128((const __m128i_u*)(b + i));
        _mm_storeu_si128((__m128i_u*)(to + i), _mm_add_epi8(_mm_xor_si128(x, y), one));
    }
    return to[5];
}
NOINLINE unsigned mix16_written(unsigned char* to, const unsigned char* a, const unsigned char* b, long n)
{
    const __m128i one = (__m128i)(B){ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    for (long i = 0; i < n; i += 16)
    {
        const __m128i x = *(const __m128i_u*)(a + i);
        const __m128i y = *(const __m128i_u*)(b + i);
        *(__m128i_u*)(to + i) = (__m128i)((B)((Q)x ^ (Q)y) + (B)one);
    }
    return to[5];
}
NOINLINE unsigned count16(unsigned char* to, const unsigned char* a, const unsigned char* b, long n)
{
    unsigned r = 0;
    (void)to;
    for (long i = 0; i < n; i += 16)
    {
        r += (unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(_mm_loadu_si128((const __m128i_u*)(a + i)), _mm_loadu_si128((const __m128i_u*)(b + i))));
    }
    return r;
}
NOINLINE unsigned count16_written(unsigned char* to, const unsigned char* a, const unsigned char* b, long n)
{
    unsigned r = 0;
    (void)to;
    for (long i = 0; i < n; i += 16)
    {
        r += (unsigned)__builtin_ia32_pmovmskb128((B)((B)*(const __m128i_u*)(a + i) == (B)*(const __m128i_u*)(b + i)));
    }
    return r;
}
AVX2 unsigned find32(unsigned char* to, const unsigned char* a, const unsigned char* b, long n)
{
    (void)to;
    for (long i = 0; i < n; i += 32)
    {
        const __m256i x = _mm256_loadu_si256((const __m256i_u*)(a + i));
        const __m256i y = _mm256_loadu_si256((const __m256i_u*)(b + i));
        if (_mm256_movemask_epi8(_mm256_cmpeq_epi8(x, y)) != -1) { return (unsigned)i; }
    }
    return 1;
}
AVX2 unsigned sum32(unsigned char* to, const unsigned char* a, const unsigned char* b, long n)
{
    __m256i s = _mm256_setzero_si256();
    unsigned v[8];
    (void)to;
    for (long i = 0; i < n; i += 32)
    {
        s = _mm256_add_epi32(s, _mm256_xor_si256(_mm256_loadu_si256((const __m256i_u*)(a + i)), _mm256_loadu_si256((const __m256i_u*)(b + i))));
    }
    _mm256_storeu_si256((__m256i_u*)v, s);
    return v[0] + v[3] + v[7];
}
static unsigned char a[4096], b[4096], to[4096];
int main(int argc, char** argv)
{
    static const struct { const char* name; unsigned (*run)(unsigned char*, const unsigned char*, const unsigned char*, long); } all[] = {
        { "mix16", mix16 }, { "mix16_written", mix16_written }, { "count16", count16 }, { "count16_written", count16_written }, { "find32", find32 }, { "sum32", sum32 },
    };
    const long rounds = argc > 2 ? atol(argv[2]) : 1;
    unsigned r = 0;
    memset(a, 3, sizeof(a));
    memcpy(b, a, sizeof(b));
    for (int k = 0; k < 6; k++)
    {
        for (long i = 0; i < rounds && (argc < 2 || strcmp(argv[1], all[k].name) == 0); i++) { a[i & 4095] ^= (unsigned char)(i >> 40); r = r * 3 + all[k].run(to, a, b, 4096); }
    }
    printf("%u\n", r);
    return 0;
}
