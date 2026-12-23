// buster#6135: counters read from user mode around the passes of a prototype. Like text/x0.h's: user cycles and
// instructions, and up to three raw events from X0_EVENTS (hexadecimal, separated by commas), all always counting.
#ifndef X0_COUNTERS_H
#define X0_COUNTERS_H
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <x86intrin.h>

#define X0_EVENT_MAX 5u
// 1: the first raw event becomes the kernel's cycles (X0.5's page faults).
#ifndef X0_KERNEL
#define X0_KERNEL 0
#endif
static struct
{
    struct perf_event_mmap_page* page[X0_EVENT_MAX];
    int fd[X0_EVENT_MAX];
    uint32_t n;
} x0_counters;

typedef struct X0Counts X0Counts;
struct X0Counts
{
    uint64_t v[X0_EVENT_MAX];
};

static inline X0Counts x0_now(void)
{
    X0Counts c = { { 0 } };
    for (uint32_t e = 0; e < x0_counters.n; e += 1)
    {
        const struct perf_event_mmap_page* const p = x0_counters.page[e];
        const uint64_t raw = (uint64_t)__rdpmc((int)(p->index - 1u));
        const uint32_t shift = 64u - p->pmc_width;
        c.v[e] = (uint64_t)p->offset + (uint64_t)(((int64_t)(raw << shift)) >> shift);
    }
    return c;
}

static void x0_open_counters(void)
{
    uint64_t config[X0_EVENT_MAX] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS };
    uint32_t n = 2;
    const char* s = getenv("X0_EVENTS");
    while (s != NULL && *s != '\0' && n < X0_EVENT_MAX)
    {
        char* end = NULL;
        config[n++] = strtoull(s, &end, 16);
        s = *end == ',' ? end + 1 : NULL;
    }
    int leader = -1;
    bool ok = true;
    for (uint32_t e = 0; ok && e < n; e += 1)
    {
        struct perf_event_attr a;
        memset(&a, 0, sizeof(a));
        a.size = sizeof(a);
        a.type = e < 2 ? PERF_TYPE_HARDWARE : PERF_TYPE_RAW;
        a.config = config[e];
        a.exclude_kernel = 1;
#if X0_KERNEL
        a.exclude_kernel = e != 2;
        a.exclude_user = e == 2;
        a.type = e == 2 ? PERF_TYPE_HARDWARE : a.type;
        a.config = e == 2 ? PERF_COUNT_HW_CPU_CYCLES : a.config;
#endif
        a.exclude_hv = 1;
        a.pinned = e == 0;
        a.disabled = e == 0;
        a.read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
        x0_counters.fd[e] = (int)syscall(SYS_perf_event_open, &a, 0, -1, leader, 0);
        ok = x0_counters.fd[e] >= 0;
        leader = e == 0 ? x0_counters.fd[0] : leader;
        void* const p = ok ? mmap(NULL, 4096u, PROT_READ, MAP_SHARED, x0_counters.fd[e], 0) : MAP_FAILED;
        ok = ok && p != MAP_FAILED;
        x0_counters.page[e] = (struct perf_event_mmap_page*)p;
    }
    if (ok)
    {
        ioctl(x0_counters.fd[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
        for (uint32_t e = 0; e < n; e += 1)
        {
            ok = ok && x0_counters.page[e]->cap_user_rdpmc && x0_counters.page[e]->index != 0;
        }
    }
    x0_counters.n = ok ? n : 0;
    if (!ok)
    {
        fprintf(stderr, "counters: not available\n");
    }
}

// The share of the time that the counters ran, in percent.
static double x0_share(void)
{
    uint64_t t[3] = { 0 };
    const long got = x0_counters.n != 0 ? read(x0_counters.fd[0], t, sizeof(t)) : 0;
    return got == (long)sizeof(t) && t[1] != 0 ? 100.0 * (double)t[2] / (double)t[1] : 0.0;
}

static void x0_print(const char* label, uint64_t units, X0Counts a, X0Counts b)
{
    printf("%s\t%llu", label, (unsigned long long)units);
    for (uint32_t e = 0; e < x0_counters.n; e += 1)
    {
        printf("\t%llu", (unsigned long long)(b.v[e] - a.v[e]));
    }
    printf("\n");
}
#endif
