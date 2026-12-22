// Four loops of <immintrin.h>'s functions: argv[1] picks one, argv[2] says how often.
#include <immintrin.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned char text[16384 + 64] __attribute__((aligned(64)));
static unsigned char table[128] __attribute__((aligned(64)));
static const unsigned K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};
static long count16(int c) // equal bytes, 16 at a time
{
    long n = 0;
    const __m128i want = _mm_set1_epi8((char)c);
    for (int i = 0; i < 16384; i += 16)
    {
        n += __builtin_popcount((unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(_mm_loadu_si128((const __m128i*)(text + i)), want)));
    }
    return n;
}
__attribute__((target("avx512bw"))) static long count64(int c) // and 64
{
    long n = 0;
    const __m512i want = _mm512_set1_epi8((char)c);
    for (int i = 0; i < 16384; i += 64)
    {
        n += __builtin_popcountll(_mm512_cmpeq_epu8_mask(_mm512_loadu_si512(text + i), want));
    }
    return n;
}
__attribute__((target("avx512bw,avx512vbmi"))) static long classes(void) // each byte's class in a table of 128
{
    long n = 0;
    const __m512i lo = _mm512_loadu_si512(table), hi = _mm512_loadu_si512(table + 64);
    for (int i = 0; i < 16384; i += 64)
    {
        n += __builtin_popcountll(_mm512_cmpeq_epu8_mask(_mm512_permutex2var_epi8(lo, _mm512_loadu_si512(text + i), hi), _mm512_set1_epi8(3)));
    }
    return n;
}
__attribute__((target("sha,ssse3"))) static long sha(void) // SHA-256 of the text
{
    __m128i s0 = _mm_set_epi32(0x6a09e667, (int)0xbb67ae85, 0x510e527f, (int)0x9b05688c), s1 = _mm_set_epi32(0x3c6ef372, (int)0xa54ff53a, 0x1f83d9ab, 0x5be0cd19);
    const __m128i swap = _mm_set_epi64x(0x0c0d0e0f08090a0bLL, 0x0405060700010203LL);
    for (int b = 0; b < 16384; b += 64)
    {
        const __m128i a0 = s0, a1 = s1;
        __m128i w[4];
        for (int i = 0; i < 4; i++)
        {
            w[i] = _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)(text + b + 16 * i)), swap);
        }
        for (int r = 0; r < 16; r++)
        {
            const __m128i m = _mm_add_epi32(w[r & 3], _mm_loadu_si128((const __m128i*)(K + 4 * r)));
            s1 = _mm_sha256rnds2_epu32(s1, s0, m);
            s0 = _mm_sha256rnds2_epu32(s0, s1, _mm_shuffle_epi32(m, 0x0E));
            w[r & 3] = _mm_sha256msg2_epu32(_mm_add_epi32(_mm_sha256msg1_epu32(w[r & 3], w[(r + 1) & 3]), _mm_alignr_epi8(w[(r + 3) & 3], w[(r + 2) & 3], 4)), w[(r + 3) & 3]);
        }
        s0 = _mm_add_epi32(s0, a0);
        s1 = _mm_add_epi32(s1, a1);
    }
    return _mm_cvtsi128_si64(s0) ^ _mm_cvtsi128_si64(s1);
}
int main(int argc, char** argv)
{
    unsigned x = 1;
    long sum = 0;
    for (int i = 0; i < 16384; i++)
    {
        x = x * 1103515245 + 12345;
        text[i] = (unsigned char)(x >> 16);
    }
    for (int i = 0; i < 128; i++)
    {
        table[i] = (unsigned char)((i * 7) & 7);
    }
    const int k = argc > 1 ? atoi(argv[1]) : 0, n = argc > 2 ? atoi(argv[2]) : 1;
    for (int r = 0; r < n; r++)
    {
        sum = sum * 3 + (k == 0 ? count16(r & 255) : k == 1 ? count64(r & 255) : k == 2 ? classes() : sha());
        text[r & 16383] ^= 1;
    }
    printf("%ld\n", sum);
    return 0;
}
