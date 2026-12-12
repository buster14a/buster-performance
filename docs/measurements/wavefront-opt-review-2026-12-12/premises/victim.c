#include <immintrin.h>
#include <stdint.h>
// The issue's "branchless 16-lane victim eviction in 3 instructions":
// _mm512_mask_reduce_max_epu32 + _mm512_mask_cmpeq_epu32_mask + _tzcnt_u32.
unsigned victim(__m512i next_use, __mmask16 candidates)
{
    const uint32_t furthest = _mm512_mask_reduce_max_epu32(candidates, next_use);
    const __mmask16 at = _mm512_mask_cmpeq_epu32_mask(candidates, next_use, _mm512_set1_epi32((int)furthest));
    return _tzcnt_u32(at);
}
