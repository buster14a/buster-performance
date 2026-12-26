// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Guarded ordered copy and fill loops, including exactly overlapping, partially overlapping and disjoint streams.
#define _GNU_SOURCE 1
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define NOINLINE __attribute__((noinline))
typedef unsigned char Byte;

NOINLINE size_t forward(Byte* dst, const Byte* src, size_t n)
{
    size_t i;
    for (i = 0; i < n; ++i)
    {
        dst[i] = src[i];
    }
    return i;
}

NOINLINE long signed_count(Byte* dst, long n, const Byte* src)
{
    long i;
    for (i = 0; i < n; ++i)
    {
        dst[i] = src[i];
    }
    return i;
}

NOINLINE unsigned int shuffled(unsigned int n, int unused, const Byte* src, Byte* dst)
{
    (void)unused;
    unsigned int i;
    for (i = 0; i < n; ++i)
    {
        dst[i] = src[i];
    }
    return i;
}

NOINLINE void fill8(Byte* d, Byte v, int n)
{
    for (int i = 0; i < n; ++i)
    {
        d[i] = v;
    }
}

NOINLINE void fill16(unsigned n, uint16_t* d, uint16_t v)
{
    for (unsigned i = 0; i < n; ++i)
    {
        d[i] = v;
    }
}

NOINLINE void fill32(uint32_t* d, uint32_t v, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        d[i] = v;
    }
}

NOINLINE void fill64(uint64_t* d, uint64_t v, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        d[i] = v;
    }
}

NOINLINE void reversed(Byte* dst, Byte* src, size_t n)
{
    while (n > 0)
    {
        --n;
        dst[n] = src[n];
    }
}

NOINLINE void ordered(volatile Byte* dst, const Byte* src, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        dst[i] = src[i];
    }
}

NOINLINE void reread(Byte* dst, const volatile Byte* src, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        dst[i] = src[i];
    }
}

NOINLINE void atomic_fill(_Atomic unsigned* dst, unsigned value, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        __atomic_store_n((unsigned*)dst + i, value, __ATOMIC_RELAXED);
    }
}

NOINLINE void vary(Byte* dst, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        dst[i] = (Byte)i;
    }
}

NOINLINE void two_stores(Byte* dst, Byte* src, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        dst[i] = src[i];
        src[i] = 4;
    }
}

NOINLINE int pair(Byte* dst, const Byte* src, int n, int m, Byte value)
{
    int i;
    for (i = 0; i < n; ++i)
    {
        dst[i] = src[i];
    }
    int j;
    for (j = 0; j < m; ++j)
    {
        dst[j] = value;
    }
    return i * 997 + j;
}

NOINLINE void shift(Byte* dst, const Byte* src, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        dst[i] = src[i + 1];
    }
}

NOINLINE void skip_first(Byte* dst, const Byte* src, size_t n)
{
    for (size_t i = 1; i < n; ++i)
    {
        dst[i] = src[i];
    }
}

NOINLINE void one_store(Byte* dst, const Byte* src, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        dst[0] = src[i];
    }
}

typedef struct Record Record;
struct Record
{
    uint64_t table[29];
};

NOINLINE Record large_return(uint64_t a, uint64_t b)
{
    Record out;
    for (unsigned i = 0; i < 29; ++i)
    {
        out.table[i] = a + i * b;
    }
    return out;
}

NOINLINE Record large_copy(Record in)
{
    in.table[28] += in.table[0];
    return in;
}

#ifndef ONLY_FUNCS
static uint64_t digest;
static int cases;

static void observe(const Byte* d, size_t n, size_t ret)
{
    for (size_t i = 0; i < n; ++i)
    {
        digest = (digest * 1000003u) ^ d[i];
    }
    digest += ret;
    ++cases;
}

static void reset(Byte* x, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        x[i] = (Byte)(i * i * 7u + i + 99u);
    }
}

int main(void)
{
    const size_t page = (size_t)sysconf(_SC_PAGESIZE);
    Byte* const mapping = mmap(NULL, 3 * page, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (mapping == MAP_FAILED || mprotect(mapping + page, page, PROT_READ | PROT_WRITE) != 0)
    {
        _exit(17);
    }
    Byte* const p = mapping + page;
    if (forward(NULL, NULL, 0u) || signed_count(NULL, -181, NULL) || shuffled(0u, 44, NULL, NULL))
    {
        _exit(19);
    }
    fill8(NULL, 0, -7);
    fill16(0, NULL, 83);
    fill32(NULL, 0, 0u);
    fill64(NULL, 0, 0u);
    Record sample = large_return(93, 1207);
    sample = large_copy(sample);
    observe((const Byte*)&sample, sizeof(sample), 28);
    for (size_t n = 0; n <= 511; ++n)
    {
        for (size_t offset = 0; offset <= 130; ++offset)
        {
            for (int dir = 0; dir < 2; ++dir)
            {
                const size_t span = n + offset;
                Byte* const a = dir ? p + page - span : p;
                Byte* const b = a + offset;
                Byte* const d = dir ? b : a;
                Byte* const s = dir ? a : b;
                reset(a, span);
                observe(a, span, forward(d, s, n));
                reset(a, span);
                observe(a, span, (size_t)signed_count(d, (long)n, s));
                reset(a, span);
                observe(a, span, shuffled((unsigned)n, 0, s, d));
                reset(a, span);
                observe(a, span, (size_t)pair(d, s, (int)n, (int)n / 2, (Byte)(n * 7)));
                reset(a, span);
                reversed(d, s, n);
                observe(a, span, n);
            }
        }
        reset(p, page);
        fill8(p + page - n, 0xe9u, (int)n);
        observe(p, page, n);
        fill16((unsigned)n, (uint16_t*)(p + page - 2 * n), 0x97eau);
        observe(p, page, n);
        fill32((uint32_t*)(p + page - 4 * n), 0x879a3bedu, n);
        observe(p, page, n);
        fill64((uint64_t*)(p + page - 8 * n), UINT64_C(0xe4c3b2a1ff0055aa), n);
        observe(p, page, n);
    }
    printf("%d %llu\n", cases, (unsigned long long)digest);
    return munmap(mapping, 3 * page) != 0;
}
#endif
