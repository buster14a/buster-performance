#include <immintrin.h>
#include <stdio.h>

__attribute__((noinline)) __m512i f(const __m512i* p, __mmask64 m)
{
    __m512i bytes = _mm512_maskz_loadu_epi8(m, p);                  // only the bytes that m chooses
    return _mm512_mask_add_epi32(*p, (__mmask16)m, *p, bytes);      // in the lanes of 32 bits that m's low 16 bits choose
}

int main(void)
{
    __m512i v = _mm512_set1_epi32(0x01010101);
    unsigned r[16];
    _mm512_storeu_si512(r, f(&v, 1)); // byte 0 alone, so lane 0 is 0x01010101 + 0x00000001
    printf("%#x\n", r[0]);
    return 0;
}
