// forward.c: the latency of a store of 8 values followed by a load from it, in a chain where each store's values depend
// on the last load: a whole store against a masked one (as a batch's stores of its lists and columns are), read back as
// one 32-bit value at lane 0 or lane 5, or as the same vector under the same mask.
#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

static uint64_t now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

__attribute__((noinline)) static uint64_t run(uint32_t* buffer, uint32_t rounds, int store, int load, uint32_t count)
{
    uint64_t value = 1;
    __mmask8 mask = (__mmask8)_bzhi_u32(0xff, count);
    __asm__("" : "+k"(mask));
    for (uint32_t i = 0; i < rounds; i += 1)
    {
        const __m512i lanes = _mm512_set1_epi64((long long)value);
        if (store == 0)
        {
            _mm256_storeu_si256((__m256i*)buffer, _mm512_cvtepi64_epi32(lanes));
        }
        else if (store == 1)
        {
            _mm256_mask_storeu_epi32(buffer, mask, _mm512_cvtepi64_epi32(lanes));
        }
        else if (store == 2)
        {
            _mm512_storeu_si512(buffer, lanes);
        }
        else
        {
            _mm512_mask_storeu_epi64(buffer, mask, lanes);
        }
        __asm__("" : : "r"(buffer) : "memory");
        if (load == 0)
        {
            value += buffer[0];
        }
        else if (load == 1)
        {
            value += buffer[5];
        }
        else if (load == 2)
        {
            value += (uint32_t)_mm256_extract_epi32(_mm256_maskz_loadu_epi32(mask, buffer), 0);
        }
        else if (load == 3)
        {
            value += (uint32_t)_mm256_extract_epi32(_mm256_loadu_si256((const __m256i*)buffer), 0);
        }
        else if (load == 4)
        {
            value += (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(_mm512_maskz_loadu_epi64(mask, buffer)));
        }
        else
        {
            value += (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(_mm512_loadu_si512(buffer)));
        }
    }
    return value;
}

int main(void)
{
    static uint32_t buffer[64] __attribute__((aligned(64)));
    const uint32_t rounds = 50000000;
    static const char* stores[] = { "whole 8x32 store", "masked 8x32 store", "whole 8x64 store", "masked 8x64 store" };
    static const char* loads[] = { "32-bit load of lane 0", "32-bit load of lane 5", "masked 8x32 load", "whole 8x32 load", "masked 8x64 load", "whole 8x64 load" };
    for (uint32_t count = 6; count <= 8; count += 2)
    {
        for (int store = 0; store < 4; store += 1)
        {
            for (int load = 0; load < 6; load += 1)
            {
                const bool fits = store < 2 ? load < 4 : true;
                if (fits)
                {
                    uint64_t best = ~0ull;
                    for (uint32_t t = 0; t < 3; t += 1)
                    {
                        const uint64_t start = now();
                        const uint64_t sum = run(buffer, rounds + (uint32_t)(start & 1), store, load, count);
                        const uint64_t elapsed = now() - start;
                        best = elapsed < best ? elapsed : best;
                        if (sum == 7) { printf("!\n"); }
                    }
                    printf("mask of %u: %-18s then %-22s %5.2f ns\n", count, stores[store], loads[load], (double)best / rounds);
                }
            }
        }
    }
    return 0;
}
