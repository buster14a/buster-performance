#include <xmmintrin.h>
typedef unsigned int Words __attribute__((vector_size(16),aligned(1)));

void swizzle_batch(Words *dst, const Words *src, unsigned int count)
{
    for (unsigned int i = 0; i < count; i += 1)
    {
        dst[i] = __builtin_shufflevector(src[i], src[i], 2, 1, 0, 3);
    }
}
