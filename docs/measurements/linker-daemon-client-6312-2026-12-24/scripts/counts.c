// counts.c: PAUSE_MS=N counts ROUNDS DIR OUT NAME... -- LINE...: every round links LINE with every DIR/NAME once, in a new order, on CPU 2, waits on
// another core, and prints the wall time and the counters of the child from its exec: NAME wall_ns and the EVENTS.
#define _GNU_SOURCE
#include <fcntl.h>
#include <linux/perf_event.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <spawn.h>
#include <errno.h>
extern char** environ;
#include <unistd.h>
#define R(e, u) ((uint64_t)(e) | (uint64_t)(u) << 8)
static const struct { const char* name; uint32_t type; uint64_t config; int user; int kernel; } events[] = {
    { "cycles_u", 0, 0, 1, 0 }, { "cycles_k", 0, 0, 0, 1 }, { "insns_u", 0, 1, 1, 0 }, { "insns_k", 0, 1, 0, 1 } };
static const struct { const char* name; uint32_t type; uint64_t config; int user; int kernel; } second[] = {
    { "cycles_u", 0, 0, 1, 0 }, { "bmiss_u", 0, 5, 1, 0 }, { "ic_fill_l2", 4, R(0x82, 0), 1, 0 }, { "ic_fill_sys", 4, R(0x83, 0), 1, 0 } };
#define N 4
int main(int c, char** v)
{
    int rounds = atoi(v[1]), names = 0; const char* dir = v[2]; const char* out = v[3]; char** name = v + 4;
    while (strcmp(name[names], "--") != 0) names += 1;
    char** line = name + names + 1; int words = c - (int)(line - v);
    cpu_set_t two, rest; CPU_ZERO(&two); CPU_SET(2, &two); CPU_ZERO(&rest); CPU_SET(5, &rest);
    sched_setaffinity(0, sizeof rest, &rest);
    int left_out = 0; uint64_t rng = 88172645463325252ull; int order[64]; for (int i = 0; i < names; i += 1) order[i] = i;
    for (int round = 0; round < rounds; round += 1)
    {
        for (int i = names - 1; i > 0; i -= 1) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; int j = (int)(rng % (uint64_t)(i + 1)), t = order[i]; order[i] = order[j]; order[j] = t; }
        // Fresh copies of the executables every ten rounds, in the round's order, as wf_bench --linker makes them.
        for (int i = 0; i < names && round % 10 == 0; i += 1)
        {
            char from[512], to[512]; snprintf(from, sizeof from, "%s.src/%s", dir, name[order[i]]); snprintf(to, sizeof to, "%s/%s", dir, name[order[i]]); unlink(to);
            int in = open(from, O_RDONLY), copy = open(to, O_WRONLY | O_CREAT, 0755); static char b[1 << 20]; ssize_t n; while ((n = read(in, b, sizeof b)) > 0) if (write(copy, b, (size_t)n) != n) return 7; close(in); close(copy);
        }
        for (int i = 0; i < names; i += 1)
        {
            int go[2];
            char path[512]; snprintf(path, sizeof path, "%s/%s", dir, name[order[i]]);
            char* a[256]; a[0] = path; for (int k = 0; k < words; k += 1) a[k + 1] = strcmp(line[k], "@OUT@") == 0 ? (char*)out : line[k];
            a[words + 1] = 0;
            if (round & 1)
            {
                struct timespec w = { 0, atoi(getenv("PAUSE_MS")) * 1000000L }; nanosleep(&w, 0);
                posix_spawn_file_actions_t f; posix_spawn_file_actions_init(&f); posix_spawn_file_actions_addopen(&f, 1, "/dev/null", O_WRONLY, 0); posix_spawn_file_actions_addopen(&f, 2, "/dev/null", O_WRONLY, 0);
                sched_setaffinity(0, sizeof two, &two); struct timespec b, e; pid_t q; clock_gettime(CLOCK_MONOTONIC, &b);
                if (posix_spawn(&q, path, &f, 0, a, environ)) return 8;
                sched_setaffinity(0, sizeof rest, &rest); int z; waitpid(q, &z, 0); clock_gettime(CLOCK_MONOTONIC, &e); posix_spawn_file_actions_destroy(&f); if (z) return 9;
                printf("%s 1 %ld\n", name[order[i]], (e.tv_sec - b.tv_sec) * 1000000000L + e.tv_nsec - b.tv_nsec);
                continue;
            }
            if (pipe(go)) return 2;
            pid_t p = fork();
            if (p == 0)
            {
                sched_setaffinity(0, sizeof two, &two); char x; close(go[1]); if (read(go[0], &x, 1) != 1) _exit(9);
                fcntl(go[0], F_SETFD, FD_CLOEXEC); int n = open("/dev/null", O_WRONLY); dup2(n, 1);
                execv(path, a); _exit(8);
            }
            close(go[0]); int fd[N];
            for (int e = 0; e < N; e += 1)
            {
                struct perf_event_attr a = { .size = sizeof a, .type = round & 1 ? second[e].type : events[e].type, .config = round & 1 ? second[e].config : events[e].config, .disabled = 1, .enable_on_exec = 1, .inherit = 1,
                    .exclude_user = !(round & 1 ? second[e].user : events[e].user), .exclude_kernel = !(round & 1 ? second[e].kernel : events[e].kernel), .read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING };
                fd[e] = (int)syscall(SYS_perf_event_open, &a, p, -1, -1, 0); if (fd[e] < 0) { perror("perf"); return 3; }
            }
            struct timespec pause = { 0, atoi(getenv("PAUSE_MS")) * 1000000L }; nanosleep(&pause, 0);
            struct timespec b, f; clock_gettime(CLOCK_MONOTONIC, &b); if (write(go[1], "x", 1) != 1) return 4; close(go[1]);
            int status; struct rusage u; wait4(p, &status, 0, &u); clock_gettime(CLOCK_MONOTONIC, &f); if (status) { fprintf(stderr, "%s failed %x\n", path, status); return 5; }
            // A sample whose counters weren't counting all the time is left out and counted.
            uint64_t r[N][3]; int shared = 0;
            for (int e = 0; e < N; e += 1) { if (read(fd[e], r[e], 24) != 24) return 6; shared |= r[e][1] != r[e][2]; close(fd[e]); }
            left_out += shared;
            if (!shared)
            {
                printf("%s %d %ld %ld", name[order[i]], round & 1, (f.tv_sec - b.tv_sec) * 1000000000L + f.tv_nsec - b.tv_nsec, u.ru_minflt);
                for (int e = 0; e < N; e += 1) printf(" %lu", r[e][0]);
                putchar('\n');
            }
        }
    }
    fprintf(stderr, "%d samples left out\n", left_out); return 0;
}
