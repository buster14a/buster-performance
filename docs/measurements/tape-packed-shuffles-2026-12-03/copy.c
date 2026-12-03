#include <xmmintrin.h>
typedef unsigned int Words __attribute__((vector_size(16),aligned(1)));

void copy_batch(Words *dst, const Words *src, unsigned int count)
{
    for (unsigned int i = 0; i < count; i += 1)
    {
        dst[i] = src[i];
    }
}
