// bench ROUNDS CPU FILE: runs each arm of FILE once a round, the order rotated by one each round, and prints a row a run:
//   round, arm, wall ns, user ns, system ns, cycles:u, cycles:k, instructions:u, minor faults, max RSS KiB, status
// FILE has a line an arm: NAME <tab> DIRECTORY <tab> COMMAND, where && separates commands that run one after the other
// inside one measurement and words are separated by one space. CPU -1 leaves the affinity alone. Output goes to /dev/null.
// Counters are the kernel's (perf_event_open, inherited by threads and children) and start at exec.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/perf_event.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum
{
    MAX_ARMS = 1024,
    MAX_WORDS = 256,
    MAX_STEPS = 8,
};

typedef struct Arm Arm;
struct Arm
{
    char* name;
    char* dir;
    char* words[MAX_STEPS][MAX_WORDS];
    int steps;
};

static Arm arms[MAX_ARMS];

static int counter(pid_t pid, uint64_t config, int user)
{
    struct perf_event_attr a;
    memset(&a, 0, sizeof a);
    a.type = PERF_TYPE_HARDWARE;
    a.size = sizeof a;
    a.config = config;
    a.disabled = 1;
    a.inherit = 1;
    a.enable_on_exec = 1;
    a.exclude_kernel = (unsigned)user;
    a.exclude_user = (unsigned)!user;
    a.exclude_hv = 1;
    return (int)syscall(SYS_perf_event_open, &a, pid, -1, -1, 0);
}

static uint64_t now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        fprintf(stderr, "usage: bench ROUNDS CPU FILE\n");
        return 2;
    }
    int rounds = atoi(argv[1]);
    int cpu = atoi(argv[2]);
    int n = 0;
    FILE* f = fopen(argv[3], "r");
    if (!f)
    {
        perror(argv[3]);
        return 2;
    }
    char* line = NULL;
    size_t cap = 0;
    while (getline(&line, &cap, f) > 0 && n < MAX_ARMS)
    {
        line[strcspn(line, "\n")] = 0;
        if (!line[0] || line[0] == '#')
        {
            continue;
        }
        char* copy = strdup(line);
        Arm* a = &arms[n++];
        a->name = strsep(&copy, "\t");
        a->dir = strsep(&copy, "\t");
        int w = 0;
        for (char* t; copy && (t = strsep(&copy, " "));)
        {
            if (!*t)
            {
                continue;
            }
            if (strcmp(t, "&&") == 0)
            {
                a->words[a->steps++][w] = NULL;
                w = 0;
                continue;
            }
            a->words[a->steps][w++] = t;
        }
        a->words[a->steps++][w] = NULL;
    }
    if (cpu >= 0)
    {
        cpu_set_t s;
        CPU_ZERO(&s);
        CPU_SET(cpu, &s);
        if (sched_setaffinity(0, sizeof s, &s))
        {
            perror("affinity");
            return 2;
        }
    }
    printf("round\tarm\twall_ns\tuser_ns\tsys_ns\tcycles_u\tcycles_k\tinsns_u\tminflt\tmaxrss_kib\tstatus\n");
    for (int r = 0; r < rounds; ++r)
    {
        for (int k = 0; k < n; ++k)
        {
            Arm* a = &arms[(k + r) % n];
            uint64_t c[3] = { 0, 0, 0 };
            uint64_t wall = 0, ut = 0, st = 0, flt = 0;
            long rss = 0;
            int status = 0;
            for (int s = 0; s < a->steps && !status; ++s)
            {
                int gate[2];
                if (pipe2(gate, O_CLOEXEC))
                {
                    perror("pipe");
                    return 2;
                }
                pid_t pid = fork();
                if (pid == 0)
                {
                    char b;
                    int z = open("/dev/null", O_RDWR);
                    dup2(z, 0);
                    dup2(z, 1);
                    dup2(z, 2);
                    if (chdir(a->dir))
                    {
                        _exit(126);
                    }
                    close(gate[1]);
                    if (read(gate[0], &b, 1) != 1)
                    {
                        _exit(125);
                    }
                    execv(a->words[s][0], a->words[s]);
                    _exit(127);
                }
                close(gate[0]);
                int fd[3] = { counter(pid, PERF_COUNT_HW_CPU_CYCLES, 1), counter(pid, PERF_COUNT_HW_CPU_CYCLES, 0),
                              counter(pid, PERF_COUNT_HW_INSTRUCTIONS, 1) };
                uint64_t t0 = now();
                if (write(gate[1], "x", 1) != 1)
                {
                    perror("gate");
                    return 2;
                }
                struct rusage ru;
                int ws;
                while (wait4(pid, &ws, 0, &ru) < 0 && errno == EINTR)
                {
                }
                wall += now() - t0;
                close(gate[1]);
                for (int e = 0; e < 3; ++e)
                {
                    uint64_t v = 0;
                    if (fd[e] >= 0)
                    {
                        if (read(fd[e], &v, 8) == 8)
                        {
                            c[e] += v;
                        }
                        close(fd[e]);
                    }
                }
                ut += (uint64_t)ru.ru_utime.tv_sec * 1000000000u + (uint64_t)ru.ru_utime.tv_usec * 1000u;
                st += (uint64_t)ru.ru_stime.tv_sec * 1000000000u + (uint64_t)ru.ru_stime.tv_usec * 1000u;
                flt += (uint64_t)ru.ru_minflt;
                rss = ru.ru_maxrss > rss ? ru.ru_maxrss : rss;
                status = WIFEXITED(ws) ? WEXITSTATUS(ws) : 128 + WTERMSIG(ws);
            }
            printf("%d\t%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%ld\t%d\n", r, a->name, (unsigned long long)wall,
                   (unsigned long long)ut, (unsigned long long)st, (unsigned long long)c[0], (unsigned long long)c[1],
                   (unsigned long long)c[2], (unsigned long long)flt, rss, status);
            fflush(stdout);
        }
    }
    return 0;
}
