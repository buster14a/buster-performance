#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <xmmintrin.h>

typedef unsigned int Words __attribute__((vector_size(16),aligned(1)));
void transpose_batch(__m128 *dst, const __m128 *src, unsigned int count);
void swizzle_batch(Words *dst, const Words *src, unsigned int count);
void copy_batch(Words *dst, const Words *src, unsigned int count);

#define MATRIX_COUNT 1024u
#define ROUNDS 513u
_Alignas(64) static unsigned char first[MATRIX_COUNT * 64u];
_Alignas(64) static unsigned char second[sizeof(first)];

static uint32_t input_word(unsigned int index)
{
    uint32_t x = index * UINT32_C(0x9e3779b9) + UINT32_C(0x7f807755);
    return x ^ (x >> 13);
}

int main(void)
{
    for (unsigned int i = 0; i < sizeof(first) / 4u; i += 1)
    {
        uint32_t word = input_word(i);
        memcpy(first + 4u * i, &word, sizeof(word));
    }
    unsigned char *src = first;
    unsigned char *dst = second;
    for (unsigned int round = 0; round < ROUNDS; round += 1)
    {
#if WORK == 0
        transpose_batch((__m128 *)(void *)dst, (const __m128 *)(const void *)src, MATRIX_COUNT);
#elif WORK == 1
        swizzle_batch((Words *)(void *)dst, (const Words *)(const void *)src, MATRIX_COUNT * 4u);
#else
        copy_batch((Words *)(void *)dst, (const Words *)(const void *)src, MATRIX_COUNT * 4u);
#endif
        unsigned char *exchange = dst; dst = src; src = exchange;
    }
    uint64_t digest = UINT64_C(1469598103934665603);
    for (unsigned int i = 0; i < sizeof(first) / 4u; i += 1)
    {
#if WORK == 0
        unsigned int original = (i & ~15u) | ((i & 3u) << 2) | ((i >> 2) & 3u);
#elif WORK == 1
        unsigned int lane = i & 3u;
        unsigned int original = (i & ~3u) | ((lane & 1u) != 0 ? lane : lane ^ 2u);
#else
        unsigned int original = i;
#endif
        uint32_t word;
        memcpy(&word, src + 4u * i, sizeof(word));
        if (word != input_word(original)) return 1;
        digest = (digest ^ word) * UINT64_C(1099511628211);
    }
    printf("%016" PRIx64 "\n", digest);
    return 0;
}
