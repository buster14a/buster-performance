// Main's and head's code for some kernels at POSITIONS addresses each, STEP bytes apart: ns for one element, the best of the batches.
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include "code3.h"
#ifndef STEP
#define STEP 1
#endif
enum { N = 2048, POSITIONS = 256, BATCHES = 8, CALLS = 32, KERNELS = sizeof(codes) / sizeof(codes[0]) };
static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
}
static uint8_t bytes[3 * N + 64];
static uint32_t words[N], out32[N];
static uint64_t quads[N], out64[N];
static uint8_t out8[N];
static size_t call(void* f, int k)
{
    size_t r = 0;
    switch (k)
    {
        case 0: r = ((size_t(*)(const uint8_t*, size_t, uint8_t))f)(bytes, N, 7); break;
        case 1: ((void (*)(int32_t*, const int32_t*, int, int, int))f)((int32_t*)out32, (const int32_t*)words, -1000000000, 1000000000, N); break;
        case 2: ((void (*)(uint8_t*, const uint8_t*, int))f)(out8, bytes, N); break;
        case 3: r = ((size_t(*)(uint32_t*, const uint32_t*, size_t, uint32_t))f)(out32, words, N, 0x80000000u); break;
        case 4: r = ((size_t(*)(uint64_t*, const uint64_t*, size_t, uint64_t))f)(out64, quads, N, UINT64_C(0x8000000000000000)); break;
    }
    return r;
}
int main(void)
{
    uint8_t* const buf = mmap(NULL, 1u << 14, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    size_t sum = 0;
    uint64_t x = 88172645463325252u;
    if (buf == MAP_FAILED)
    {
        return 1;
    }
    memset(bytes, 1, sizeof(bytes));
    for (int i = 0; i < N; i++)
    {
        x ^= x << 13; x ^= x >> 7; x ^= x << 17;
        words[i] = (uint32_t)(x >> 32);
        quads[i] = x;
    }
    for (int k = 0; k < KERNELS; k++)
    {
        for (int p = -8; p < POSITIONS; p++)
        {
            for (int t = 0; t < 6; t++)
            {
                const int v = t < 3 ? t : 5 - t; // main head nop nop head main
                double best = 1e18;
                memset(buf, 0xCC, 1u << 14);
                uint8_t* const f = buf + 1024 + STEP * p;
                memcpy(f, codes[k][v].code, codes[k][v].len);
                for (int b = 0; b < BATCHES; b++)
                {
                    const double a = now();
                    for (int c = 0; c < CALLS; c++)
                    {
                        sum += call(f, k);
                    }
                    const double d = (now() - a) / (CALLS * (double)N);
                    best = d < best ? d : best;
                }
                if (p >= 0)
                {
                    printf("%s %s %d %.4f\n", codes[k][v].name, codes[k][v].arm, STEP * p, best);
                }
            }
        }
    }
    fprintf(stderr, "%zu\n", sum);
    return 0;
}
