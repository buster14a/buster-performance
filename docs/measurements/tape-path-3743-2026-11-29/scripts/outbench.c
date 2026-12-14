// outbench.c: how a compile's object reaches its file fastest (#3743). A 2 MB buffer, written to PATH in a fresh process
// each trial (fork), timed from open to close: one write, chunked writes, fallocate first, a shared mapping filled by
// memcpy; over a file that exists (O_TRUNC frees its pages) and one that doesn't.
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e6 + (double)ts.tv_nsec / 1e3;
}

typedef enum Variant
{
    V_WRITE_ONE,
    V_WRITE_64K,
    V_FALLOCATE_WRITE,
    V_MMAP_SHARED,
    V_WRITE_ONE_NOTRUNC,
    V_COUNT
} Variant;

static const char* const variant_names[V_COUNT] = { "one write", "64K writes", "fallocate + one write", "ftruncate + shared mapping + memcpy", "one write, no O_TRUNC (overwrite in place)" };

static double trial(Variant v, const char* path, const uint8_t* buffer, size_t n)
{
    const double t0 = now_us();
    const int fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC | (v == V_WRITE_ONE_NOTRUNC ? 0 : O_TRUNC), 0644);
    if (fd < 0) { return -1; }
    switch (v)
    {
        case V_WRITE_ONE:
        case V_WRITE_ONE_NOTRUNC:
        {
            if (write(fd, buffer, n) != (ssize_t)n) { return -1; }
            if (v == V_WRITE_ONE_NOTRUNC && ftruncate(fd, (off_t)n) != 0) { return -1; }
            break;
        }
        case V_WRITE_64K:
        {
            for (size_t at = 0; at < n; at += 65536) { if (write(fd, buffer + at, n - at < 65536 ? n - at : 65536) < 0) { return -1; } }
            break;
        }
        case V_FALLOCATE_WRITE:
        {
            (void)fallocate(fd, 0, 0, (off_t)n);
            if (write(fd, buffer, n) != (ssize_t)n) { return -1; }
            break;
        }
        case V_MMAP_SHARED:
        {
            if (ftruncate(fd, (off_t)n) != 0) { return -1; }
            uint8_t* p = mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
            if (p == MAP_FAILED) { return -1; }
            memcpy(p, buffer, n);
            munmap(p, n);
            break;
        }
        default: break;
    }
    close(fd);
    return now_us() - t0;
}

static double forked(Variant v, const char* path, const uint8_t* buffer, size_t n)
{
    int fds[2];
    double result = -1;
    if (pipe(fds) == 0)
    {
        const pid_t pid = fork();
        if (pid == 0)
        {
            double t = trial(v, path, buffer, n);
            if (write(fds[1], &t, sizeof(t)) != sizeof(t)) { _exit(1); }
            _exit(0);
        }
        if (read(fds[0], &result, sizeof(result)) != sizeof(result)) { result = -1; }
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

int main(int argc, char** argv)
{
    const size_t n = 2u << 20;
    uint8_t* buffer = malloc(n);
    for (size_t i = 0; i < n; i += 1) { buffer[i] = (uint8_t)(i * 2654435761u >> 24); }
    const uint32_t trials = 41;
    for (int a = 1; a < argc; a += 1)
    {
        for (int exists = 0; exists < 2; exists += 1)
        {
            printf("%s, %zu bytes, the file %s before each trial: microseconds (median, min)\n", argv[a], n, exists ? "exists" : "is removed");
            for (uint32_t v = 0; v < V_COUNT; v += 1)
            {
                double ts[64];
                for (uint32_t t = 0; t < trials; t += 1)
                {
                    if (!exists) { unlink(argv[a]); }
                    ts[t] = forked((Variant)v, argv[a], buffer, n);
                }
                qsort(ts, trials, sizeof(double), compare_double);
                printf("  %-44s %8.1f %8.1f\n", variant_names[v], ts[trials / 2], ts[0]);
            }
        }
        unlink(argv[a]);
    }
    return 0;
}
