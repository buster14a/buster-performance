// buster#6135, X0.5: what fresh memory costs. Maps MB megabytes, writes every line once in order, unmaps, and counts kernel
// and user cycles and page faults of each step. usage: pages (a table of modes and sizes, ROUNDS fresh mappings each)
//   small: 4 KiB pages on demand. populate: 4 KiB pages, all at once. huge: 2 MiB pages on demand.
#define _GNU_SOURCE
#include <immintrin.h>
#include <linux/perf_event.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

#define ROUNDS 41u
static int fds[3];

static int open_counter(uint32_t type, uint64_t config, bool kernel, int leader)
{
    struct perf_event_attr a;
    memset(&a, 0, sizeof(a));
    a.size = sizeof(a);
    a.type = type;
    a.config = config;
    a.exclude_kernel = !kernel;
    a.exclude_user = kernel;
    a.exclude_hv = 1;
    a.pinned = leader < 0;
    a.read_format = PERF_FORMAT_GROUP;
    return (int)syscall(SYS_perf_event_open, &a, 0, -1, leader, 0);
}

typedef struct Now Now;
struct Now
{
    uint64_t n;
    uint64_t v[3];
};

static Now now(void)
{
    Now r = { 0 };
    if (read(fds[0], &r, sizeof(r)) != sizeof(r))
    {
        fprintf(stderr, "pages: the counters can't be read\n");
        exit(2);
    }
    return r;
}

static int by_value(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y;
}

static uint64_t median(uint64_t* v)
{
    qsort(v, ROUNDS, 8, by_value);
    return v[ROUNDS / 2u];
}

int main(void)
{
    static const char* const modes[3] = { "small", "populate", "huge" };
    static const uint32_t sizes[5] = { 2, 4, 8, 16, 32 };
    fds[0] = open_counter(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, true, -1);
    fds[1] = open_counter(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, false, fds[0]);
    fds[2] = open_counter(PERF_TYPE_SOFTWARE, PERF_COUNT_SW_PAGE_FAULTS, false, fds[0]);
    if (fds[0] < 0 || fds[1] < 0)
    {
        perror("perf_event_open");
        return 2;
    }
    printf("mode\tMB\tkernel_cycles\tuser_cycles\tpage_faults\tunmap_kernel_cycles\n");
    for (uint32_t m = 0; m < 3u; m += 1)
    {
        for (uint32_t s = 0; s < 5u; s += 1)
        {
            const size_t bytes = (size_t)sizes[s] << 20;
            uint64_t kernel[ROUNDS], user[ROUNDS], faults[ROUNDS], gone[ROUNDS];
            for (uint32_t r = 0; r < ROUNDS; r += 1)
            {
                // Two megabytes more, so that the used part can start at a 2 MiB boundary.
                const size_t all = bytes + (2u << 20);
                const Now a = now();
                uint8_t* const map = (uint8_t*)mmap(NULL, all, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
                uint8_t* const p = (uint8_t*)(((uintptr_t)map + (2u << 20) - 1u) & ~(uintptr_t)((2u << 20) - 1u));
                (void)madvise(p, bytes, m == 2u ? MADV_HUGEPAGE : MADV_NOHUGEPAGE);
                if (m == 1u && madvise(p, bytes, MADV_POPULATE_WRITE) != 0)
                {
                    perror("MADV_POPULATE_WRITE");
                    return 2;
                }
                for (size_t i = 0; i < bytes; i += 64)
                {
                    _mm512_store_si512((void*)(p + i), _mm512_set1_epi8(1));
                }
                const Now b = now();
                munmap(map, all);
                const Now c = now();
                kernel[r] = b.v[0] - a.v[0];
                user[r] = b.v[1] - a.v[1];
                faults[r] = b.v[2] - a.v[2];
                gone[r] = c.v[0] - b.v[0];
            }
            printf("%s\t%u\t%llu\t%llu\t%llu\t%llu\n", modes[m], sizes[s], (unsigned long long)median(kernel), (unsigned long long)median(user), (unsigned long long)median(faults),
                   (unsigned long long)median(gone));
        }
    }
    return 0;
}
