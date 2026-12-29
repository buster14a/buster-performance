// Linux x86-64 SSE2, one public call per translation.
#include <emmintrin.h>

union Lanes
{
    int i[4];
    __m128i v;
};

int main(void)
{
    volatile union Lanes a = { { 8, 7, 12, 9 } };
    volatile union Lanes b = { { 4, -4, 21, 1 } };
    union Lanes out;
#if BUSTER_CASE == 1
    out.v = _mm_add_epi32(a.v, b.v);
    return out.i[0] != 12 || out.i[1] != 3 || out.i[2] != 33 || out.i[3] != 10;
#elif BUSTER_CASE == 2
    out.v = _mm_sub_epi32(a.v, b.v);
    return out.i[0] != 4 || out.i[1] != 11 || out.i[2] != -9 || out.i[3] != 8;
#elif BUSTER_CASE == 3
    out.v = _mm_and_si128(a.v, b.v);
    return out.i[0] != 0 || out.i[1] != 4 || out.i[2] != 4 || out.i[3] != 1;
#elif BUSTER_CASE == 4
    out.v = _mm_or_si128(a.v, b.v);
    return out.i[0] != 12 || out.i[1] != -1 || out.i[2] != 29 || out.i[3] != 9;
#elif BUSTER_CASE == 5
    out.v = _mm_xor_si128(a.v, b.v);
    return out.i[0] != 12 || out.i[1] != -5 || out.i[2] != 25 || out.i[3] != 8;
#elif BUSTER_CASE == 6
    out.v = _mm_andnot_si128(a.v, b.v);
    return out.i[0] != 4 || out.i[1] != -8 || out.i[2] != 17 || out.i[3] != 0;
#elif BUSTER_CASE == 7
    out.v = _mm_cmpeq_epi32(a.v, b.v);
    return out.i[0] != 0 || out.i[1] != 0 || out.i[2] != 0 || out.i[3] != 0;
#elif BUSTER_CASE == 8
    out.v = _mm_cmpgt_epi32(a.v, b.v);
    return out.i[0] != -1 || out.i[1] != -1 || out.i[2] != 0 || out.i[3] != -1;
#elif BUSTER_CASE == 9
    out.v = _mm_cmplt_epi32(a.v, b.v);
    return out.i[0] != 0 || out.i[1] != 0 || out.i[2] != -1 || out.i[3] != 0;
#elif BUSTER_CASE == 10
    out.v = _mm_shuffle_epi32(a.v, 0x1b);
    return out.i[0] != 9 || out.i[1] != 12 || out.i[2] != 7 || out.i[3] != 8;
#elif BUSTER_CASE == 11
    out.v = _mm_unpacklo_epi32(a.v, b.v);
    return out.i[0] != 8 || out.i[1] != 4 || out.i[2] != 7 || out.i[3] != -4;
#elif BUSTER_CASE == 12
    out.v = _mm_unpackhi_epi32(a.v, b.v);
    return out.i[0] != 12 || out.i[1] != 21 || out.i[2] != 9 || out.i[3] != 1;
#elif BUSTER_CASE == 13
    out.v = _mm_slli_epi32(a.v, 2);
    return out.i[0] != 32 || out.i[1] != 28 || out.i[2] != 48 || out.i[3] != 36;
#elif BUSTER_CASE == 14
    out.v = _mm_srai_epi32(b.v, 1);
    return out.i[0] != 2 || out.i[1] != -2 || out.i[2] != 10 || out.i[3] != 0;
#elif BUSTER_CASE == 15
    out.v = _mm_srli_epi32(b.v, 1);
    return out.i[0] != 2 || out.i[1] != 2147483646 || out.i[2] != 10 || out.i[3] != 0;
#elif BUSTER_CASE == 16
    out.v = _mm_set_epi32(a.i[0], a.i[1], a.i[2], a.i[3]);
    return out.i[0] != 9 || out.i[1] != 12 || out.i[2] != 7 || out.i[3] != 8;
#elif BUSTER_CASE == 17
    out.v = _mm_setr_epi32(a.i[0], a.i[1], a.i[2], a.i[3]);
    return out.i[0] != 8 || out.i[1] != 7 || out.i[2] != 12 || out.i[3] != 9;
#elif BUSTER_CASE == 18
    out.v = _mm_set1_epi32(b.i[2]);
    return out.i[0] != 21 || out.i[1] != 21 || out.i[2] != 21 || out.i[3] != 21;
#elif BUSTER_CASE == 19
    out.v = _mm_setzero_si128();
    return out.i[0] != 0 || out.i[1] != 0 || out.i[2] != 0 || out.i[3] != 0;
#elif BUSTER_CASE == 20
    out.v = _mm_cvtsi32_si128(b.i[1]);
    return out.i[0] != -4 || out.i[1] != 0 || out.i[2] != 0 || out.i[3] != 0;
#elif BUSTER_CASE == 21
    _Alignas(16) int copy[6] = { 41, 8, 7, 12, 9, 42 };
    out.v = _mm_loadu_si128((const __m128i_u *)(const void *)&copy[1]);
    return out.i[0] != 8 || out.i[1] != 7 || out.i[2] != 12 || out.i[3] != 9;
#elif BUSTER_CASE == 22
    union Lanes local = { { 8, 7, 12, 9 } };
    out.v = _mm_load_si128(&local.v);
    return out.i[0] != 8 || out.i[1] != 7 || out.i[2] != 12 || out.i[3] != 9;
#elif BUSTER_CASE == 23
    _Alignas(16) int copy[6] = { 41, 0, 0, 0, 0, 42 };
    _mm_storeu_si128((__m128i_u *)(void *)&copy[1], a.v);
    return copy[1] != 8 || copy[2] != 7 || copy[3] != 12 || copy[4] != 9 || copy[0] != 41 || copy[5] != 42;
#elif BUSTER_CASE == 24
    _mm_store_si128(&out.v, a.v);
    return out.i[0] != 8 || out.i[1] != 7 || out.i[2] != 12 || out.i[3] != 9;
#else
#error "select a case"
#endif
}
