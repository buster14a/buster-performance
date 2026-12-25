// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Bounded representative runtime benchmark for the only real-corpus functions changed by buster#6293
// (XXH3 SSE2 always_inline accumulator/scramble/secret loops in radbin and lnk).
//
// Usage: xxh3_bench hash64_64k|hash64_4k|hash128_64k|stream64_4k ROUNDS
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define XXH_INLINE_ALL
#define XXH_IMPLEMENTATION
#define XXH_STATIC_LINKING_ONLY
#include "third_party/xxHash/xxhash.h"

#define BUF_64K 65536u
#define BUF_4K 4096u

static uint8_t g_buf[BUF_64K + 64u];

__attribute__((noinline))
static uint64_t bench_hash64_seed(const uint8_t* data, size_t len, long rounds)
{
    uint64_t acc = UINT64_C(0x9e3779b97f4a7c15);
    for (long r = 0; r < rounds; r++)
    {
        const size_t off = (size_t)(r & 63L);
        acc ^= XXH3_64bits_withSeed(data + off, len, acc + (uint64_t)r);
    }
    return acc;
}

__attribute__((noinline))
static uint64_t bench_hash128_seed(const uint8_t* data, size_t len, long rounds)
{
    uint64_t acc = UINT64_C(0x517cc1b727220a95);
    for (long r = 0; r < rounds; r++)
    {
        const size_t off = (size_t)(r & 63L);
        const XXH128_hash_t h = XXH3_128bits_withSeed(data + off, len, acc + (uint64_t)r);
        acc ^= h.low64 ^ (h.high64 * UINT64_C(0x100000001b3));
    }
    return acc;
}

__attribute__((noinline))
static uint64_t bench_stream64(const uint8_t* data, size_t len, long rounds)
{
    uint64_t acc = UINT64_C(0xbf58476d1ce4e5b9);
    XXH3_state_t st;
    for (long r = 0; r < rounds; r++)
    {
        const size_t off = (size_t)(r & 63L);
        XXH3_64bits_reset(&st);
        XXH3_64bits_update(&st, data + off, len);
        acc = (acc * UINT64_C(0x9e3779b97f4a7c15)) ^ XXH3_64bits_digest(&st);
    }
    return acc;
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc == 3)
    {
        const long rounds = strtol(argv[2], NULL, 10);
        uint64_t st = UINT64_C(0x123456789abcdef0);
        for (size_t i = 0u; i < sizeof(g_buf); i++)
        {
            st ^= st << 13;
            st ^= st >> 7;
            st ^= st << 17;
            g_buf[i] = (uint8_t)st;
        }
        uint64_t out = 0u;
        if (strcmp(argv[1], "hash64_64k") == 0)
        {
            out = bench_hash64_seed(g_buf, BUF_64K, rounds);
            rc = 0;
        }
        else if (strcmp(argv[1], "hash64_4k") == 0)
        {
            out = bench_hash64_seed(g_buf, BUF_4K, rounds);
            rc = 0;
        }
        else if (strcmp(argv[1], "hash128_64k") == 0)
        {
            out = bench_hash128_seed(g_buf, BUF_64K, rounds);
            rc = 0;
        }
        else if (strcmp(argv[1], "stream64_4k") == 0)
        {
            out = bench_stream64(g_buf, BUF_4K, rounds);
            rc = 0;
        }
        if (rc == 0)
        {
            printf("%016llx\n", (unsigned long long)out);
        }
    }
    return rc;
}
