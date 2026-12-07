// Store-to-load latency on this machine by where a store lies in its cache lines: each iteration stores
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

// A whole 64-byte store, within a cache line and across two, then an 8-byte load at an offset in it.
CASE(zmm_line_q0, _mm512_storeu_si512(buffer, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer, 8); x = v + 1; })
CASE(zmm_line_q1, _mm512_storeu_si512(buffer, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 8, 8); x = v + 1; })
CASE(zmm_line_q5, _mm512_storeu_si512(buffer, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 40, 8); x = v + 1; })
CASE(zmm_line_q7, _mm512_storeu_si512(buffer, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 56, 8); x = v + 1; })
CASE(zmm_cross8_q0, _mm512_storeu_si512(buffer + 8, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 8, 8); x = v + 1; })
CASE(zmm_cross8_q5, _mm512_storeu_si512(buffer + 8, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 48, 8); x = v + 1; })
CASE(zmm_cross8_q6, _mm512_storeu_si512(buffer + 8, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 56, 8); x = v + 1; })
CASE(zmm_cross8_q7, _mm512_storeu_si512(buffer + 8, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 64, 8); x = v + 1; })
CASE(zmm_cross40_q0, _mm512_storeu_si512(buffer + 40, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 40, 8); x = v + 1; })
CASE(zmm_cross40_q2, _mm512_storeu_si512(buffer + 40, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 56, 8); x = v + 1; })
CASE(zmm_cross40_q3, _mm512_storeu_si512(buffer + 40, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 64, 8); x = v + 1; })
CASE(zmm_cross40_q7, _mm512_storeu_si512(buffer + 40, _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 96, 8); x = v + 1; })
// A 32-byte store across two lines, and a 4-byte load on either side.
CASE(ymm_line_d5, _mm256_storeu_si256((__m256i*)buffer, _mm256_set1_epi32((int)x)), { uint32_t v; memcpy(&v, buffer + 20, 4); x = v + 1; })
CASE(ymm_cross_d1, _mm256_storeu_si256((__m256i*)(buffer + 44), _mm256_set1_epi32((int)x)), { uint32_t v; memcpy(&v, buffer + 48, 4); x = v + 1; })
CASE(ymm_cross_d6, _mm256_storeu_si256((__m256i*)(buffer + 44), _mm256_set1_epi32((int)x)), { uint32_t v; memcpy(&v, buffer + 68, 4); x = v + 1; })
// The same store read back by the same load, across two lines.
CASE(ymm_cross_same, _mm256_storeu_si256((__m256i*)(buffer + 44), _mm256_set1_epi32((int)x)), { x = (uint32_t)_mm_cvtsi128_si32(_mm256_castsi256_si128(_mm256_loadu_si256((const __m256i*)(buffer + 44)))) + 1; })
CASE(zmm_cross_same, _mm512_storeu_si512(buffer + 40, _mm512_set1_epi64((long long)x)), { x = (uint64_t)_mm_cvtsi128_si64(_mm512_castsi512_si128(_mm512_loadu_si512(buffer + 40))) + 1; })
// Scalar stores across a line.
CASE(scalar8_cross, { uint64_t v = x; memcpy(buffer + 60, &v, 8); }, { uint64_t v; memcpy(&v, buffer + 60, 8); x = v + 1; })
// A masked store of every lane across two lines.
CASE(zmm_masked_cross8_q5, _mm512_mask_storeu_epi64(buffer + 8, (__mmask8)(0xff + (x & 0)), _mm512_set1_epi64((long long)x)), { uint64_t v; memcpy(&v, buffer + 48, 8); x = v + 1; })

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
    RUN(zmm_line_q0);
    RUN(zmm_line_q1);
    RUN(zmm_line_q5);
    RUN(zmm_line_q7);
    RUN(zmm_cross8_q0);
    RUN(zmm_cross8_q5);
    RUN(zmm_cross8_q6);
    RUN(zmm_cross8_q7);
    RUN(zmm_cross40_q0);
    RUN(zmm_cross40_q2);
    RUN(zmm_cross40_q3);
    RUN(zmm_cross40_q7);
    RUN(ymm_line_d5);
    RUN(ymm_cross_d1);
    RUN(ymm_cross_d6);
    RUN(ymm_cross_same);
    RUN(zmm_cross_same);
    RUN(scalar8_cross);
    RUN(zmm_masked_cross8_q5);
    return 0;
}
