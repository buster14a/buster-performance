// memfd_parrun.c: 1-core and 8-core physical-core fork+exec harness for #5283 memfd scratch pool floor.
// Usage: memfd_parrun REPS CPU0 NWORKERS WORKER_BIN MODE ZERO_KB SCRATCH_KB THP_ALLOC_KB
// Parent creates NWORKERS pre-faulted anonymous memfds ONCE (poisoned with 0xA5) before the timed loop.
// Each rep forks NWORKERS children pinned to CPU0+i and execs WORKER_BIN with its exclusive slot memfd.
#define _GNU_SOURCE
#include <fcntl.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int cmp_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc >= 9)
    {
        const int reps = atoi(argv[1]);
        const int cpu0 = atoi(argv[2]);
        const int n = atoi(argv[3]);
        const char* const worker = argv[4];
        const char* const mode = argv[5];
        const char* const zero_kb_s = argv[6];
        const char* const scratch_kb_s = argv[7];
        const char* const thp_kb_s = argv[8];
        const size_t total_bytes = ((size_t)strtoull(zero_kb_s, NULL, 10) + (size_t)strtoull(scratch_kb_s, NULL, 10)) << 10;
        const size_t map_sz = (total_bytes + 4095u) & ~(size_t)4095u;
        const int use_memfd = strncmp(mode, "memfd_", 6u) == 0;
        const int thp_off = strncmp(mode, "anon_thp_off", 12u) == 0;

        int fds[32];
        char fd_strs[32][16];
        for (int i = 0; i < n; i += 1)
        {
            fds[i] = -1;
            fd_strs[i][0] = '\0';
        }

        if (use_memfd)
        {
            for (int i = 0; i < n; i += 1)
            {
                char name[32];
                snprintf(name, sizeof(name), "wf_scratch_%d", i);
                const int fd = (int)syscall(SYS_memfd_create, name, 0u);
                if (fd < 0 || ftruncate(fd, (off_t)map_sz) != 0)
                {
                    perror("memfd_create/ftruncate");
                    return 1;
                }
                // Pre-fault every page ONCE in parent and poison with 0xA5
                void* const p = mmap(NULL, map_sz, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                if (p == MAP_FAILED)
                {
                    perror("parent mmap memfd");
                    return 1;
                }
                memset(p, 0xA5, map_sz);
                munmap(p, map_sz);
                fds[i] = fd;
                snprintf(fd_strs[i], sizeof(fd_strs[i]), "%d", fd);
            }
        }

        uint64_t* const samples = (uint64_t*)calloc((size_t)reps, sizeof(uint64_t));
        double user_s = 0.0;
        double sys_s = 0.0;
        long rss_sum_kb = 0;
        long minflt_sum = 0;

        for (int r = -1; r < reps; r += 1)
        {
            struct timespec t0, t1;
            struct rusage ru0, ru1;
            getrusage(RUSAGE_CHILDREN, &ru0);
            clock_gettime(CLOCK_MONOTONIC, &t0);
            for (int i = 0; i < n; i += 1)
            {
                const pid_t pid = fork();
                if (pid == 0)
                {
                    cpu_set_t set;
                    CPU_ZERO(&set);
                    CPU_SET(cpu0 + i, &set);
                    if (sched_setaffinity(0, sizeof(set), &set) != 0) _exit(125);
                    if (thp_off && prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) != 0) _exit(124);
                    // Close other workers' memfds so child only inherits its own slot
                    if (use_memfd)
                    {
                        for (int j = 0; j < n; j += 1)
                        {
                            if (j != i && fds[j] >= 0) { close(fds[j]); }
                        }
                    }
                    char* cargv[7];
                    cargv[0] = (char*)worker;
                    cargv[1] = (char*)mode;
                    cargv[2] = (char*)zero_kb_s;
                    cargv[3] = (char*)scratch_kb_s;
                    cargv[4] = (char*)thp_kb_s;
                    cargv[5] = use_memfd ? fd_strs[i] : NULL;
                    cargv[6] = NULL;
                    execv(worker, cargv);
                    _exit(127);
                }
            }
            int bad = 0;
            for (int i = 0; i < n; i += 1)
            {
                int st = 0;
                struct rusage cru;
                (void)wait4(-1, &st, 0, &cru);
                if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) bad += 1;
                if (r == 0)
                {
                    rss_sum_kb += cru.ru_maxrss;
                    minflt_sum += cru.ru_minflt;
                }
            }
            clock_gettime(CLOCK_MONOTONIC, &t1);
            getrusage(RUSAGE_CHILDREN, &ru1);
            if (bad != 0)
            {
                fprintf(stderr, "%d children failed in mode=%s\n", bad, mode);
                return 1;
            }
            if (r >= 0)
            {
                samples[r] = (uint64_t)(t1.tv_sec - t0.tv_sec) * UINT64_C(1000000000) +
                             (uint64_t)t1.tv_nsec - (uint64_t)t0.tv_nsec;
                user_s += (double)(ru1.ru_utime.tv_sec - ru0.ru_utime.tv_sec) +
                          (double)(ru1.ru_utime.tv_usec - ru0.ru_utime.tv_usec) / 1e6;
                sys_s += (double)(ru1.ru_stime.tv_sec - ru0.ru_stime.tv_sec) +
                         (double)(ru1.ru_stime.tv_usec - ru0.ru_stime.tv_usec) / 1e6;
            }
        }

        qsort(samples, (size_t)reps, sizeof(uint64_t), cmp_u64);
        printf("mode=%s n=%d cpu0=%d zero_kb=%s scratch_kb=%s thp_kb=%s | wall_med_ms=%.3f min=%.3f max=%.3f | cpu_ms=%.2f (u=%.2f s=%.2f) | rss_sum_mb=%.1f | r0_minflt=%ld\n",
               mode, n, cpu0, zero_kb_s, scratch_kb_s, thp_kb_s,
               (double)samples[reps / 2] / 1e6, (double)samples[0] / 1e6, (double)samples[reps - 1] / 1e6,
               (user_s + sys_s) * 1e3 / reps, user_s * 1e3 / reps, sys_s * 1e3 / reps,
               (double)rss_sum_kb / 1024.0, minflt_sum);

        for (int i = 0; i < n; i += 1)
        {
            if (fds[i] >= 0) { close(fds[i]); }
        }
        free(samples);
        rc = 0;
    }
    return rc;
}
