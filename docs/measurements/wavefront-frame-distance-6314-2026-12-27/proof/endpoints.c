// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// x86-64 Linux. Map an array large enough to read both signed disp32 limits.
// Only its two end pages are touched. This runs outside the regular tests.
typedef long Vector __attribute__((vector_size(32)));

extern long combine(long a, long b, long c, long d, long e, long f, long g, long h);
extern long endpoints(const unsigned char* middle, const Vector* x, Vector* y, long a);

#ifdef BUSTER_PROBE_BODY
long endpoints(const unsigned char* middle, const Vector* x, Vector* y, long a)
{
    *y = *x;
    const long step = combine(a, a, a, a, a, a, a, a);
    return step + 3L * middle[-2147483648L] + 5L * middle[2147483647L];
}
#else
#define _GNU_SOURCE
#include <stdio.h>
#include <sys/mman.h>

long combine(long a, long b, long c, long d, long e, long f, long g, long h)
{
    return a + b + c + d + e + f + g + h;
}

int main(void)
{
    const size_t size = 1UL << 32;
    unsigned char* const bytes = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE | MAP_NORESERVE, -1, 0);
    int status = 77;
    if (bytes != MAP_FAILED)
    {
        const Vector from = { 5, 6, 7, 8 };
        Vector to = { 0 };
        bytes[0] = 37;
        bytes[size - 1] = 193;
        const long result = endpoints(bytes + size / 2, &from, &to, 123);
        status = result != 2060;
        for (size_t i = 0; i < 4; i += 1)
        {
            status |= to[i] != from[i];
        }
        printf("%ld %ld %ld %ld %ld\n", result, to[0], to[1], to[2], to[3]);
        status |= munmap(bytes, size) != 0;
    }
    return status;
}
#endif
