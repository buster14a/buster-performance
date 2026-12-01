/* One measurement of a kernel object at a fixed placement. Reuse the frozen
   harness's buffers, initialization, kernel wrappers, digest and timing loop. */
#define main original_harness
#include "harness.c"
#undef main

#include <linux/perf_event.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>

static int counter(uint32_t event, int group)
{
    struct perf_event_attr attr = {
        .type = PERF_TYPE_HARDWARE,
        .size = sizeof(attr),
        .config = event,
        .disabled = 1,
        .exclude_kernel = 1,
        .exclude_hv = 1,
        .read_format = PERF_FORMAT_GROUP
    };
    return (int)syscall(SYS_perf_event_open, &attr, 0, -1, group, 0);
}

int main(void)
{
    /* The list operation allocates the frozen harness's buffers. */
    char *args[] = {"suite", "list", NULL};
    if (original_harness(2, args) != 0) return 1;
    int cycles = counter(PERF_COUNT_HW_CPU_CYCLES, -1);
    int instructions = counter(PERF_COUNT_HW_INSTRUCTIONS, cycles);
    if (cycles < 0 || instructions < 0) { perror("perf_event_open"); return 1; }

    for (size_t i = 0; i < sizeof(kernels) / sizeof(*kernels); i++) {
        const Kernel *k = &kernels[i];
        initialize();
        uint64_t digest = 0xcbf29ce484222325ull;
        for (int j = 0; j < 3; j++) {
            uint64_t value = k->run();
            digest = digest_bytes(digest, &value, sizeof(value));
        }
        digest = digest_all(digest);
        initialize();
        uint64_t reps = 1;
        double seconds;
        while ((seconds = time_reps(k, reps)) < 0.02 && reps < (1ull << 40)) reps *= 2;
        reps = (uint64_t)((double)reps * 0.04 / seconds) + 1;
        double best = 1e30;
        uint64_t best_cycles = 0, best_instructions = 0;
        for (int sample = 0; sample < 7; sample++) {
            uint64_t values[3];
            if (ioctl(cycles, PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP) == -1 ||
                ioctl(cycles, PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP) == -1) return 1;
            seconds = time_reps(k, reps);
            if (ioctl(cycles, PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP) == -1 ||
                read(cycles, values, sizeof(values)) != sizeof(values) || values[0] != 2) return 1;
            if (seconds < best) {
                best = seconds;
                best_cycles = values[1];
                best_instructions = values[2];
            }
        }
        double elements = (double)k->elements * (double)reps;
        printf("result\t%s\t%zu\t%llu\t%.6f\t%.4f\t%016llx\t%.6f\t%.6f\n", k->name, k->elements,
               (unsigned long long)reps, best, best * 1e9 / elements, (unsigned long long)digest,
               best_cycles / elements, best_instructions / elements);
    }
    close(instructions);
    close(cycles);
    return 0;
}
