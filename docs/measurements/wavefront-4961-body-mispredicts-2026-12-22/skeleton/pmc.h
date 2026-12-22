// Minimal grouped hardware counters around a region (user mode only).
#include <linux/perf_event.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

typedef struct Pmc
{
    int fd[6];
    uint32_t n;
} Pmc;

static int pmc_open_one(uint32_t type, uint64_t config, int group)
{
    struct perf_event_attr a;
    memset(&a, 0, sizeof(a));
    a.size = sizeof(a);
    a.type = type;
    a.config = config;
    a.disabled = group < 0;
    a.exclude_kernel = 1;
    a.exclude_hv = 1;
    a.read_format = PERF_FORMAT_GROUP;
    return (int)syscall(SYS_perf_event_open, &a, 0, -1, group, 0);
}

// cycles, instructions, branch-misses, branches, then up to two raw events.
static Pmc pmc_open(uint64_t raw0, uint64_t raw1)
{
    Pmc p;
    p.n = 0u;
    p.fd[p.n] = pmc_open_one(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, -1);
    const int g = p.fd[0];
    p.n += 1u;
    p.fd[p.n++] = pmc_open_one(PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, g);
    p.fd[p.n++] = pmc_open_one(PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, g);
    // Five counters are free beside the watchdog's: two raw events take the branch count's place.
    if (raw1 == 0u)
    {
        p.fd[p.n++] = pmc_open_one(PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, g);
    }
    if (raw0 != 0u)
    {
        p.fd[p.n++] = pmc_open_one(PERF_TYPE_RAW, raw0, g);
    }
    if (raw1 != 0u)
    {
        p.fd[p.n++] = pmc_open_one(PERF_TYPE_RAW, raw1, g);
    }
    return p;
}

static void pmc_begin(const Pmc* p)
{
    ioctl(p->fd[0], PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP);
    ioctl(p->fd[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
}

static void pmc_end(const Pmc* p, uint64_t out[6])
{
    uint64_t buf[8] = {0};
    ioctl(p->fd[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
    const ssize_t got = read(p->fd[0], buf, sizeof(buf));
    memset(out, 0, 6u * sizeof(uint64_t));
    if (got > 8)
    {
        for (uint32_t i = 0u; i < p->n && i < 6u; i += 1u)
        {
            out[i] = buf[1u + i];
        }
    }
}
