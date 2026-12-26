// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Test unmodified, relocation-free function bytes at each cache-line offset.
#define _GNU_SOURCE 1
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>

struct variant
{
    const char* arm;
    const char* fn;
    unsigned test;
    unsigned placed;
    unsigned length;
    unsigned char code[256];
};
static const struct variant input[] = {
#include "offset.inc"
};
enum { CASES = sizeof(input) / sizeof(input[0]), N = 8192, REPS = 96, LINES = 4, ROUNDS = 3 };
static uint8_t bytes[N];
static int32_t x[N], y[N];
static uint32_t u[N], v[N];
static float a[N], b[N];
static uint64_t now(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC_RAW, &t)) abort();
    return (uint64_t)t.tv_sec * 1000000000 + (uint64_t)t.tv_nsec;
}
static uint64_t one(unsigned t, void* entry)
{
    uint64_t start, stop;
    if (t == 0)
    {
        size_t (*find)(const uint8_t*,size_t,uint8_t) = entry;
        if (find(bytes, 0, 0) || find(bytes, N, 2) != 2 || find(bytes,N,255) != N) abort();
        size_t sum = 0;
        start = now();
        for (int i = 0; i < REPS; ++i) sum += find(bytes, N, 255);
        stop = now();
        if (sum != REPS*N) abort();
    }
    else if (t == 1)
    {
        void (*clamp)(int32_t*,const int32_t*,int,int,int) = entry;
        memset(y, 0x7f, sizeof(y));
        clamp(y, x, -51, 40, N);
        start = now();
        for (int i = 0; i < REPS; ++i) clamp(y, x, -51, 40, N);
        stop = now();
        for (int i = 0; i < N; ++i)
            if (y[i] != (x[i] < -51 ? -51 : x[i] > 40 ? 40 : x[i])) abort();
    }
    else if (t == 2)
    {
        size_t (*compact)(uint32_t*,const uint32_t*,size_t,uint32_t) = entry;
        memset(v, 0xff, sizeof(v));
        const size_t count = compact(v, u, N, 37);
        size_t sum = 0;
        start = now();
        for (int i = 0; i < REPS; ++i) sum += compact(v, u, N, 37);
        stop = now();
        size_t n = 0;
        for (int i = 0; i < N; ++i) if (u[i]<37 && v[n++]!=u[i]) abort();
        if (n != count || n * REPS != sum || v[n] != UINT32_MAX) abort();
    }
    else
    {
        void (*saxpy)(float*,const float*,float,size_t) = entry;
        memset(b, 0, sizeof(b));
        saxpy(b, a, 1.5f, N);
        start = now();
        for (int i = 0; i < REPS; ++i) saxpy(b, a, 1.5f, N);
        stop = now();
        for (int i = 0; i < N; ++i) if (b[i] != (REPS+1) * 1.5f * a[i]) abort();
    }
    return stop - start;
}
int main(void)
{
    for (int i = 0; i < N; ++i)
    {
        bytes[i] = i % 251;
        x[i] = i % 137 - 68;
        u[i] = (uint32_t)(i % 79);
        a[i] = (float)x[i];
    }
    size_t size = (size_t)CASES*4096;
    unsigned char* text = mmap(NULL, size, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
    if (text == MAP_FAILED) return 1;
    for (int r = 0; r < ROUNDS; ++r)
    for (int l = 0; l < LINES; ++l)
    for (int h = 0; h < 64; ++h)
    {
        unsigned offset = (h * 37 + l * 9 + r * 13) & 63;
        unsigned p = offset + 64 * l;
        if (mprotect(text, size, PROT_READ|PROT_WRITE)) return 1;
        memset(text, 0xcc, size);
        for (int j = 0; j < CASES; ++j) memcpy(text + 4096*j + p, input[j].code, input[j].length);
        if (mprotect(text, size, PROT_READ|PROT_EXEC)) return 1;
        for (int j = 0; j < CASES; ++j)
        {
            int k = (r*3+l+h+(r%2?CASES-1-j:j))%CASES;
            uint64_t ns = one(input[k].test, text + 4096*k + p);
            printf("%s\t%s\t%u\t%u\t%d\t%d\t%u\t%llu\t%.6f\n", input[k].arm, input[k].fn,
                   input[k].placed, input[k].length, r, l, offset, (unsigned long long)ns, (double)ns/(N*REPS));
        }
    }
    return munmap(text,size) == 0 ? 0 : 1;
}
