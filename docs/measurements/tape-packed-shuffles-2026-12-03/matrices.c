#include <xmmintrin.h>

void transpose_batch(__m128 *dst, const __m128 *src, unsigned int count)
{
    for (unsigned int i = 0; i < count; ++i)
    {
        __m128 a = src[4 * i];
        __m128 b = src[4 * i + 1];
        __m128 c = src[4 * i + 2];
        __m128 d = src[4 * i + 3];
        _MM_TRANSPOSE4_PS(a, b, c, d);
        dst[4 * i] = a;
        dst[4 * i + 1] = b;
        dst[4 * i + 2] = c;
        dst[4 * i + 3] = d;
    }
}
