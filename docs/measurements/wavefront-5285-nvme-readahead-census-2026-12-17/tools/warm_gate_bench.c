#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/openat2.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>

#ifndef RWF_NOWAIT
#define RWF_NOWAIT 0x00000008
#endif

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static int cmp_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static long do_openat2_cached(const char* path)
{
    struct open_how how;
    memset(&how, 0, sizeof(how));
    how.flags = O_RDONLY;
    how.resolve = RESOLVE_CACHED;
    return syscall(SYS_openat2, AT_FDCWD, path, &how, sizeof(how));
}

int main(int argc, char** argv)
{
    int exit_code = 0;
    if (argc < 3)
    {
        fprintf(stderr, "usage: warm_gate_bench (--verify FILE | --micro ITERS FILE1 [FILE2 ...])\n");
        exit_code = 2;
    }
    else if (strcmp(argv[1], "--verify") == 0)
    {
        const char* path = argv[2];
        uint8_t buf[4096];
        struct iovec iov = { buf, sizeof(buf) };

        // Step 1: Expect cold page cache (caller evicted via POSIX_FADV_DONTNEED + mincore==0).
        // Test openat2(RESOLVE_CACHED) + preadv2(RWF_NOWAIT)
        long fd = do_openat2_cached(path);
        int open_err_cold = (fd < 0) ? errno : 0;
        if (fd < 0)
        {
            fd = openat(AT_FDCWD, path, O_RDONLY);
        }
        if (fd < 0)
        {
            fprintf(stderr, "verify: open failed: %s\n", strerror(errno));
            exit_code = 2;
        }
        else
        {
            errno = 0;
            ssize_t r_cold = preadv2((int)fd, &iov, 1, 0, RWF_NOWAIT);
            int read_err_cold = (r_cold < 0) ? errno : 0;

            // Step 2: Blocking pread to bring page 0 into page cache
            ssize_t r_block = pread((int)fd, buf, sizeof(buf), 0);
            int read_err_block = (r_block < 0) ? errno : 0;

            // Step 3: Now RWF_NOWAIT must succeed on the warm page!
            errno = 0;
            ssize_t r_warm = preadv2((int)fd, &iov, 1, 0, RWF_NOWAIT);
            int read_err_warm = (r_warm < 0) ? errno : 0;
            close((int)fd);

            // Step 4: RESOLVE_CACHED must succeed on warm dentry!
            errno = 0;
            long fd2 = do_openat2_cached(path);
            int open_err_warm = (fd2 < 0) ? errno : 0;
            if (fd2 >= 0)
            {
                close((int)fd2);
            }

            printf("GATE_VERIFY path=%s cold_open_cached_err=%d cold_nowait_ret=%zd cold_nowait_err=%d "
                   "block_ret=%zd block_err=%d warm_nowait_ret=%zd warm_nowait_err=%d warm_open_cached_err=%d\n",
                   path, open_err_cold, r_cold, read_err_cold,
                   r_block, read_err_block, r_warm, read_err_warm, open_err_warm);
            if (r_cold >= 0 || read_err_cold != EAGAIN || r_warm <= 0 || open_err_warm != 0)
            {
                exit_code = 1;
            }
        }
    }
    else if (strcmp(argv[1], "--micro") == 0 && argc >= 4)
    {
        const int iters = atoi(argv[2]);
        const int nfiles = argc - 3;
        char** files = &argv[3];
        uint8_t buf[4096];
        volatile uint8_t sink = 0;

        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(2, &set);
        (void)sched_setaffinity(0, sizeof(set), &set);

        // Warm all files first
        for (int f = 0; f < nfiles; f += 1)
        {
            int fd = open(files[f], O_RDONLY);
            if (fd >= 0)
            {
                ssize_t r = read(fd, buf, sizeof(buf));
                if (r > 0)
                {
                    sink ^= buf[0];
                }
                close(fd);
            }
        }

        uint64_t* samples = (uint64_t*)malloc((size_t)iters * sizeof(uint64_t));
        const char* names[3] = { "stock_openat_pread_4k", "inplace_cached_nowait_4k", "probe_cached_nowait_64b" };

        for (int m = 0; m < 3; m += 1)
        {
            int eagain = 0;
            int errs = 0;
            // Warmup 200 iters
            for (int w = 0; w < 200; w += 1)
            {
                for (int f = 0; f < nfiles; f += 1)
                {
                    long fd = (m == 0) ? openat(AT_FDCWD, files[f], O_RDONLY) : do_openat2_cached(files[f]);
                    if (fd >= 0)
                    {
                        struct iovec iov = { buf, (m == 2) ? 64u : 4096u };
                        ssize_t r = (m == 0) ? pread((int)fd, buf, 4096u, 0) : preadv2((int)fd, &iov, 1, 0, RWF_NOWAIT);
                        if (r > 0)
                        {
                            sink ^= buf[0];
                        }
                        close((int)fd);
                    }
                }
            }

            uint64_t sum = 0;
            for (int it = 0; it < iters; it += 1)
            {
                const uint64_t t0 = now_ns();
                for (int f = 0; f < nfiles; f += 1)
                {
                    long fd = (m == 0) ? openat(AT_FDCWD, files[f], O_RDONLY) : do_openat2_cached(files[f]);
                    if (fd < 0)
                    {
                        if (errno == EAGAIN)
                        {
                            eagain += 1;
                        }
                        else
                        {
                            errs += 1;
                        }
                    }
                    else
                    {
                        struct iovec iov = { buf, (m == 2) ? 64u : 4096u };
                        ssize_t r = (m == 0) ? pread((int)fd, buf, 4096u, 0) : preadv2((int)fd, &iov, 1, 0, RWF_NOWAIT);
                        if (r < 0)
                        {
                            if (errno == EAGAIN)
                            {
                                eagain += 1;
                            }
                            else
                            {
                                errs += 1;
                            }
                        }
                        else if (r > 0)
                        {
                            sink ^= buf[0];
                        }
                        close((int)fd);
                    }
                }
                const uint64_t dt = now_ns() - t0;
                samples[it] = dt;
                sum += dt;
            }
            qsort(samples, (size_t)iters, sizeof(uint64_t), cmp_u64);
            const double med_us = (double)samples[iters / 2] * 1e-3;
            const double p10_us = (double)samples[iters / 10] * 1e-3;
            const double p90_us = (double)samples[(iters * 9) / 10] * 1e-3;
            const double mean_us = ((double)sum / (double)iters) * 1e-3;
            printf("MICRO mode=%s nfiles=%d iters=%d med_us=%.3f mean_us=%.3f p10_us=%.3f p90_us=%.3f per_file_med_us=%.3f eagain=%d errs=%d\n",
                   names[m], nfiles, iters, med_us, mean_us, p10_us, p90_us, med_us / (double)nfiles, eagain, errs);
        }
        free(samples);
        (void)sink;
    }
    else
    {
        exit_code = 2;
    }
    return exit_code;
}
