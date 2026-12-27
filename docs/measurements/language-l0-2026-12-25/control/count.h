// Four per-thread hardware events for one isolated CPU stage. The whole
// compile uses the external runner's wall clock and whole-core counters.
#ifndef L0_COUNT_H
#define L0_COUNT_H
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

typedef struct Counts Counts;
struct Counts
{
    uint64_t nr, enabled, running, cycles, instructions, branches, misses;
};
typedef struct Meter Meter;
struct Meter
{
    int fd[4];
    uint64_t begin, elapsed;
    Counts data;
};
static uint64_t nanos(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC_RAW, &t))
    {
        perror("clock");
        exit(1);
    }
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}
static void open_group(Meter* m)
{
    const unsigned events[] = {PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES};
    for (unsigned i = 0; i < 4; i++)
    {
        struct perf_event_attr a = {.type = PERF_TYPE_HARDWARE,
                                    .size = sizeof(a),
                                    .config = events[i],
                                    .disabled = i == 0,
                                    .exclude_kernel = 1,
                                    .exclude_hv = 1,
                                    .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING};
        m->fd[i] = syscall(SYS_perf_event_open, &a, 0, -1, i ? m->fd[0] : -1, PERF_FLAG_FD_CLOEXEC);
        if (m->fd[i] < 0)
        {
            perror("perf_event_open");
            exit(1);
        }
    }
}
static void begin_group(Meter* m)
{
    m->begin = nanos();
    if (ioctl(m->fd[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP))
    {
        perror("enable");
        exit(1);
    }
}
static void end_group(Meter* m)
{
    int bad = ioctl(m->fd[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
    m->elapsed = nanos() - m->begin;
    if (bad || read(m->fd[0], &m->data, sizeof(m->data)) != (ssize_t)sizeof(m->data) || m->data.nr != 4)
    {
        perror("perf group");
        exit(1);
    }
    Counts c = m->data;
    if (!c.running || c.running > c.enabled || c.running * 1000 < c.enabled * 995)
    {
        fprintf(stderr, "multiplexed %lu/%lu\n", c.running, c.enabled);
        exit(1);
    }
    for (unsigned i = 0; i < 4; ++i)
    {
        close(m->fd[i]);
    }
}
static void print_group(const char* variant, const char* pad, const char* condition, const char* round, uint64_t units, Meter* m)
{
    Counts c = m->data;
    printf("%s\t%s\t%s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n", variant, pad, condition, round, units, m->elapsed, c.cycles, c.instructions, c.branches,
           c.misses, c.enabled, c.running);
}

static volatile uint64_t light_result;
static void light_work(unsigned ms)
{
    uint64_t until = nanos() + (uint64_t)ms * 1000000, x = until;
    while (nanos() < until)
    {
        for (unsigned i = 0; i < 1024; ++i)
        {
            x = (x * 0x346789abcdef123ull + i) ^ (x >> 31);
        }
    }
    light_result = x;
}
#endif
