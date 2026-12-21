// Measure cycles and instructions spent inside MADV_COLLAPSE calls on a file mapping (buster#5723).
// usage: madvise_cost [-o OFF] [-n LEN] [-t] [-a N] FILE
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>
#ifndef MADV_COLLAPSE
#define MADV_COLLAPSE 25
#endif
enum { HUGE = 2 << 20 };
static int perf_open(uint32_t type, uint64_t config)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = type;
    attr.size = sizeof(attr);
    attr.config = config;
    attr.disabled = 1;
    attr.exclude_hv = 1;
    return (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
}
static uint64_t perf_read(int fd)
{
    uint64_t value = 0;
    if (fd >= 0)
    {
        if (read(fd, &value, sizeof(value)) != (ssize_t)sizeof(value)) value = 0;
    }
    return value;
}
int main(int argc, char** argv)
{
    int result = 1;
    size_t offset = 0, length = HUGE;
    int touch = 0;
    long asks = 1;
    int at = 1;
    for (; at < argc && argv[at][0] == '-'; at += 1)
    {
        if (strcmp(argv[at], "-t") == 0) touch = 1;
        else if (strcmp(argv[at], "-o") == 0 && at + 1 < argc) offset = strtoull(argv[++at], NULL, 0);
        else if (strcmp(argv[at], "-n") == 0 && at + 1 < argc) length = strtoull(argv[++at], NULL, 0);
        else if (strcmp(argv[at], "-a") == 0 && at + 1 < argc) asks = strtol(argv[++at], NULL, 10);
        else break;
    }
    const char* path = at < argc ? argv[at] : NULL;
    const int fd = path != NULL ? open(path, O_RDONLY) : -1;
    if (fd < 0) { fprintf(stderr, "usage: madvise_cost [-o OFF] [-n LEN] [-t] [-a N] FILE\n"); return 2; }
    const size_t reserve = length + HUGE;
    uint8_t* const raw = mmap(NULL, reserve, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (raw == MAP_FAILED) { perror("reserve"); return 1; }
    uint8_t* const atp = (uint8_t*)(((uintptr_t)raw + HUGE - 1) & ~(uintptr_t)(HUGE - 1));
    uint8_t* const map = mmap(atp, length, PROT_READ | PROT_EXEC, MAP_PRIVATE | MAP_FIXED, fd, (off_t)offset);
    if (map == MAP_FAILED) { perror("mmap"); return 1; }
    if (touch)
    {
        volatile uint8_t sum = 0;
        for (size_t i = 0; i < length; i += 4096) sum ^= map[i];
        (void)sum;
    }
    const int cyc_fd = perf_open(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES);
    const int ins_fd = perf_open(PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS);
    int last_rc = 0, last_err = 0;
    if (cyc_fd < 0 || ins_fd < 0)
    {
        fprintf(stderr, "perf_event_open failed: %s\n", strerror(errno));
    }
    else
    {
        ioctl(cyc_fd, PERF_EVENT_IOC_RESET, 0);
        ioctl(ins_fd, PERF_EVENT_IOC_RESET, 0);
        ioctl(cyc_fd, PERF_EVENT_IOC_ENABLE, 0);
        ioctl(ins_fd, PERF_EVENT_IOC_ENABLE, 0);
        for (long i = 0; i < asks; i += 1)
        {
            errno = 0;
            last_rc = madvise(map, length, MADV_COLLAPSE);
            last_err = errno;
        }
        ioctl(cyc_fd, PERF_EVENT_IOC_DISABLE, 0);
        ioctl(ins_fd, PERF_EVENT_IOC_DISABLE, 0);
        const uint64_t cycles = perf_read(cyc_fd);
        const uint64_t insns = perf_read(ins_fd);
        printf("rc=%d errno=%d asks=%ld cycles=%llu insns=%llu cycles_per_ask=%.1f\n",
               last_rc, last_err, asks,
               (unsigned long long)cycles, (unsigned long long)insns,
               asks > 0 ? (double)cycles / (double)asks : 0.0);
        result = last_rc;
    }
    return result;
}
