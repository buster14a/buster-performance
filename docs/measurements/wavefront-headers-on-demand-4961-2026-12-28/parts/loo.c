// loo ARGDIR ROUNDS REPS CPU CORPUS[,CORPUS...] ARM=PATH[,PATH...]...
// Whole cold processes of several compilers in turn on one CPU. Each round and corpus starts with a process that isn't noted, since it finds the
// inputs cold. CORPUS:N compiles each Nth of its units in a process of its own and notes the sums. Then the arms run in a random order, each with a random one of its file copies, all of them equally often. A line for each
// process: corpus round arm copy wall_ns cycles:u cycles:k instructions:u branch-misses:u l1i-misses:u faults
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
typedef struct { char** v; int n; } List;
static List load(const char* d, const char* c, const char* e)
{
    char p[4096]; snprintf(p, sizeof p, "%s/%s.%s", d, c, e);
    int fd = open(p, O_RDONLY); struct stat st; if (fd < 0 || fstat(fd, &st)) { perror(p); exit(2); }
    char* b = malloc(st.st_size + 1); if (read(fd, b, st.st_size) != st.st_size) exit(2); b[st.st_size] = 0; close(fd);
    List l = {0}; for (off_t i = 0; i < st.st_size;) { l.v = realloc(l.v, (l.n + 2) * sizeof(char*)); l.v[l.n++] = b + i; i += strlen(b + i) + 1; } if (l.v) l.v[l.n] = 0; return l;
}
static uint64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC_RAW, &t); return t.tv_sec * 1000000000ull + t.tv_nsec; }
static int counter(pid_t pid, uint32_t type, uint64_t config, int user, int kernel, int group)
{
    struct perf_event_attr a; memset(&a, 0, sizeof a); a.size = sizeof a; a.type = type; a.config = config; a.exclude_user = !user; a.exclude_kernel = !kernel; a.exclude_hv = 1;
    a.disabled = group < 0; a.enable_on_exec = group < 0; a.inherit = 0;
    int fd = (int)syscall(SYS_perf_event_open, &a, pid, -1, group, PERF_FLAG_FD_CLOEXEC); return fd;
}
extern char** environ;
int main(int c, char** a)
{
    if (c < 7) return 2;
    const char* dir = a[1]; int rounds = atoi(a[2]), reps = atoi(a[3]), cpu = atoi(a[4]); int arms = c - 6;
    char* names[64]; char* copies[64][64]; int counts[64];
    for (int i = 0; i < arms; i++) { char* s = a[6 + i]; char* eq = strchr(s, '='); *eq = 0; names[i] = s; counts[i] = 0; for (char* p = strtok(eq + 1, ","); p; p = strtok(0, ",")) copies[i][counts[i]++] = p; }
    cpu_set_t set; CPU_ZERO(&set); CPU_SET(cpu, &set); if (sched_setaffinity(0, sizeof set, &set)) perror("affinity");
    char* corpora[16]; int n = 0; for (char* p = strtok(a[5], ","); p; p = strtok(0, ",")) corpora[n++] = p;
    char start[4096]; if (!getcwd(start, sizeof start)) return 2;
    static List fl[16], un[16]; static char cwd[16][4096]; char*** av[16]; int runs[16];
    for (int k = 0; k < n; k++)
    {
        char* colon = strchr(corpora[k], ':'); int step = 0; if (colon) { step = atoi(colon + 1); *colon = 0; }
        fl[k] = load(dir, corpora[k], "flags"); un[k] = load(dir, corpora[k], "units"); char p[4096]; snprintf(p, sizeof p, "%s/%s.cwd", dir, corpora[k]); if (colon) *colon = ':';
        FILE* f = fopen(p, "r"); if (f) { if (!fgets(cwd[k], sizeof cwd[k], f)) cwd[k][0] = 0; fclose(f); }
        runs[k] = step ? (un[k].n + step - 1) / step : 1; av[k] = calloc(runs[k], sizeof(char**));
        for (int x = 0; x < runs[k]; x++)
        {
            char** v = av[k][x] = calloc(fl[k].n + un[k].n + 2, sizeof(char*)); int m = 1; for (int i = 0; i < fl[k].n; i++) v[m++] = fl[k].v[i];
            if (step) v[m++] = un[k].v[x * step]; else for (int i = 0; i < un[k].n; i++) v[m++] = un[k].v[i];
        }
    }
    int null = open("/dev/null", O_WRONLY | O_CLOEXEC);
    const char* limit = getenv("LOO_SECONDS"); const uint64_t end = now() + (limit ? strtoull(limit, 0, 10) : 1000000) * 1000000000ull;
    static uint32_t bag[64][16][64]; static int left[64][16]; uint64_t seed = getenv("LOO_SEED") ? strtoull(getenv("LOO_SEED"), 0, 10) : 88172645463325252ull;
    #define RND(n) (seed ^= seed << 13, seed ^= seed >> 7, seed ^= seed << 17, (int)((seed >> 32) * (uint64_t)(n) >> 32))
    for (int r = 0; r < rounds && now() < end; r++) for (int k = 0; k < n; k++) for (int q = 0; q < reps; q++)
    { int order[65]; for (int i = 0; i < arms; i++) order[i] = i; for (int i = arms - 1; i > 0; i--) { int j = RND(i + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
      const int warm = q == 0 ? 1 : 0;
      for (int i = -warm; i < arms; i++)
      {
        const int arm = i < 0 ? RND(arms) : order[i]; if (left[arm][k] == 0) { for (int j = 0; j < counts[arm]; j++) bag[arm][k][j] = j; left[arm][k] = counts[arm]; }
        const int at = RND(left[arm][k]); const int copy = bag[arm][k][at]; if (i >= 0) bag[arm][k][at] = bag[arm][k][--left[arm][k]];
        uint64_t v[5] = {0}, wall = 0; long faults = 0;
        for (int x = 0; x < runs[k]; x++)
        {
            av[k][x][0] = copies[arm][copy]; int go[2]; if (pipe2(go, O_CLOEXEC)) return 2;
        pid_t pid = fork();
        if (pid == 0)
        {
            char b; close(go[1]); if (read(go[0], &b, 1) != 1) _exit(9); if (cwd[k][0] && chdir(cwd[k])) _exit(8); dup2(null, 1); execve(av[k][x][0], av[k][x], environ); _exit(7);
        }
        int g = counter(pid, PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, 1, 0, -1), f1 = counter(pid, PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, 0, 1, g);
        int f2 = counter(pid, PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, 1, 0, g), f3 = counter(pid, PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, 1, 0, g);
        int f4 = counter(pid, PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1I | PERF_COUNT_HW_CACHE_OP_READ << 8 | PERF_COUNT_HW_CACHE_RESULT_MISS << 16, 1, 0, g);
        uint64_t t0 = now(); if (write(go[1], "x", 1) != 1) return 2; int st; struct rusage u; wait4(pid, &st, 0, &u); uint64_t t1 = now();
        uint64_t w[5] = {0}; int fds[5] = { g, f1, f2, f3, f4 }; for (int j = 0; j < 5; j++) { if (read(fds[j], &w[j], 8) == 8) v[j] += w[j]; } for (int j = 0; j < 5; j++) close(fds[j]);
        close(go[0]); close(go[1]);
        if (!WIFEXITED(st) || WEXITSTATUS(st)) { fprintf(stderr, "%s %s: status %x\n", names[arm], corpora[k], st); return 1; }
            wall += t1 - t0; faults += u.ru_minflt;
        }
        if (i >= 0) printf("%s %d %s %d %llu %llu %llu %llu %llu %llu %ld\n", corpora[k], r, names[arm], copy, (unsigned long long)wall, (unsigned long long)v[0], (unsigned long long)v[1], (unsigned long long)v[2], (unsigned long long)v[3], (unsigned long long)v[4], faults);
    } }
    return 0;
}
