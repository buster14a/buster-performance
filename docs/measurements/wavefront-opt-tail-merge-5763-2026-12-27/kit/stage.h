// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// In-process counters for the strict single-unit compiler only. No sampling. Unadjusted read cost.
#include <linux/perf_event.h>
#include <sys/mman.h>
#include <sys/syscall.h>

static int stage_fd = -1;
static const struct perf_event_mmap_page* stage_page;
static bool stage_direct;
static unsigned long stage_sum[6];
static unsigned stage_functions;

static unsigned long stage_read(void)
{
    unsigned long value;
    if (stage_direct)
    {
        const struct perf_event_mmap_page* const p = stage_page;
        unsigned seq;
        do
        {
            seq = __atomic_load_n(&p->lock, __ATOMIC_ACQUIRE);
            const unsigned index = p->index;
            const unsigned shift = 64u - p->pmc_width;
            const unsigned long base = (unsigned long)p->offset;
            _mm_lfence();
            const unsigned long count = index != 0u ? __builtin_ia32_rdpmc(index - 1u) : 0u;
            _mm_lfence();
            value = base + (unsigned long)((long)(count << shift) >> shift);
            __atomic_thread_fence(__ATOMIC_ACQUIRE);
        } while (p->lock != seq);
    }
    else if (read(stage_fd, &value, sizeof(value)) != sizeof(value))
    {
        abort();
    }
    return value;
}

static void stage_begin(void)
{
    struct perf_event_attr attr = {
        .type = PERF_TYPE_HARDWARE,
        .size = sizeof(attr),
        .config = PERF_COUNT_HW_CPU_CYCLES,
        .pinned = 1,
        .exclude_kernel = 1,
        .exclude_hv = 1,
    };
    stage_fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, PERF_FLAG_FD_CLOEXEC);
    if (stage_fd < 0)
    {
        perror("perf_event_open");
        abort();
    }
    stage_page = mmap(NULL, 4096u, PROT_READ, MAP_SHARED, stage_fd, 0);
    stage_direct = stage_page != MAP_FAILED && stage_page->cap_user_rdpmc && stage_page->pmc_width > 0u &&
                   stage_page->pmc_width <= 64u;
}

static void stage_print(void)
{
    if (stage_functions != 0u)
    {
        fprintf(stderr, "stages\t%u\t%u\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n", stage_direct, stage_functions,
                stage_sum[0], stage_sum[1], stage_sum[2], stage_sum[3], stage_sum[4], stage_sum[5]);
    }
}
