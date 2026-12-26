// Thread-local, user/kernel split. Open after setup. Refuse multiplexed data.
#include <linux/perf_event.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

static int counter[4];
static bool measuring;
struct counts {
    uint64_t n, enabled, running, value[4];
};

static void pmu_start(void)
{
    if (!getenv("MEASURE")) return;
    measuring = true;
    const unsigned config[] = {PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS,
                               PERF_COUNT_HW_BRANCH_MISSES, PERF_COUNT_HW_CPU_CYCLES};
    for (unsigned j = 0; j < 4; ++j) {
        struct perf_event_attr a = {
            .type = PERF_TYPE_HARDWARE, .size = sizeof(a), .config = config[j],
            .disabled = j == 0, .pinned = j == 0, .exclude_kernel = j != 3,
            .exclude_user = j == 3, .exclude_hv = 1,
            .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING
        };
        counter[j] = syscall(SYS_perf_event_open, &a, 0, -1, j ? counter[0] : -1, 0);
        if (counter[j] < 0) { perror("perf_event_open"); exit(2); }
    }
    if (ioctl(counter[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP)) abort();
}

static struct counts pmu_read(bool stop)
{
    struct counts c = {0};
    if (!measuring) return c;
    if (stop && ioctl(counter[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP)) abort();
    if (read(counter[0], &c, sizeof(c)) != sizeof(c) || c.n != 4 ||
        c.running == 0 || c.enabled != c.running) {
        fprintf(stderr, "PMU group n=%lu enabled=%lu running=%lu\n", c.n, c.enabled, c.running);
        exit(3);
    }
    if (stop)
        for (unsigned j = 0; j < 4; ++j) close(counter[j]);
    return c;
}

static void pmu_print(const char* label, struct counts c)
{
    if (measuring)
        printf("PMU,%s,%lu,%lu,%lu,%lu,%lu,%lu\n", label, c.value[0], c.value[1],
               c.value[2], c.value[3], c.enabled, c.running);
}
