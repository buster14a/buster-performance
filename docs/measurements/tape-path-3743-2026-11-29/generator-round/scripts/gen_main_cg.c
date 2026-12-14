// gen_main_cg.c: the harness for valgrind (which has no AVX-512): the base's two masked intrinsics by SSE2.
#include <immintrin.h>
#include <string.h>
static inline __m128i cg_maskz_loadu_epi8(unsigned k, const void* p)
{
    unsigned char bytes[16];
    memcpy(bytes, p, 16);
    for (int i = 0; i < 16; i += 1) { if (((k >> i) & 1u) == 0) { bytes[i] = 0; } }
    return _mm_loadu_si128((const __m128i*)bytes);
}
static inline unsigned cg_cmpneq_epi8_mask(__m128i a, __m128i b)
{
    return (unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(a, b)) ^ 0xffffu;
}
#define _mm_maskz_loadu_epi8(k, p) cg_maskz_loadu_epi8((k), (p))
#undef _mm_cmpneq_epi8_mask
#define _mm_cmpneq_epi8_mask(a, b) cg_cmpneq_epi8_mask((a), (b))
#define __mmask16 unsigned
static inline void cg_mask_storeu_epi8(void* p, unsigned k, __m128i a)
{
    unsigned char x[16]; memcpy(x, &a, 16);
    for (int i = 0; i < 16; i += 1) { if (((k >> i) & 1u) != 0) { ((unsigned char*)p)[i] = x[i]; } }
}
#define _mm_mask_storeu_epi8(p, k, a) cg_mask_storeu_epi8((p), (k), (a))
static inline unsigned cg_cmpeq_epi8_mask(__m128i a, __m128i b) { return (unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(a, b)); }
#define _mm_cmpeq_epi8_mask(a, b) cg_cmpeq_epi8_mask((a), (b))
static inline unsigned cg_cmplt_epu8_mask(__m128i a, __m128i b)
{
    unsigned char x[16], y[16]; unsigned k = 0;
    memcpy(x, &a, 16); memcpy(y, &b, 16);
    for (int i = 0; i < 16; i += 1) { k |= (unsigned)(x[i] < y[i]) << i; }
    return k;
}
static inline __m128i cg_maskz_mov_epi8(unsigned k, __m128i a)
{
    unsigned char x[16];
    memcpy(x, &a, 16);
    for (int i = 0; i < 16; i += 1) { if (((k >> i) & 1u) == 0) { x[i] = 0; } }
    return _mm_loadu_si128((const __m128i*)x);
}
#define _mm_cmplt_epu8_mask(a, b) cg_cmplt_epu8_mask((a), (b))
#define _mm_maskz_mov_epi8(k, a) cg_maskz_mov_epi8((k), (a))
// The pairs' vectors (tape_cc_pairs_of) by bytes: its count here is not the path's, and ginstr.sh takes it out.
typedef struct { unsigned char b[64]; } cg_m512i;
static inline cg_m512i cg_loadu512(const void* p) { cg_m512i r; memcpy(r.b, p, 64); return r; }
static inline void cg_storeu512(void* p, cg_m512i v) { memcpy(p, v.b, 64); }
static inline cg_m512i cg_set1_8(int x) { cg_m512i r; memset(r.b, x, 64); return r; }
static inline cg_m512i cg_permutex2var(cg_m512i a, cg_m512i idx, cg_m512i b)
{
    cg_m512i r;
    for (int i = 0; i < 64; i += 1) { const unsigned sel = idx.b[i] & 127u; r.b[i] = sel < 64u ? a.b[sel] : b.b[sel - 64u]; }
    return r;
}
static inline unsigned long long cg_cmpeq_mask(cg_m512i a, cg_m512i b)
{
    unsigned long long k = 0;
    for (int i = 0; i < 64; i += 1) { k |= (unsigned long long)(a.b[i] == b.b[i]) << i; }
    return k;
}
static inline cg_m512i cg_mask_add(cg_m512i src, unsigned long long k, cg_m512i a, cg_m512i b)
{
    cg_m512i r;
    for (int i = 0; i < 64; i += 1) { r.b[i] = ((k >> i) & 1u) != 0 ? (unsigned char)(a.b[i] + b.b[i]) : src.b[i]; }
    return r;
}
static inline cg_m512i cg_set1_32(int x) { cg_m512i r; for (int i = 0; i < 16; i += 1) { memcpy(r.b + 4 * i, &x, 4); } return r; }
static inline cg_m512i cg_setr_32(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15)
{
    const int v[16] = { a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15 };
    cg_m512i r; memcpy(r.b, v, 64); return r;
}
static inline cg_m512i cg_add_32(cg_m512i a, cg_m512i b)
{
    unsigned x[16], y[16]; memcpy(x, a.b, 64); memcpy(y, b.b, 64);
    for (int i = 0; i < 16; i += 1) { x[i] += y[i]; }
    cg_m512i r; memcpy(r.b, x, 64); return r;
}
static inline cg_m512i cg_maskz_compress_32(unsigned k, cg_m512i a)
{
    unsigned x[16], y[16] = { 0 }; int n = 0; memcpy(x, a.b, 64);
    for (int i = 0; i < 16; i += 1) { if (((k >> i) & 1u) != 0) { y[n++] = x[i]; } }
    cg_m512i r; memcpy(r.b, y, 64); return r;
}
static inline cg_m512i cg_sub_8(cg_m512i a, cg_m512i b) { cg_m512i r; for (int i = 0; i < 64; i += 1) { r.b[i] = (unsigned char)(a.b[i] - b.b[i]); } return r; }
static inline unsigned long long cg_cmplt_epu8_mask512(cg_m512i a, cg_m512i b)
{
    unsigned long long k = 0;
    for (int i = 0; i < 64; i += 1) { k |= (unsigned long long)(a.b[i] < b.b[i]) << i; }
    return k;
}
static inline cg_m512i cg_zext128(__m128i a) { cg_m512i r; memset(r.b, 0, 64); memcpy(r.b, &a, 16); return r; }
static inline __m128i cg_cast128(cg_m512i a) { __m128i r; memcpy(&r, a.b, 16); return r; }
static inline unsigned cg_test_epi64_mask(cg_m512i a, cg_m512i b)
{
    unsigned long long x[8], y[8]; unsigned k = 0; memcpy(x, a.b, 64); memcpy(y, b.b, 64);
    for (int i = 0; i < 8; i += 1) { k |= (unsigned)((x[i] & y[i]) != 0) << i; }
    return k;
}
static inline cg_m512i cg_maskz_compress_64(unsigned k, cg_m512i a)
{
    unsigned long long x[8], y[8] = { 0 }; int n = 0; memcpy(x, a.b, 64);
    for (int i = 0; i < 8; i += 1) { if (((k >> i) & 1u) != 0) { y[n++] = x[i]; } }
    cg_m512i r; memcpy(r.b, y, 64); return r;
}
#define __m512i cg_m512i
#define _mm512_test_epi64_mask(a, b) cg_test_epi64_mask((a), (b))
#define _mm512_maskz_compress_epi64(k, a) cg_maskz_compress_64((k), (a))
#define __mmask8 unsigned
#define _mm512_set1_epi32(x) cg_set1_32((x))
#define _mm512_setr_epi32(...) cg_setr_32(__VA_ARGS__)
#define _mm512_add_epi32(a, b) cg_add_32((a), (b))
#define _mm512_maskz_compress_epi32(k, a) cg_maskz_compress_32((k), (a))
#define _mm512_sub_epi8(a, b) cg_sub_8((a), (b))
#define _mm512_cmplt_epu8_mask(a, b) cg_cmplt_epu8_mask512((a), (b))
#define _mm512_zextsi128_si512(a) cg_zext128((a))
#define _mm512_castsi512_si128(a) cg_cast128((a))
#define __mmask64 unsigned long long
#define _mm512_loadu_si512(p) cg_loadu512((p))
#define _mm512_storeu_si512(p, v) cg_storeu512((p), (v))
#define _mm512_set1_epi8(x) cg_set1_8((x))
#define _mm512_permutex2var_epi8(a, i, b) cg_permutex2var((a), (i), (b))
#define _mm512_cmpeq_epi8_mask(a, b) cg_cmpeq_mask((a), (b))
#define _mm512_mask_add_epi8(s, k, a, b) cg_mask_add((s), (k), (a), (b))
#include "gen_main.c"
