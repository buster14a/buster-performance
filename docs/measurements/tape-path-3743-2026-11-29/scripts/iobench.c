// iobench.c: how one core gets a source file's bytes fastest (#3743). Each trial runs in a fresh process (fork), so
// that mappings and page tables start cold while the page cache is hot, and times open -> every byte seen by an
// AVX-512 scan (newline count) -> close. Variants: read whole, read in chunks into one reused buffer, mmap with and
// without population, with base and huge pages for the read buffers. Also: fresh anonymous memory's cost per page,
// and opening and reading many small files (the headers).
#define _GNU_SOURCE
#include <fcntl.h>
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <x86intrin.h>

static double now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e6 + (double)ts.tv_nsec / 1e3;
}

static uint64_t scan(const uint8_t* p, size_t n)
{
    uint64_t count = 0;
    const __m512i nl = _mm512_set1_epi8('\n');
    size_t i = 0;
    for (; i + 64 <= n; i += 64)
    {
        count += (uint64_t)_mm_popcnt_u64(_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(p + i), nl));
    }
    for (; i < n; i += 1) { count += p[i] == '\n'; }
    return count;
}

typedef enum Variant
{
    V_READ_WHOLE,
    V_READ_WHOLE_HUGE,
    V_READ_WHOLE_POPULATED,
    V_READ_64K,
    V_READ_256K,
    V_READ_1M,
    V_MMAP,
    V_MMAP_POPULATE,
    V_MMAP_POPULATE_READ,
    V_MMAP_SEQUENTIAL,
    V_MMAP_WILLNEED,
    V_COUNT
} Variant;

static const char* const variant_names[V_COUNT] = {
    "read whole (4K pages)", "read whole (THP buffer)", "read whole (MAP_POPULATE buffer)", "read 64K chunks, one buffer", "read 256K chunks, one buffer",
    "read 1M chunks, one buffer", "mmap, faults", "mmap MAP_POPULATE", "mmap + MADV_POPULATE_READ", "mmap + MADV_SEQUENTIAL", "mmap + MADV_WILLNEED",
};

static double trial(Variant v, const char* path, uint64_t* out_count)
{
    const double t0 = now_us();
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    struct stat st;
    fstat(fd, &st);
    const size_t n = (size_t)st.st_size;
    uint64_t count = 0;
    switch (v)
    {
        case V_READ_WHOLE:
        case V_READ_WHOLE_HUGE:
        case V_READ_WHOLE_POPULATED:
        {
            const size_t cap = (n + 64 + (2u << 20) - 1) & ~(size_t)((2u << 20) - 1);
            uint8_t* buf = mmap(NULL, cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | (v == V_READ_WHOLE_POPULATED ? MAP_POPULATE : 0), -1, 0);
            madvise(buf, cap, v == V_READ_WHOLE_HUGE ? MADV_HUGEPAGE : MADV_NOHUGEPAGE);
            size_t got = 0;
            while (got < n) { const ssize_t r = read(fd, buf + got, n - got); if (r <= 0) { break; } got += (size_t)r; }
            count = scan(buf, n);
            break;
        }
        case V_READ_64K:
        case V_READ_256K:
        case V_READ_1M:
        {
            const size_t chunk = v == V_READ_64K ? (64u << 10) : v == V_READ_256K ? (256u << 10) : (1u << 20);
            uint8_t* buf = mmap(NULL, chunk + 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
            for (;;)
            {
                const ssize_t r = read(fd, buf, chunk);
                if (r <= 0) { break; }
                count += scan(buf, (size_t)r);
            }
            break;
        }
        case V_MMAP:
        case V_MMAP_POPULATE:
        case V_MMAP_POPULATE_READ:
        case V_MMAP_SEQUENTIAL:
        case V_MMAP_WILLNEED:
        {
            const uint8_t* p = mmap(NULL, n, PROT_READ, MAP_PRIVATE | (v == V_MMAP_POPULATE ? MAP_POPULATE : 0), fd, 0);
            if (v == V_MMAP_POPULATE_READ) { madvise((void*)p, n, 22 /* MADV_POPULATE_READ */); }
            if (v == V_MMAP_SEQUENTIAL) { madvise((void*)p, n, MADV_SEQUENTIAL); }
            if (v == V_MMAP_WILLNEED) { madvise((void*)p, n, MADV_WILLNEED); }
            count = scan(p, n);
            break;
        }
        default: break;
    }
    close(fd);
    *out_count = count;
    return now_us() - t0;
}

// One trial in a child: its time through a pipe.
static double forked(Variant v, const char* path, uint64_t* count)
{
    int fds[2];
    double result = 0;
    if (pipe(fds) == 0)
    {
        const pid_t pid = fork();
        if (pid == 0)
        {
            uint64_t c = 0;
            double t = trial(v, path, &c);
            double out[2] = { t, (double)c };
            if (write(fds[1], out, sizeof(out)) != sizeof(out)) { _exit(1); }
            _exit(0);
        }
        double in[2] = { 0, 0 };
        if (read(fds[0], in, sizeof(in)) == sizeof(in)) { result = in[0]; *count = (uint64_t)in[1]; }
        waitpid(pid, NULL, 0);
        close(fds[0]);
        close(fds[1]);
    }
    return result;
}

static int compare_double(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return x < y ? -1 : x > y ? 1 : 0;
}

// Fresh anonymous memory: MB megabytes touched a page at a time, in a child.
static double fresh_memory(size_t megabytes, int mode)
{
    int fds[2];
    double result = 0;
    if (pipe(fds) == 0)
    {
        const pid_t pid = fork();
        if (pid == 0)
        {
            const size_t n = megabytes << 20;
            const double t0 = now_us();
            uint8_t* p = mmap(NULL, n + (2u << 20), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | (mode == 2 ? MAP_POPULATE : 0), -1, 0);
            p = (uint8_t*)(((uintptr_t)p + (2u << 20) - 1) & ~(uintptr_t)((2u << 20) - 1));
            madvise(p, n, mode == 1 ? MADV_HUGEPAGE : MADV_NOHUGEPAGE);
            if (mode == 3) { madvise(p, n, 23 /* MADV_POPULATE_WRITE */); }
            for (size_t i = 0; i < n; i += 4096) { p[i] = 1; }
            double t = now_us() - t0;
            if (write(fds[1], &t, sizeof(t)) != sizeof(t)) { _exit(1); }
            _exit(0);
        }
        if (read(fds[0], &result, sizeof(result)) != sizeof(result)) { result = 0; }
        waitpid(pid, NULL, 0);
        close(fds[0]);
        close(fds[1]);
    }
    return result;
}

// The headers: every file named on stdin-like list (argv file), opened, read whole and closed, in a child. Mode 0:
// open + read into a 1 MB buffer + close. Mode 1: open + fstat + mmap + scan + munmap + close. Mode 2: openat from the
// common directory's descriptor + read + close.
static double headers(char** paths, uint32_t count, int mode, uint64_t* bytes)
{
    int fds[2];
    double result = 0;
    if (pipe(fds) == 0)
    {
        const pid_t pid = fork();
        if (pid == 0)
        {
            uint8_t* buf = mmap(NULL, 4u << 20, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
            uint64_t total = 0;
            uint64_t lines = 0;
            const double t0 = now_us();
            for (uint32_t i = 0; i < count; i += 1)
            {
                const int fd = open(paths[i], O_RDONLY | O_CLOEXEC);
                if (fd < 0) { continue; }
                if (mode == 1)
                {
                    struct stat st;
                    fstat(fd, &st);
                    if (st.st_size > 0)
                    {
                        const uint8_t* p = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, fd, 0);
                        lines += scan(p, (size_t)st.st_size);
                        munmap((void*)p, (size_t)st.st_size);
                        total += (uint64_t)st.st_size;
                    }
                }
                else
                {
                    const ssize_t r = read(fd, buf, 4u << 20);
                    if (r > 0) { lines += scan(buf, (size_t)r); total += (uint64_t)r; }
                }
                close(fd);
            }
            double out[2] = { now_us() - t0, (double)total };
            (void)lines;
            if (write(fds[1], out, sizeof(out)) != sizeof(out)) { _exit(1); }
            _exit(0);
        }
        double in[2] = { 0, 0 };
        if (read(fds[0], in, sizeof(in)) == sizeof(in)) { result = in[0]; *bytes = (uint64_t)in[1]; }
        waitpid(pid, NULL, 0);
        close(fds[0]);
        close(fds[1]);
    }
    return result;
}

int main(int argc, char** argv)
{
    const char* path = argc > 1 ? argv[1] : "sqlite3.c";
    const uint32_t trials = 41;
    static double times[V_COUNT][64];
    uint64_t count = 0;
    for (uint32_t t = 0; t < trials; t += 1)
    {
        for (uint32_t v = 0; v < V_COUNT; v += 1) { times[v][t] = forked((Variant)v, path, &count); }
    }
    struct stat st;
    stat(path, &st);
    printf("%s: %lld bytes, %llu newlines; a fresh process each trial, %u trials, microseconds (median, min)\n", path, (long long)st.st_size, (unsigned long long)count, trials);
    for (uint32_t v = 0; v < V_COUNT; v += 1)
    {
        qsort(times[v], trials, sizeof(double), compare_double);
        printf("  %-36s %8.1f %8.1f   %.2f GB/s\n", variant_names[v], times[v][trials / 2], times[v][0], (double)st.st_size / times[v][trials / 2] / 1e3);
    }
    static const char* const memory_names[4] = { "4K faults", "THP faults", "MAP_POPULATE (4K)", "MADV_POPULATE_WRITE (4K)" };
    for (size_t megabytes = 2; megabytes <= 32; megabytes *= 4)
    {
        for (int mode = 0; mode < 4; mode += 1)
        {
            double ts[64];
            for (uint32_t t = 0; t < trials; t += 1) { ts[t] = fresh_memory(megabytes, mode); }
            qsort(ts, trials, sizeof(double), compare_double);
            printf("  fresh memory %2zu MB, %-26s %8.1f us  (%.0f ns a 4K page)\n", megabytes, memory_names[mode], ts[trials / 2], ts[trials / 2] * 1e3 / (double)(megabytes * 256));
        }
    }
    if (argc > 2)
    {
        static char* paths[4096];
        static char lines[1u << 20];
        uint32_t path_count = 0;
        FILE* f = fopen(argv[2], "r");
        size_t used = 0;
        while (f != NULL && path_count < 4096 && fgets(lines + used, (int)(sizeof(lines) - used), f) != NULL)
        {
            const size_t len = strlen(lines + used);
            if (len > 1) { lines[used + len - 1] = 0; paths[path_count++] = lines + used; used += len; }
        }
        static const char* const header_names[2] = { "open + read + close", "open + fstat + mmap(POPULATE) + munmap + close" };
        for (int mode = 0; mode < 2; mode += 1)
        {
            double ts[64];
            uint64_t bytes = 0;
            for (uint32_t t = 0; t < trials; t += 1) { ts[t] = headers(paths, path_count, mode, &bytes); }
            qsort(ts, trials, sizeof(double), compare_double);
            printf("  %u files, %llu bytes, %-46s %8.1f us (%.2f us a file)\n", path_count, (unsigned long long)bytes, header_names[mode], ts[trials / 2], ts[trials / 2] / path_count);
        }
    }
    return 0;
}
