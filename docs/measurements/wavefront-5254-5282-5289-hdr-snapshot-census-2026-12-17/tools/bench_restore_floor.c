// Disposable 9700X cold restore + validation floor microbenchmark (#5254, #5282, #5289).
// Runs in a fresh process pinned to CPU 2; measures exact wall_ns, cycles:u, cycles:k, insns:u, minor-faults
// with a single non-multiplexed 4-event perf_event_open group (asserting 100.00% running share).
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <linux/stat.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#ifndef MADV_POPULATE_WRITE
#define MADV_POPULATE_WRITE 23
#endif

typedef struct PerfGrp PerfGrp;
struct PerfGrp
{
    int fds[4];
    uint64_t t0;
    uint64_t t1;
    uint64_t val[4];
    double run_pct;
};

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static bool pgrp_start(PerfGrp* g)
{
    struct perf_event_attr a[4];
    memset(a, 0, sizeof(a));
    for (int i = 0; i < 4; i += 1)
    {
        a[i].size = sizeof(a[0]);
        a[i].disabled = (i == 0) ? 1u : 0u;
        a[i].exclude_hv = 1u;
        a[i].read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING | PERF_FORMAT_GROUP;
    }
    a[0].type = PERF_TYPE_HARDWARE; a[0].config = PERF_COUNT_HW_CPU_CYCLES; a[0].exclude_kernel = 1u;
    a[1].type = PERF_TYPE_HARDWARE; a[1].config = PERF_COUNT_HW_CPU_CYCLES; a[1].exclude_user = 1u;
    a[2].type = PERF_TYPE_HARDWARE; a[2].config = PERF_COUNT_HW_INSTRUCTIONS; a[2].exclude_kernel = 1u;
    a[3].type = PERF_TYPE_SOFTWARE; a[3].config = PERF_COUNT_SW_PAGE_FAULTS_MIN;

    g->fds[0] = (int)syscall(SYS_perf_event_open, &a[0], 0, -1, -1, 0);
    if (g->fds[0] < 0) { return false; }
    for (int i = 1; i < 4; i += 1)
    {
        g->fds[i] = (int)syscall(SYS_perf_event_open, &a[i], 0, -1, g->fds[0], 0);
        if (g->fds[i] < 0) { return false; }
    }
    ioctl(g->fds[0], PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP);
    g->t0 = now_ns();
    ioctl(g->fds[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
    return true;
}

static bool pgrp_stop(PerfGrp* g)
{
    ioctl(g->fds[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
    g->t1 = now_ns();
    uint64_t buf[7] = { 0 };
    const ssize_t n = read(g->fds[0], buf, sizeof(buf));
    for (int i = 3; i >= 0; i -= 1)
    {
        if (g->fds[i] >= 0) { close(g->fds[i]); g->fds[i] = -1; }
    }
    if (n != (ssize_t)sizeof(buf)) { return false; }
    g->run_pct = buf[1] > 0u ? (100.0 * (double)buf[2] / (double)buf[1]) : 100.0;
    for (int i = 0; i < 4; i += 1) { g->val[i] = buf[3 + i]; }
    return g->run_pct >= 99.99;
}

static uint32_t load_paths(const char* list_path, char** out, uint32_t max_n)
{
    FILE* fp = fopen(list_path, "r");
    if (!fp) { perror("fopen list"); exit(1); }
    char line[2048];
    uint32_t n = 0u;
    while (n < max_n && fgets(line, sizeof(line), fp) != NULL)
    {
        size_t l = strlen(line);
        while (l > 0u && (line[l - 1u] == '\n' || line[l - 1u] == '\r')) { line[--l] = '\0'; }
        if (l > 0u) { out[n++] = strdup(line); }
    }
    fclose(fp);
    return n;
}

static volatile uint64_t g_sink;

static uint64_t do_statx_list(char* const* paths, uint32_t n)
{
    uint64_t acc = 0u;
    struct statx stx;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        if (syscall(SYS_statx, AT_FDCWD, paths[i], 0, STATX_BASIC_STATS | STATX_CTIME, &stx) != 0)
        {
            fprintf(stderr, "statx failed: %s (errno=%d)\n", paths[i], errno);
            exit(3);
        }
        acc ^= (uint64_t)stx.stx_ino ^ (uint64_t)stx.stx_size ^ (uint64_t)stx.stx_ctime.tv_sec ^ (uint64_t)stx.stx_ctime.tv_nsec;
    }
    return acc;
}

static uint64_t do_mmap_pop(const char* snap_path, uint32_t cow_pages, size_t* out_sz)
{
    const int fd = open(snap_path, O_RDONLY);
    if (fd < 0) { perror("open snap"); exit(1); }
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size <= 0) { perror("fstat snap"); exit(1); }
    const size_t sz = (size_t)st.st_size;
    *out_sz = sz;
    uint8_t* p = (uint8_t*)mmap(NULL, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_POPULATE, fd, 0);
    if (p == MAP_FAILED) { perror("mmap pop"); exit(1); }
    close(fd);
    uint64_t acc = *(const uint64_t*)p ^ *(const uint64_t*)(p + sz - 8u);
    const size_t npages = (sz + 4095u) / 4096u;
    const size_t ncow = cow_pages < npages ? cow_pages : npages;
    for (size_t i = 0u; i < ncow; i += 1u)
    {
        p[i * 4096u] ^= 1u;
        acc += p[i * 4096u];
    }
    return acc;
}

static uint64_t do_mmap_ro_pop(const char* snap_path, size_t* out_sz)
{
    const int fd = open(snap_path, O_RDONLY);
    if (fd < 0) { perror("open snap"); exit(1); }
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size <= 0) { perror("fstat snap"); exit(1); }
    const size_t sz = (size_t)st.st_size;
    *out_sz = sz;
    const uint8_t* p = (const uint8_t*)mmap(NULL, sz, PROT_READ, MAP_PRIVATE | MAP_POPULATE, fd, 0);
    if (p == MAP_FAILED) { perror("mmap ro pop"); exit(1); }
    close(fd);
    return *(const uint64_t*)p ^ *(const uint64_t*)(p + sz - 8u);
}

static uint64_t do_mmap_lazy_touch(const char* snap_path, size_t* out_sz)
{
    const int fd = open(snap_path, O_RDONLY);
    if (fd < 0) { perror("open snap"); exit(1); }
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size <= 0) { perror("fstat snap"); exit(1); }
    const size_t sz = (size_t)st.st_size;
    *out_sz = sz;
    uint8_t* p = (uint8_t*)mmap(NULL, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0);
    if (p == MAP_FAILED) { perror("mmap lazy"); exit(1); }
    close(fd);
    uint64_t acc = 0u;
    for (size_t off = 0u; off < sz; off += 4096u)
    {
        acc += p[off];
    }
    return acc;
}

static uint64_t do_read_path(const char* snap_path, uint8_t* dst, uint8_t* dst2, bool prepop, bool do_memcpy, size_t* out_sz)
{
    const int fd = open(snap_path, O_RDONLY);
    if (fd < 0) { perror("open snap"); exit(1); }
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size <= 0) { perror("fstat snap"); exit(1); }
    const size_t sz = (size_t)st.st_size;
    *out_sz = sz;
    const size_t msz = (sz + 4095u) & ~(size_t)4095u;
    if (prepop)
    {
        (void)madvise(dst, msz, MADV_POPULATE_WRITE);
        if (do_memcpy && dst2 != NULL)
        {
            (void)madvise(dst2, msz, MADV_POPULATE_WRITE);
        }
    }
    size_t got = 0u;
    while (got < sz)
    {
        const ssize_t r = read(fd, dst + got, sz - got);
        if (r <= 0) { perror("read snap"); exit(1); }
        got += (size_t)r;
    }
    close(fd);
    uint8_t* out = dst;
    if (do_memcpy && dst2 != NULL)
    {
        memcpy(dst2, dst, sz);
        out = dst2;
    }
    return *(const uint64_t*)out ^ *(const uint64_t*)(out + sz - 8u);
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        fprintf(stderr,
                "usage: bench_restore_floor MODE ARG1 [ARG2]\n"
                "  statx LIST\n"
                "  mmap_pop SNAP [COW_PAGES]\n"
                "  mmap_lazy SNAP\n"
                "  read_cold SNAP\n"
                "  read_prepop SNAP\n"
                "  read_prepop_memcpy SNAP\n"
                "  combined_mmap LIST SNAP [COW_PAGES]\n"
                "  combined_read LIST SNAP\n");
        return 1;
    }
    const char* mode = argv[1];
    static char* paths[4096];
    uint32_t npaths = 0u;
    const char* snap_path = NULL;
    uint32_t cow_pages = 0u;
    size_t snap_sz = 0u;
    uint8_t* dst1 = NULL;
    uint8_t* dst2 = NULL;
    size_t map_cap = 0u;

    if (strcmp(mode, "statx") == 0)
    {
        npaths = load_paths(argv[2], paths, 4096u);
    }
    else if (strcmp(mode, "combined_mmap") == 0 || strcmp(mode, "combined_read") == 0)
    {
        if (argc < 4) { return 1; }
        npaths = load_paths(argv[2], paths, 4096u);
        snap_path = argv[3];
        if (argc >= 5) { cow_pages = (uint32_t)strtoul(argv[4], NULL, 10); }
    }
    else
    {
        snap_path = argv[2];
        if (argc >= 4) { cow_pages = (uint32_t)strtoul(argv[3], NULL, 10); }
    }

    // Reserve anonymous virtual memory (untouched — exact same state as WfEngine slab before first touch!)
    if (snap_path != NULL && (strcmp(mode, "read_cold") == 0 || strcmp(mode, "read_prepop") == 0 ||
                              strcmp(mode, "read_prepop_memcpy") == 0 || strcmp(mode, "combined_read") == 0))
    {
        struct stat st;
        if (stat(snap_path, &st) != 0 || st.st_size <= 0) { perror("stat snap"); return 1; }
        map_cap = ((size_t)st.st_size + 4095u) & ~(size_t)4095u;
        dst1 = (uint8_t*)mmap(NULL, map_cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (dst1 == MAP_FAILED) { perror("mmap dst1"); return 1; }
        (void)madvise(dst1, map_cap, MADV_NOHUGEPAGE);
        if (strcmp(mode, "read_prepop_memcpy") == 0)
        {
            dst2 = (uint8_t*)mmap(NULL, map_cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
            if (dst2 == MAP_FAILED) { perror("mmap dst2"); return 1; }
            (void)madvise(dst2, map_cap, MADV_NOHUGEPAGE);
        }
    }

    PerfGrp g;
    if (!pgrp_start(&g)) { fprintf(stderr, "perf start failed\n"); return 2; }

    uint64_t acc = 0u;
    if (strcmp(mode, "statx") == 0)
    {
        acc ^= do_statx_list(paths, npaths);
    }
    else if (strcmp(mode, "mmap_pop") == 0)
    {
        acc ^= do_mmap_pop(snap_path, cow_pages, &snap_sz);
    }
    else if (strcmp(mode, "mmap_ro_pop") == 0)
    {
        acc ^= do_mmap_ro_pop(snap_path, &snap_sz);
    }
    else if (strcmp(mode, "mmap_lazy") == 0)
    {
        acc ^= do_mmap_lazy_touch(snap_path, &snap_sz);
    }
    else if (strcmp(mode, "read_cold") == 0)
    {
        acc ^= do_read_path(snap_path, dst1, NULL, false, false, &snap_sz);
    }
    else if (strcmp(mode, "read_prepop") == 0)
    {
        acc ^= do_read_path(snap_path, dst1, NULL, true, false, &snap_sz);
    }
    else if (strcmp(mode, "read_prepop_memcpy") == 0)
    {
        acc ^= do_read_path(snap_path, dst1, dst2, true, true, &snap_sz);
    }
    else if (strcmp(mode, "combined_mmap") == 0)
    {
        acc ^= do_statx_list(paths, npaths);
        acc ^= do_mmap_pop(snap_path, cow_pages, &snap_sz);
    }
    else if (strcmp(mode, "combined_read") == 0)
    {
        acc ^= do_statx_list(paths, npaths);
        acc ^= do_read_path(snap_path, dst1, NULL, true, false, &snap_sz);
    }
    else
    {
        fprintf(stderr, "unknown mode: %s\n", mode);
        return 1;
    }
    g_sink = acc;

    if (!pgrp_stop(&g))
    {
        fprintf(stderr, "perf stop/multiplex failed (run_pct=%.4f)\n", g.run_pct);
        return 2;
    }
    printf("%s\t%u\t%zu\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%.4f\n",
           mode, npaths, snap_sz, cow_pages,
           (unsigned long long)(g.t1 - g.t0),
           (unsigned long long)g.val[0],
           (unsigned long long)g.val[1],
           (unsigned long long)(g.val[0] + g.val[1]),
           (unsigned long long)g.val[2],
           (unsigned long long)g.val[3],
           g.run_pct);
    return 0;
}
