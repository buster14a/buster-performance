// zerocost.c: what a fresh process pays the kernel for anonymous memory on this host (buster#4961).
//   zerocost MODE MEGABYTES [STRIDE_KB]
//   thp       : MADV_HUGEPAGE, one byte touched every 2 MiB
//   small     : MADV_NOHUGEPAGE, one byte touched every 4 KiB
//   populate  : MADV_NOHUGEPAGE, MADV_POPULATE_WRITE of the whole range in one call
//   sparse    : MADV_NOHUGEPAGE, one byte touched every STRIDE_KB
//   none      : map and unmap only
// Build: clang -O2 zerocost.c -o zerocost ; run under perf stat -e cycles:u,cycles:k
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#ifndef MADV_POPULATE_WRITE
#define MADV_POPULATE_WRITE 23
#endif

int main(int argc, char** argv)
{
    int result = 1;
    if (argc >= 3)
    {
        const char* const mode = argv[1];
        const size_t bytes = (size_t)strtoull(argv[2], NULL, 10) << 20;
        const size_t stride = argc >= 4 ? ((size_t)strtoull(argv[3], NULL, 10) << 10) : 4096u;
        const size_t huge = (size_t)2 << 20;
        uint8_t* const raw = mmap(NULL, bytes + huge, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (raw != MAP_FAILED)
        {
            uint8_t* const p = (uint8_t*)(((uintptr_t)raw + huge - 1u) & ~(uintptr_t)(huge - 1u));
            uint64_t sink = 0u;
            if (strcmp(mode, "thp") == 0)
            {
                (void)madvise(p, bytes, MADV_HUGEPAGE);
                for (size_t o = 0u; o < bytes; o += huge) { p[o] = 1u; sink += p[o]; }
            }
            else if (strcmp(mode, "small") == 0)
            {
                (void)madvise(p, bytes, MADV_NOHUGEPAGE);
                for (size_t o = 0u; o < bytes; o += 4096u) { p[o] = 1u; sink += p[o]; }
            }
            else if (strcmp(mode, "populate") == 0)
            {
                (void)madvise(p, bytes, MADV_NOHUGEPAGE);
                (void)madvise(p, bytes, MADV_POPULATE_WRITE);
            }
            else if (strcmp(mode, "sparse") == 0)
            {
                (void)madvise(p, bytes, MADV_NOHUGEPAGE);
                for (size_t o = 0u; o < bytes; o += stride) { p[o] = 1u; sink += p[o]; }
            }
            printf("%s %zu MB sink %llu\n", mode, bytes >> 20, (unsigned long long)sink);
            result = 0;
        }
    }
    return result;
}
