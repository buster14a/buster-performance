// Store-to-load latency on this machine for the shapes the object reader and the bind join use: each iteration stores
// a vector made from the last loaded value and loads part of it back, so an iteration's time is the store-to-load
// round trip. A forwarded load takes a few cycles; one that waits for the store to reach the cache, several times that.
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define BARRIER() __asm__ volatile("" ::: "memory")
#define RUNS 100000000ull

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
}

static uint8_t buffer[256] __attribute__((aligned(64)));

#define CASE(name, STORE, LOAD) \
    static __attribute__((noinline)) uint64_t name(uint64_t n) \
    { \
        uint64_t x = 1; \
        for (uint64_t i = 0; i < n; i += 1) \
        { \
            STORE; \
            BARRIER(); \
            LOAD; \
            BARRIER(); \
        } \
        return x; \
    }

// vpmovqd to memory, masked with every lane, then a 4-byte load of lane 0 / lane 5
CASE(movqd_masked_all_l0, _mm256_mask_storeu_epi32(buffer, (__mmask8)(0xff + (x & 0)), _mm512_cvtepi64_epi32(_mm512_set1_epi64((long long)x))), { uint32_t v; memcpy(&v, buffer, 4); x = v + 1; })
CASE(movqd_masked_all_l5, _mm256_mask_storeu_epi32(buffer, (__mmask8)(0xff + (x & 0)), _mm512_cvtepi64_epi32(_mm512_set1_epi64((long long)x))), { uint32_t v; memcpy(&v, buffer + 20, 4); x = v + 1; })
CASE(movqd_masked_5of8_l0, _mm256_mask_storeu_epi32(buffer, (__mmask8)(0x1f + (x & 0)), _mm512_cvtepi64_epi32(_mm512_set1_epi64((long long)x))), { uint32_t v; memcpy(&v, buffer, 4); x = v + 1; })
CASE(movqd_masked_5of8_l4, _mm256_mask_storeu_epi32(buffer, (__mmask8)(0x1f + (x & 0)), _mm512_cvtepi64_epi32(_mm512_set1_epi64((long long)x))), { uint32_t v; memcpy(&v, buffer + 16, 4); x = v + 1; })
CASE(movqd_plain_l0, _mm256_storeu_si256((__m256i*)buffer, _mm512_cvtepi64_epi32(_mm512_set1_epi64((long long)x))), { uint32_t v; memcpy(&v, buffer, 4); x = v + 1; })
CASE(movqd_plain_l5, _mm256_storeu_si256((__m256i*)buffer, _mm512_cvtepi64_epi32(_mm512_set1_epi64((long long)x))), { uint32_t v; memcpy(&v, buffer + 20, 4); x = v + 1; })
CASE(zmm32_masked_all_l0, _mm512_mask_storeu_epi32(buffer, (__mmask16)(0xffff + (x & 0)), _mm512_set1_epi32((int)x)), { uint32_t v; memcpy(&v, buffer, 4); x = v + 1; })
CASE(zmm32_masked_all_l9, _mm512_mask_storeu_epi32(buffer, (__mmask16)(0xffff + (x & 0)), _mm512_set1_epi32((int)x)), { uint32_t v; memcpy(&v, buffer + 36, 4); x = v + 1; })
CASE(zmm32_plain_l0, _mm512_storeu_si512(buffer, _mm512_set1_epi32((int)x)), { uint32_t v; memcpy(&v, buffer, 4); x = v + 1; })
CASE(zmm32_plain_l9, _mm512_storeu_si512(buffer, _mm512_set1_epi32((int)x)), { uint32_t v; memcpy(&v, buffer + 36, 4); x = v + 1; })
CASE(zmm64_masked_all_q0, _mm512_mask_storeu_epi64(buffer, (__mmask8)(0xff + (x & 0)), _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer, 8); x = v + 1; })
CASE(zmm64_plain_q3, _mm512_storeu_si512(buffer, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 24, 8); x = v + 1; })
// the same masked store read back by the same masked load, and by a masked load of another width
CASE(zmm32_masked_same_load, _mm512_mask_storeu_epi32(buffer, (__mmask16)(0x1fff + (x & 0)), _mm512_set1_epi32((int)x)), { x = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_maskz_loadu_epi32((__mmask16)0x1fff, buffer))) + 1; })
CASE(zmm32_plain_same_load, _mm512_storeu_si512(buffer, _mm512_set1_epi32((int)x)), { x = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_loadu_si512(buffer))) + 1; })
CASE(zmm32_plain_then_ymm_load, _mm512_storeu_si512(buffer, _mm512_set1_epi32((int)x)), { x = (uint32_t)_mm_cvtsi128_si32(_mm256_castsi256_si128(_mm256_loadu_si256((const __m256i*)(buffer + 16)))) + 1; })
// eight scalar stores read by one vector load; bytes stored 16 at a time read 64 at a time
CASE(scalar8_then_ymm, { for (int k = 0; k < 8; k += 1) { uint32_t v = (uint32_t)x; memcpy(buffer + 4 * k, &v, 4); BARRIER(); } }, { x = (uint32_t)_mm_cvtsi128_si32(_mm256_castsi256_si128(_mm256_loadu_si256((const __m256i*)buffer))) + 1; })
CASE(xmm8_masked_x4_then_zmm, { for (int k = 0; k < 4; k += 1) { _mm_mask_storeu_epi8(buffer + 16 * k, (__mmask16)(0xffff + (x & 0)), _mm_set1_epi8((char)x)); BARRIER(); } }, { x = (uint8_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_maskz_loadu_epi8(~0ull, buffer))) + 1; })
CASE(scalar_4byte, { uint32_t v = (uint32_t)x; memcpy(buffer, &v, 4); }, { uint32_t v; memcpy(&v, buffer, 4); x = v + 1; })
// a gather of dwords out of a just-stored vector
CASE(zmm32_plain_then_gather, _mm512_storeu_si512(buffer, _mm512_set1_epi32((int)x)), { x = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_i32gather_epi32(_mm512_set_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15), buffer, 4))) + 1; })
CASE(zmm32_masked_then_gather, _mm512_mask_storeu_epi32(buffer, (__mmask16)(0xffff + (x & 0)), _mm512_set1_epi32((int)x)), { x = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(_mm512_i32gather_epi32(_mm512_set_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15), buffer, 4))) + 1; })

typedef uint64_t (*Case)(uint64_t);

static void run(const char* name, Case function)
{
    function(RUNS / 16);
    double best = 1e30;
    for (int r = 0; r < 5; r += 1)
    {
        const double start = now();
        const uint64_t x = function(RUNS / 4);
        const double t = (now() - start) / (double)(RUNS / 4);
        best = t < best ? t : best;
        if (x == 0)
        {
            printf("?");
        }
    }
    printf("%-28s %6.2f ns a round trip\n", name, best);
}

int main(void)
{
#define RUN(name) run(#name, name)
    RUN(scalar_4byte);
    RUN(movqd_masked_all_l0);
    RUN(movqd_masked_all_l5);
    RUN(movqd_masked_5of8_l0);
    RUN(movqd_masked_5of8_l4);
    RUN(movqd_plain_l0);
    RUN(movqd_plain_l5);
    RUN(zmm32_masked_all_l0);
    RUN(zmm32_masked_all_l9);
    RUN(zmm32_plain_l0);
    RUN(zmm32_plain_l9);
    RUN(zmm64_masked_all_q0);
    RUN(zmm64_plain_q3);
    RUN(zmm32_masked_same_load);
    RUN(zmm32_plain_same_load);
    RUN(zmm32_plain_then_ymm_load);
    RUN(scalar8_then_ymm);
    RUN(xmm8_masked_x4_then_zmm);
    RUN(zmm32_plain_then_gather);
    RUN(zmm32_masked_then_gather);
    return 0;
}
