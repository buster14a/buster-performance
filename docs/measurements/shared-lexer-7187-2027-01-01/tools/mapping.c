// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Untimed check of file-backed minor faults in a fresh 64 KiB-aligned VMA with file offset zero.
// A read of the observed mask precedes exactly one other load. Use a new mapping for each pair.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>

enum { bytes = 0x40000, granule = 65536, page = 4096, mask = 0x23394 };
static uint8_t warm[bytes];
static volatile uint8_t sink;

static void require(int ok, const char* reason)
{
    if (!ok)
    {
        fprintf(stderr, "%s (errno %d)\n", reason, errno);
        exit(1);
    }
}

static void probe(int fd, unsigned offset, long* first, long* second)
{
    struct rusage a, b, c;
    void* buffer = mmap(NULL, bytes + granule, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    require(buffer != MAP_FAILED, "reserve");
    const uintptr_t start = ((uintptr_t)buffer + granule - 1u) & ~(uintptr_t)(granule - 1u);
    // Replace only pages of our own fresh reservation.
    void* mapped = mmap((void*)start, bytes, PROT_READ, MAP_FIXED | MAP_PRIVATE, fd, 0);
    require(mapped == (void*)start, "map");
    const volatile uint8_t* src = mapped;
    require(getrusage(RUSAGE_SELF, &a) == 0, "before");
    sink = src[mask];
    require(getrusage(RUSAGE_SELF, &b) == 0, "after mask");
    sink = src[offset];
    require(getrusage(RUSAGE_SELF, &c) == 0, "after second");
    require(a.ru_majflt == c.ru_majflt, "major fault");
    *first = b.ru_minflt - a.ru_minflt;
    *second = c.ru_minflt - b.ru_minflt;
    require(munmap(buffer, bytes + granule) == 0, "unmap");
}

int main(void)
{
    require(sysconf(_SC_PAGESIZE) == page, "page size");
    const int fd[2] = {open("bins/packed/p0/buster-cc", O_RDONLY), open("bins/shifted/p0/buster-cc", O_RDONLY)};
    long first, second;
    for (unsigned i = 0; i < 2; ++i)
    {
        require(fd[i] >= 0, "open");
        require(pread(fd[i], warm, bytes, 0) == bytes && warm[mask] == 0xdfu, "warm and verify");
        for (unsigned k = 0; k < 8; ++k)
        {
            probe(fd[i], mask, &first, &second);
        }
    }
    puts("rotation\tarm\toffset\tmask_minflt\tsecond_minflt");
    for (unsigned r = 0; r < 16; ++r)
    {
        for (unsigned i = 0; i < 48; ++i)
        {
            unsigned off = (16u + (r * 7u + i) % 48u) * page;
            if (off == 0x10000u)
            {
                off = 0x10880u;
            }
            else if (off == 0x20000u)
            {
                off = 0x203c0u;
            }
            for (unsigned j = 0; j < 2; ++j)
            {
                const unsigned k = j ^ ((i + r) & 1u);
                probe(fd[k], off, &first, &second);
                printf("%u\t%s\t0x%x\t%ld\t%ld\n", r, k ? "shifted" : "packed", off, first, second);
            }
        }
    }
    require(close(fd[0]) == 0 && close(fd[1]) == 0, "close");
    return 0;
}
