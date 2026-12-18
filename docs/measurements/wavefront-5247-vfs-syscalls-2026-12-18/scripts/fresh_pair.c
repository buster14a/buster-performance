// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Paired fresh-dir benchmark helper for #5247: identical sched_setaffinity,
// SMT-sibling /proc/stat check, CLOCK_MONOTONIC_RAW + posix_spawn + wait4,
// and --repeat 2 after-self / after-other summary as tools/wavefront/wf_bench.c,
// creating a fresh empty output dir before timing and removing it after timing.
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <sched.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

static uint64_t now_ns(void)
{
    struct timespec ts;
    (void)clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static int cmp_u64(const void* a, const void* b)
{
    const uint64_t va = *(const uint64_t*)a, vb = *(const uint64_t*)b;
    return (va < vb) ? -1 : (va > vb ? 1 : 0);
}

static bool pin_cpu(int cpu, char* sib_info, size_t sib_cap, int* sibling)
{
    bool ok = false;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof(set), &set) == 0)
    {
        *sibling = -1;
        snprintf(sib_info, sib_cap, "unknown");
        char path[128];
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/topology/thread_siblings_list", cpu);
        FILE* f = fopen(path, "r");
        if (f != NULL)
        {
            if (fgets(sib_info, (int)sib_cap, f) != NULL)
            {
                size_t n = strlen(sib_info);
                while (n > 0u && (sib_info[n - 1u] == '\n' || sib_info[n - 1u] == '\r'))
                {
                    sib_info[--n] = '\0';
                }
                const char* q = sib_info;
                while (*q != '\0')
                {
                    char* end = NULL;
                    const long v = strtol(q, &end, 10);
                    if (end == q)
                    {
                        break;
                    }
                    if (v != cpu)
                    {
                        *sibling = (int)v;
                    }
                    q = (*end == ',' || *end == '-') ? end + 1 : end;
                }
            }
            fclose(f);
        }
        ok = true;
    }
    return ok;
}

static bool cpu_jiffies(int cpu, uint64_t* busy, uint64_t* total)
{
    bool found = false;
    *busy = 0u;
    *total = 0u;
    FILE* f = fopen("/proc/stat", "r");
    if (f != NULL)
    {
        char line[512];
        char want[32];
        snprintf(want, sizeof(want), "cpu%d ", cpu);
        while (!found && fgets(line, sizeof(line), f) != NULL)
        {
            if (strncmp(line, want, strlen(want)) == 0)
            {
                unsigned long long v[8] = { 0 };
                const int n = sscanf(line + strlen(want), "%llu %llu %llu %llu %llu %llu %llu %llu",
                                     &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]);
                if (n >= 4)
                {
                    for (int i = 0; i < 8; i += 1)
                    {
                        *total += v[i];
                    }
                    *busy = *total - v[3] - v[4];
                    found = true;
                }
            }
        }
        fclose(f);
    }
    return found;
}

static void rm_dir_flat(const char* dir)
{
    DIR* const d = opendir(dir);
    if (d != NULL)
    {
        const int dfd = dirfd(d);
        struct dirent* de = NULL;
        while ((de = readdir(d)) != NULL)
        {
            if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0)
            {
                (void)unlinkat(dfd, de->d_name, 0);
            }
        }
        closedir(d);
    }
    (void)rmdir(dir);
}

static bool run_once(char* const* argv, uint64_t* wall_ns, long* faults, long* rss_kb)
{
    bool ok = false;
    pid_t pid = 0;
    const uint64_t t0 = now_ns();
    if (posix_spawnp(&pid, argv[0], NULL, NULL, argv, environ) == 0)
    {
        int st = 0;
        struct rusage ru;
        while (wait4(pid, &st, 0, &ru) < 0)
        {
            if (errno != EINTR)
            {
                break;
            }
        }
        const uint64_t t1 = now_ns();
        if (WIFEXITED(st) && WEXITSTATUS(st) == 0)
        {
            *wall_ns = t1 - t0;
            *faults = ru.ru_minflt + ru.ru_majflt;
            *rss_kb = ru.ru_maxrss;
            ok = true;
        }
    }
    return ok;
}

static uint64_t median_u64(uint64_t* arr, int n)
{
    uint64_t res = 0u;
    if (n > 0)
    {
        qsort(arr, (size_t)n, sizeof(uint64_t), cmp_u64);
        res = (n & 1) ? arr[n / 2] : ((arr[n / 2 - 1] + arr[n / 2]) / 2u);
    }
    return res;
}

int main(int argc, char** argv)
{
    int cpu = 2;
    int reps = 21;
    int repeat = 2;
    uint64_t bytes = 0u;
    const char* shm_root = "/dev/shm/wf5247_fresh";
    const char* raw_path = NULL;
    const char* fixed_cwd = NULL;
    int cmd_idx = -1;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--cpu") == 0 && i + 1 < argc) { cpu = atoi(argv[++i]); }
        else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc) { reps = atoi(argv[++i]); }
        else if (strcmp(argv[i], "--repeat") == 0 && i + 1 < argc) { repeat = atoi(argv[++i]); }
        else if (strcmp(argv[i], "--bytes") == 0 && i + 1 < argc) { bytes = strtoull(argv[++i], NULL, 10); }
        else if (strcmp(argv[i], "--shm") == 0 && i + 1 < argc) { shm_root = argv[++i]; }
        else if (strcmp(argv[i], "--raw") == 0 && i + 1 < argc) { raw_path = argv[++i]; }
        else if (strcmp(argv[i], "-C") == 0 && i + 1 < argc) { fixed_cwd = argv[++i]; }
        else if (strcmp(argv[i], "--") == 0) { cmd_idx = i + 1; break; }
    }
    if (cmd_idx < 0 || cmd_idx >= argc)
    {
        fprintf(stderr, "usage: fresh_pair [--cpu N] [--reps N] [--repeat K] [--bytes B] [--shm DIR] [--raw FILE] [-C CWD] -- LABEL cmd... ::: LABEL cmd...\n");
        return 2;
    }
    int sep = -1;
    for (int i = cmd_idx; i < argc; i += 1)
    {
        if (strcmp(argv[i], ":::") == 0) { sep = i; break; }
    }
    if (sep < 0 || sep <= cmd_idx + 1 || sep + 2 >= argc)
    {
        fprintf(stderr, "fresh_pair: need exactly 2 arms separated by :::\n");
        return 2;
    }
    const char* labels[2] = { argv[cmd_idx], argv[sep + 1] };
    char* const* arm_av[2] = { argv + cmd_idx + 1, argv + sep + 2 };
    int arm_ac[2] = { sep - (cmd_idx + 1), argc - (sep + 2) };
    argv[sep] = NULL;

    char sib_info[64];
    int sibling = -1;
    if (!pin_cpu(cpu, sib_info, sizeof(sib_info), &sibling))
    {
        perror("sched_setaffinity");
        return 1;
    }
    (void)mkdir(shm_root, 0755);
    FILE* raw = raw_path != NULL ? fopen(raw_path, "w") : NULL;
    if (raw_path != NULL && raw == NULL)
    {
        perror("fopen raw");
        return 1;
    }

    uint64_t self_ns[2][256];
    uint64_t other_ns[2][256];
    int self_n[2] = { 0, 0 };
    int other_n[2] = { 0, 0 };
    uint64_t b0 = 0u, t0 = 0u, b1 = 0u, t1 = 0u;
    if (sibling >= 0) { (void)cpu_jiffies(sibling, &b0, &t0); }

    int prev_arm = -1;
    int seq = 0;
    for (int r = 0; r <= reps; r += 1)
    {
        const int first_arm = (r & 1);
        const int order[2] = { first_arm, 1 - first_arm };
        for (int oi = 0; oi < 2; oi += 1)
        {
            const int arm = order[oi];
            for (int k = 0; k < repeat; k += 1)
            {
                char run_dir[512];
                char out_file[560];
                snprintf(run_dir, sizeof(run_dir), "%s/r%d", shm_root, seq++);
                snprintf(out_file, sizeof(out_file), "%s/out.o", run_dir);
                rm_dir_flat(run_dir);
                if (mkdir(run_dir, 0755) != 0)
                {
                    perror("mkdir run_dir");
                    return 1;
                }
                if (chdir(fixed_cwd != NULL ? fixed_cwd : run_dir) != 0)
                {
                    perror("chdir");
                    return 1;
                }
                char* sub_av[2048];
                const int ac = arm_ac[arm];
                if (ac >= 2047) { fprintf(stderr, "too many args\n"); return 1; }
                for (int j = 0; j < ac; j += 1)
                {
                    sub_av[j] = strcmp(arm_av[arm][j], "@OUT@") == 0 ? out_file : arm_av[arm][j];
                }
                sub_av[ac] = NULL;
                uint64_t wns = 0u;
                long flt = 0;
                long rss = 0;
                const bool ok = run_once(sub_av, &wns, &flt, &rss);
                (void)chdir("/tmp");
                rm_dir_flat(run_dir);
                if (!ok)
                {
                    fprintf(stderr, "fresh_pair: arm %s failed at round %d\n", labels[arm], r);
                    return 1;
                }
                const char* state = (r == 0) ? "warmup" : (prev_arm == arm ? "self" : "other");
                if (raw != NULL)
                {
                    fprintf(raw, "sample round=%d arm=%s prev=%s state=%s wall_ns=%llu faults=%ld rss_kb=%ld\n",
                            r, labels[arm], prev_arm < 0 ? "none" : labels[prev_arm], state,
                            (unsigned long long)wns, flt, rss);
                }
                if (r > 0)
                {
                    if (prev_arm == arm && self_n[arm] < 256)
                    {
                        self_ns[arm][self_n[arm]++] = wns;
                    }
                    else if (prev_arm != arm && other_n[arm] < 256)
                    {
                        other_ns[arm][other_n[arm]++] = wns;
                    }
                }
                prev_arm = arm;
            }
        }
    }
    double sib_pct = 0.0;
    if (sibling >= 0 && cpu_jiffies(sibling, &b1, &t1) && t1 > t0)
    {
        sib_pct = 100.0 * (double)(b1 - b0) / (double)(t1 - t0);
    }
    if (raw != NULL) { fclose(raw); }

    uint64_t ms[2], mo[2];
    for (int a = 0; a < 2; a += 1)
    {
        ms[a] = median_u64(self_ns[a], self_n[a]);
        mo[a] = median_u64(other_ns[a], other_n[a]);
    }
    printf("pair_fresh | cpu=%d(sib=%s, busy %.2f%%) | reps=%d repeat=%d\n", cpu, sib_info, sib_pct, reps, repeat);
    for (int a = 0; a < 2; a += 1)
    {
        const double sm = (double)ms[a] * 1e-6;
        const double om = (double)mo[a] * 1e-6;
        const double sg = (bytes > 0u && sm > 0.0) ? ((double)bytes / (sm * 1e6)) : 0.0;
        printf("  %-8s | after_self=%7.3f ms (n=%d, %.3f GB/s, ratio=%.4fx) | after_other=%7.3f ms (n=%d, ratio=%.4fx)\n",
               labels[a], sm, self_n[a], sg, a == 0 ? 1.0 : (double)ms[a] / (double)ms[0],
               om, other_n[a], a == 0 ? 1.0 : (double)mo[a] / (double)mo[0]);
    }
    return sib_pct <= 2.0 ? 0 : 3;
}
