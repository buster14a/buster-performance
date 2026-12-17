// memfd_worker.c: Cold-process OS/memory floor worker for buster#5283.
// Usage: memfd_worker MODE ZERO_KB SCRATCH_KB THP_ALLOC_KB [MEMFD_FD]
// Modes:
//   anon_thp_on            : fresh mmap(MADV_HUGEPAGE), faults THP_ALLOC_KB (2MiB steps) + touches TOTAL_KB (4KiB)
//   anon_thp_off           : fresh mmap(MADV_NOHUGEPAGE), touches TOTAL_KB (4KiB demand faults)
//   anon_thp_off_pop       : fresh mmap(MADV_NOHUGEPAGE) + MADV_POPULATE_WRITE(TOTAL_KB), touches TOTAL_KB
//   memfd_shared_zero_all  : inherited pre-faulted memfd MAP_SHARED, AVX-512 vmovdqa64 zeroes all TOTAL_KB
//   memfd_shared_split     : inherited pre-faulted memfd MAP_SHARED, AVX-512 vmovdqa64 zeroes ZERO_KB only, writes SCRATCH_KB unzeroed
//   memfd_shared_pop_split : inherited pre-faulted memfd MAP_SHARED|MAP_POPULATE, AVX-512 zeroes ZERO_KB only, writes SCRATCH_KB
//   memfd_shared_unzero    : inherited pre-faulted memfd MAP_SHARED, zero userspace clearing, writes TOTAL_KB (pure write-before-read floor)
//   memfd_private_split    : inherited pre-faulted memfd MAP_PRIVATE (tests COW!), AVX-512 zeroes ZERO_KB, writes SCRATCH_KB
#define _GNU_SOURCE
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#ifndef MADV_POPULATE_WRITE
#define MADV_POPULATE_WRITE 23
#endif

static void avx512_zero_aligned(uint8_t* dst, size_t bytes)
{
    const __m512i z = _mm512_setzero_si512();
    size_t i = 0u;
    for (; i + 256u <= bytes; i += 256u)
    {
        _mm512_store_si512((void*)(dst + i), z);
        _mm512_store_si512((void*)(dst + i + 64u), z);
        _mm512_store_si512((void*)(dst + i + 128u), z);
        _mm512_store_si512((void*)(dst + i + 192u), z);
    }
    for (; i + 64u <= bytes; i += 64u)
    {
        _mm512_store_si512((void*)(dst + i), z);
    }
    __asm__ volatile("" :: "r"(dst) : "memory");
}

static uint64_t touch_pages_write(uint8_t* base, size_t start, size_t bytes, uint8_t val)
{
    uint64_t acc = 0u;
    for (size_t off = start; off < start + bytes; off += 4096u)
    {
        base[off] = val;
        acc += (uint64_t)off;
    }
    __asm__ volatile("" :: "r"(base), "r"(acc) : "memory");
    return acc;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc >= 5)
    {
        const char* const mode = argv[1];
        const size_t zero_bytes = (size_t)strtoull(argv[2], NULL, 10) << 10;
        const size_t scratch_bytes = (size_t)strtoull(argv[3], NULL, 10) << 10;
        const size_t thp_alloc_bytes = (size_t)strtoull(argv[4], NULL, 10) << 10;
        const int fd = argc >= 6 ? atoi(argv[5]) : -1;
        const size_t total_bytes = zero_bytes + scratch_bytes;
        const size_t huge = (size_t)2u << 20;
        uint64_t sink = 0u;

        if (strcmp(mode, "anon_thp_on") == 0)
        {
            const size_t map_useful = thp_alloc_bytes > total_bytes ? thp_alloc_bytes : total_bytes;
            const size_t rounded = (map_useful + huge - 1u) & ~(huge - 1u);
            uint8_t* const raw = (uint8_t*)mmap(NULL, rounded + huge, PROT_READ | PROT_WRITE,
                                                MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            if (raw != MAP_FAILED)
            {
                uint8_t* const p = (uint8_t*)(((uintptr_t)raw + huge - 1u) & ~(uintptr_t)(huge - 1u));
                (void)madvise(p, rounded, MADV_HUGEPAGE);
                // Fault every 2 MiB THP in the real corpus's THP footprint, plus 4 KiB touches across HWM
                for (size_t off = 0u; off < rounded; off += huge) { p[off] = 1u; sink += p[off]; }
                sink += touch_pages_write(p, 0u, zero_bytes, 1u);
                sink += touch_pages_write(p, zero_bytes, scratch_bytes, 0x5Au);
                rc = (sink == UINT64_MAX) ? 1 : 0;
            }
        }
        else if (strcmp(mode, "anon_thp_off") == 0 || strcmp(mode, "anon_thp_off_pop") == 0)
        {
            const size_t map_sz = (total_bytes + 4095u) & ~(size_t)4095u;
            uint8_t* const p = (uint8_t*)mmap(NULL, map_sz, PROT_READ | PROT_WRITE,
                                              MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            if (p != MAP_FAILED)
            {
                (void)madvise(p, map_sz, MADV_NOHUGEPAGE);
                if (strcmp(mode, "anon_thp_off_pop") == 0)
                {
                    (void)madvise(p, map_sz, MADV_POPULATE_WRITE);
                }
                sink += touch_pages_write(p, 0u, zero_bytes, 1u);
                sink += touch_pages_write(p, zero_bytes, scratch_bytes, 0x5Au);
                rc = (sink == UINT64_MAX) ? 1 : 0;
            }
        }
        else if (fd >= 0)
        {
            const size_t map_sz = (total_bytes + 4095u) & ~(size_t)4095u;
            const int is_priv = strcmp(mode, "memfd_private_split") == 0;
            const int is_pop = strcmp(mode, "memfd_shared_pop_split") == 0;
            const int flags = (is_priv ? MAP_PRIVATE : MAP_SHARED) | (is_pop ? MAP_POPULATE : 0);
            uint8_t* const p = (uint8_t*)mmap(NULL, map_sz, PROT_READ | PROT_WRITE, flags, fd, 0);
            if (p != MAP_FAILED)
            {
                if (strcmp(mode, "memfd_shared_zero_all") == 0)
                {
                    avx512_zero_aligned(p, total_bytes);
                    sink += touch_pages_write(p, 0u, zero_bytes, 1u);
                    sink += touch_pages_write(p, zero_bytes, scratch_bytes, 0x5Au);
                }
                else if (strcmp(mode, "memfd_shared_split") == 0 ||
                         strcmp(mode, "memfd_shared_pop_split") == 0 ||
                         strcmp(mode, "memfd_private_split") == 0)
                {
                    avx512_zero_aligned(p, zero_bytes);
                    sink += touch_pages_write(p, 0u, zero_bytes, 1u);
                    sink += touch_pages_write(p, zero_bytes, scratch_bytes, 0x5Au);
                }
                else if (strcmp(mode, "memfd_shared_unzero") == 0)
                {
                    sink += touch_pages_write(p, 0u, total_bytes, 0x5Au);
                }
                rc = (sink == UINT64_MAX) ? 1 : 0;
            }
        }
    }
    _exit(rc);
}
