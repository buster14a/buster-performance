// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// CPU-pinned microbenchmark driver for buster-ld daemon (#4610) and cold linker modes.
// Measures fresh-process posix_spawn + wait4 wall time (excluding pre-rep object staging).
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <sched.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e3 + (double)ts.tv_nsec * 1e-6;
}

static int cmp_double(const void* a, const void* b)
{
    const double da = *(const double*)a;
    const double db = *(const double*)b;
    return (da > db) - (da < db);
}

static uint8_t* read_entire_file(const char* path, size_t* out_len)
{
    uint8_t* buf = NULL;
    *out_len = 0u;
    const int fd = open(path, O_RDONLY);
    struct stat st;
    if (fd >= 0 && fstat(fd, &st) == 0)
    {
        const size_t sz = (size_t)st.st_size;
        buf = malloc(sz > 0u ? sz : 1u);
        if (buf != NULL)
        {
            size_t off = 0u;
            while (off < sz)
            {
                const ssize_t n = read(fd, buf + off, sz - off);
                if (n <= 0)
                {
                    free(buf);
                    buf = NULL;
                    break;
                }
                off += (size_t)n;
            }
            if (buf != NULL)
            {
                *out_len = sz;
            }
        }
    }
    if (fd >= 0)
    {
        close(fd);
    }
    return buf;
}

static bool write_in_place(const char* path, const uint8_t* data, size_t len)
{
    bool ok = false;
    const int fd = open(path, O_WRONLY | O_CREAT, 0644);
    if (fd >= 0)
    {
        size_t off = 0u;
        ok = true;
        while (off < len)
        {
            const ssize_t n = pwrite(fd, data + off, len - off, (off_t)off);
            if (n <= 0)
            {
                ok = false;
                break;
            }
            off += (size_t)n;
        }
        if (ok && ftruncate(fd, (off_t)len) != 0)
        {
            ok = false;
        }
        close(fd);
    }
    return ok;
}

static bool run_cmd_once(char** argv, char** envp, double* elapsed_ms)
{
    bool ok = false;
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_addopen(&fa, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&fa, STDERR_FILENO, "/dev/null", O_WRONLY, 0);

    const double t0 = now_ms();
    pid_t pid = -1;
    const int sp = posix_spawn(&pid, argv[0], &fa, NULL, argv, envp);
    int status = 0;
    if (sp == 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0)
    {
        *elapsed_ms = now_ms() - t0;
        ok = true;
    }
    else
    {
        fprintf(stderr, "spawn/run failed: sp=%d status=%d cmd=%s\n", sp, status, argv[0]);
    }
    posix_spawn_file_actions_destroy(&fa);
    return ok;
}

int main(int argc, char** argv, char** envp)
{
    int rc = 1;
    const char* label = "bench";
    const char* mode = "plain";
    const char* target = NULL;
    const char* obj_a = NULL;
    const char* obj_b = NULL;
    const char* raw_out = NULL;
    uint32_t reps = 21u;
    uint32_t warmups = 2u;
    int cpu = 2;
    int cmd_start = argc;

    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--label") == 0 && i + 1 < argc)
        {
            label = argv[++i];
        }
        else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc)
        {
            mode = argv[++i];
        }
        else if (strcmp(argv[i], "--target") == 0 && i + 1 < argc)
        {
            target = argv[++i];
        }
        else if (strcmp(argv[i], "--obj-a") == 0 && i + 1 < argc)
        {
            obj_a = argv[++i];
        }
        else if (strcmp(argv[i], "--obj-b") == 0 && i + 1 < argc)
        {
            obj_b = argv[++i];
        }
        else if (strcmp(argv[i], "--raw") == 0 && i + 1 < argc)
        {
            raw_out = argv[++i];
        }
        else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc)
        {
            reps = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(argv[i], "--warmups") == 0 && i + 1 < argc)
        {
            warmups = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(argv[i], "--cpu") == 0 && i + 1 < argc)
        {
            cpu = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--") == 0)
        {
            cmd_start = i + 1;
            break;
        }
    }

    if (cmd_start >= argc)
    {
        fprintf(stderr, "usage: %s [--label L] [--mode plain|touch|swap] [--target P --obj-a A --obj-b B] [--reps N] [--warmups W] [--cpu C] -- cmd...\n", argv[0]);
    }
    else
    {
        if (cpu >= 0)
        {
            cpu_set_t set;
            CPU_ZERO(&set);
            CPU_SET(cpu, &set);
            if (sched_setaffinity(0, sizeof(set), &set) != 0)
            {
                fprintf(stderr, "sched_setaffinity(%d) failed: %s\n", cpu, strerror(errno));
            }
        }

        uint8_t* buf_a = NULL;
        uint8_t* buf_b = NULL;
        size_t len_a = 0u;
        size_t len_b = 0u;
        bool prep_ok = true;
        if (strcmp(mode, "swap") == 0)
        {
            if (target == NULL || obj_a == NULL || obj_b == NULL)
            {
                fprintf(stderr, "swap mode requires --target --obj-a --obj-b\n");
                prep_ok = false;
            }
            else
            {
                buf_a = read_entire_file(obj_a, &len_a);
                buf_b = read_entire_file(obj_b, &len_b);
                if (buf_a == NULL || buf_b == NULL)
                {
                    fprintf(stderr, "failed reading %s or %s\n", obj_a, obj_b);
                    prep_ok = false;
                }
            }
        }
        else if (strcmp(mode, "touch") == 0 && target == NULL)
        {
            fprintf(stderr, "touch mode requires --target\n");
            prep_ok = false;
        }

        if (prep_ok)
        {
            double* const samples = calloc(reps, sizeof(double));
            FILE* rfp = raw_out != NULL ? fopen(raw_out, "w") : NULL;
            bool ok = true;
            const uint32_t total = warmups + reps;
            for (uint32_t r = 0u; ok && r < total; r += 1u)
            {
                if (strcmp(mode, "touch") == 0)
                {
                    // Ensure strictly advancing mtime (bump by 1ms if needed or set current realtime)
                    struct timespec ts[2];
                    clock_gettime(CLOCK_REALTIME, &ts[0]);
                    ts[0].tv_nsec += (long)(r * 1000000L);
                    while (ts[0].tv_nsec >= 1000000000L)
                    {
                        ts[0].tv_sec += 1;
                        ts[0].tv_nsec -= 1000000000L;
                    }
                    ts[1] = ts[0];
                    if (utimensat(AT_FDCWD, target, ts, 0) != 0)
                    {
                        fprintf(stderr, "utimensat failed: %s\n", strerror(errno));
                        ok = false;
                        break;
                    }
                }
                else if (strcmp(mode, "swap") == 0)
                {
                    const bool use_b = (r & 1u) != 0u;
                    if (!write_in_place(target, use_b ? buf_b : buf_a, use_b ? len_b : len_a))
                    {
                        fprintf(stderr, "write_in_place failed\n");
                        ok = false;
                        break;
                    }
                    struct timespec ts[2];
                    clock_gettime(CLOCK_REALTIME, &ts[0]);
                    ts[0].tv_nsec += (long)((r + 1u) * 1000000L);
                    while (ts[0].tv_nsec >= 1000000000L)
                    {
                        ts[0].tv_sec += 1;
                        ts[0].tv_nsec -= 1000000000L;
                    }
                    ts[1] = ts[0];
                    utimensat(AT_FDCWD, target, ts, 0);
                }

                double dt = 0.0;
                if (!run_cmd_once(argv + cmd_start, envp, &dt))
                {
                    ok = false;
                    break;
                }
                if (r >= warmups)
                {
                    samples[r - warmups] = dt;
                    if (rfp != NULL)
                    {
                        fprintf(rfp, "%s\t%u\t%.6f\n", label, r - warmups, dt);
                    }
                }
            }
            if (rfp != NULL)
            {
                fclose(rfp);
            }
            if (ok)
            {
                qsort(samples, reps, sizeof(double), cmp_double);
                double sum = 0.0;
                for (uint32_t i = 0u; i < reps; i += 1u)
                {
                    sum += samples[i];
                }
                const double med = samples[reps / 2u];
                const double q1 = samples[reps / 4u];
                const double q3 = samples[(reps * 3u) / 4u];
                printf("BENCH\t%s\tmode=%s\treps=%u\tmed_ms=%.4f\tmin_ms=%.4f\tq1_ms=%.4f\tq3_ms=%.4f\tmax_ms=%.4f\tmean_ms=%.4f\n",
                       label, mode, reps, med, samples[0], q1, q3, samples[reps - 1u], sum / (double)reps);
                rc = 0;
            }
            free(samples);
        }
        free(buf_a);
        free(buf_b);
    }
    return rc;
}
