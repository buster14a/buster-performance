// One X0 unit per process. Each callback overwrites its output for the whole
// supported tape. Standalone stages read immutable, precomputed inputs.
// BUSTER_PASS=all BUSTER_ROUND=1 counts exactly one traversal, then verifies
// it. With neither setting, measure all four stages with warmups.
// Include after defining _GNU_SOURCE at the start of resolve.c.
#pragma once

#include <err.h>
#include <inttypes.h>
#include <linux/perf_event.h>
#include <sched.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

typedef void (*Perf6247Run)(void *);

// Absolute symbol from the padding object. Absent in correctness-only builds.
extern const char buster_perf6247_pad[] __attribute__((weak));

// Linux PERF_FORMAT_GROUP with both times and one ID per event.
typedef struct Perf6247Sample Perf6247Sample;
struct Perf6247Sample
{
    uint64_t count;
    uint64_t enabled;
    uint64_t running;
    struct
    {
        uint64_t value;
        uint64_t id;
    } event[3];
};

static Perf6247Sample perf6247_sample(Perf6247Run run, void *ctx, size_t iterations, bool warm)
{
    static const uint64_t events[] =
    {
        PERF_COUNT_HW_CPU_CYCLES,
        PERF_COUNT_HW_INSTRUCTIONS,
        PERF_COUNT_HW_BRANCH_MISSES,
    };
    // Fresh group per interval. RESET would leave enabled/running cumulative.
    int fd[3];
    uint64_t id[3];
    for (int i = 0; i < 3; ++i)
    {
        struct perf_event_attr attr =
        {
            .type = PERF_TYPE_HARDWARE,
            .size = sizeof(attr),
            .config = events[i],
            .disabled = i == 0,
            .pinned = i == 0,
            .exclude_kernel = 1,
            .exclude_hv = 1,
            .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING | PERF_FORMAT_ID,
        };
        fd[i] = syscall(SYS_perf_event_open, &attr, 0, -1, i == 0 ? -1 : fd[0], PERF_FLAG_FD_CLOEXEC);
        if (fd[i] < 0 || ioctl(fd[i], PERF_EVENT_IOC_ID, &id[i]) < 0)
        {
            err(1, "opening PMU event %d", i);
        }
    }

    if (warm)
    {
        run(ctx);
    }
    if (ioctl(fd[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP) < 0)
    {
        err(1, "enabling PMU group");
    }
    for (size_t i = 0; i < iterations; ++i)
    {
        run(ctx);
        __asm__ volatile("" : : "r"(ctx) : "memory");
    }
    if (ioctl(fd[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP) < 0)
    {
        err(1, "disabling PMU group");
    }

    Perf6247Sample s;
    ssize_t bytes = read(fd[0], &s, sizeof(s));
    if (bytes < 0)
    {
        err(1, "reading PMU group");
    }
    if (bytes != sizeof(s) || s.count != 3 || !s.running || s.enabled != s.running || !s.event[0].value || !s.event[1].value)
    {
        errx(1, "incomplete, empty or multiplexed PMU group");
    }
    for (int i = 2; i >= 0; --i)
    {
        if (s.event[i].id != id[i])
        {
            errx(1, "unexpected PMU event order");
        }
        close(fd[i]);
    }
    return s;
}

static void perf6247(const char *unit, size_t choices, void *ctx, Perf6247Run deduce, Perf6247Run convert,
                     Perf6247Run rank, Perf6247Run all, Perf6247Run verify)
{
    cpu_set_t set;
    if (sched_getaffinity(0, sizeof(set), &set) < 0)
    {
        err(1, "reading CPU affinity");
    }
    const int cpu = sched_getcpu();
    if (cpu < 0 || CPU_COUNT(&set) != 1 || !CPU_ISSET(cpu, &set) || !choices)
    {
        errx(1, "expected a single pinned CPU and a nonempty tape");
    }
    const uintptr_t pad = (uintptr_t)buster_perf6247_pad;
    const Perf6247Run run[] =
    {
        deduce,
        convert,
        rank,
        all,
    };
    const char *names[] =
    {
        "deduce",
        "convert",
        "rank",
        "all",
    };
    const char *pass = getenv("BUSTER_PASS");
    const char *number = getenv("BUSTER_ROUND");
    int selected = 0;
    int first = 0;
    if (pass || number)
    {
        if (!pass || !number || *number < '1' || *number > '9' || number[1])
        {
            errx(1, "set BUSTER_PASS and BUSTER_ROUND (1..9) together");
        }
        first = *number - '1';
        while (selected < 4 && strcmp(names[selected], pass) != 0)
        {
            ++selected;
        }
        if (selected == 4)
        {
            errx(1, "BUSTER_PASS must be deduce, convert, rank or all");
        }
    }
    const int end = pass ? first + 1 : 9;
    const int count = pass ? 1 : 4;
    const size_t iterations = pass ? 1 : 1 + 8191 / choices;
    // Williams order. Vary the extra ninth row across the eight placements.
    const int order[] =
    {
        0,
        1,
        3,
        2,
    };
    for (int round = first; round < end; ++round)
    {
        int stage[4];
        Perf6247Sample samples[4];
        for (int i = 0; i < count; ++i)
        {
            stage[i] = pass ? selected : (int)((pad / 528 + round + order[i]) % 4);
            samples[i] = perf6247_sample(run[stage[i]], ctx, iterations, !pass);
        }
        verify(ctx);
        for (int i = 0; i < count; ++i)
        {
            const int k = stage[i];
            const Perf6247Sample *s = &samples[i];
            printf("pmu\t%s\t%" PRIuPTR "\t%d\t%s\t%zu\t%zu\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64
                   "\t%" PRIu64 "\t%" PRIu64 "\t%d\t0x%" PRIxPTR "\n",
                   unit, pad, round + 1, names[k], choices, iterations, s->event[0].value, s->event[1].value,
                   s->event[2].value, s->enabled, s->running, cpu, (uintptr_t)run[k]);
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout))
    {
        errx(1, "writing PMU samples failed");
    }
}
