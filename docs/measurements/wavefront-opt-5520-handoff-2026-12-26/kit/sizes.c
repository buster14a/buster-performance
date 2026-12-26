// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Call into independently compiled array_loops.o, with a fixed amount of work per row.
#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "array_loops.h"

static _Alignas(64) uint32_t dst[1024 * 1024 + 128];
static _Alignas(64) uint8_t src[sizeof(dst)];

static uint64_t now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC_RAW, &t);
    return (uint64_t)t.tv_sec * 1000000000 + (uint64_t)t.tv_nsec;
}

int main(void)
{
    const size_t sizes[] = { 0, 1, 2, 4, 8, 15, 16, 24, 31, 32, 63, 64, 128, 256, 511, 1024, 2048, 8192, 65536, 1048576 };
    int ok = 1;
    for (size_t i = 0; i < sizeof(src); ++i)
    {
        src[i] = (uint8_t)(i * i + 71 * i + 19);
    }
    for (size_t k = 0; k < sizeof(sizes) / sizeof(*sizes); ++k)
    {
        const size_t n = sizes[k];
        const size_t reps = (24 * 1024 * 1024) / (48 + n);
        for (size_t skew = 0; skew < 2; ++skew)
        {
            uint8_t* d = (uint8_t*)dst + 7 * skew;
            const uint8_t* s = src + 13 * skew;
            memset(dst, 0x55, n + 16);
            const uint64_t a = now();
            for (size_t r = 0; r < reps; ++r)
            {
                k_copy_u8(d, s, n);
            }
            const uint64_t b = now();
            ok = ok && memcmp(d, s, n) == 0 && d[n] == 0x55;
            uint32_t* word = dst + skew;
            memset(dst, 0x55, (n + 4) * 4);
            const uint64_t c = now();
            for (size_t r = 0; r < reps; ++r)
            {
                k_fill_u32(word, (uint32_t)r, n);
            }
            const uint64_t end = now();
            for (size_t i = 0; i < n; ++i)
            {
                ok = ok && word[i] == reps - 1;
            }
            ok = ok && word[n] == 0x55555555;
            printf("%zu\t%zu\t%zu\t%" PRIu64 "\t%" PRIu64 "\n", n, skew, reps, b - a, end - c);
        }
    }
    return !ok;
}
