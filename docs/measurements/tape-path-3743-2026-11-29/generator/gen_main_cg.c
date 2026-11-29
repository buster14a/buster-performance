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
#include "gen_main.c"
