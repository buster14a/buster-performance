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
#define __m512i cg_m512i
#define __mmask64 unsigned long long
#define _mm512_loadu_si512(p) cg_loadu512((p))
#define _mm512_storeu_si512(p, v) cg_storeu512((p), (v))
#define _mm512_set1_epi8(x) cg_set1_8((x))
#define _mm512_permutex2var_epi8(a, i, b) cg_permutex2var((a), (i), (b))
#define _mm512_cmpeq_epi8_mask(a, b) cg_cmpeq_mask((a), (b))
#define _mm512_mask_add_epi8(s, k, a, b) cg_mask_add((s), (k), (a), (b))
#include "gen_main.c"
