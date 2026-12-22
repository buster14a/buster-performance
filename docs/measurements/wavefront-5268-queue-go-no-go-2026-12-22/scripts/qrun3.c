// qrun.c: interleaved arms, each one or more commands started together; times first spawn to last exit.
//   qrun ROUNDS RAW.tsv ARMFILE...
// An arm file: "@name=N", "@thp=off" (PR_SET_THP_DISABLE before exec), "@cmd=CPU DIR ARGFILE" once a command;
// an ARGFILE holds one argument a line. One uncounted warm-up of every arm, then ROUNDS rounds; the order is
// rotated by round and reversed on odd rounds. Counters are inherited by the children, the launcher's work included.
#define _GNU_SOURCE
#include <fcntl.h>
#include <linux/perf_event.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#define MAXC 16
typedef struct { int cpu; char dir[512]; char** argv; } Cmd;
typedef struct { char name[64]; int thp_off; int n; Cmd c[MAXC]; } Arm;
static void die(const char* w) { perror(w); exit(2); }
static char** args_of(const char* path)
{
    FILE* f = fopen(path, "r"); if (!f) die(path);
    size_t cap = 2048, n = 0, lc = 0; char** v = malloc(cap * sizeof *v); char* l = NULL; ssize_t r;
    while ((r = getline(&l, &lc, f)) > 0) { if (l[r-1] == '\n') l[r-1] = 0; if (n + 2 > cap) { cap *= 2; v = realloc(v, cap * sizeof *v); } v[n++] = strdup(l); }
    v[n] = NULL; fclose(f); return v;
}
static uint64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec; }
static int ctr(uint32_t type, uint64_t cfg, int xk, int xu)
{
    struct perf_event_attr a; memset(&a, 0, sizeof a); a.size = sizeof a; a.type = type; a.config = cfg; a.inherit = 1; a.disabled = 1;
    a.exclude_kernel = (unsigned)xk; a.exclude_user = (unsigned)xu; a.exclude_hv = 1; a.read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
    int fd = (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0); if (fd < 0) die("perf_event_open"); return fd;
}
static int energy(double* scale)
{
    unsigned type = 0, ev = 0; FILE* f = fopen("/sys/bus/event_source/devices/power/type", "r"); if (!f || fscanf(f, "%u", &type) != 1) return -1; fclose(f);
    f = fopen("/sys/bus/event_source/devices/power/events/energy-pkg", "r"); if (!f || fscanf(f, "event=%x", &ev) != 1) return -1; fclose(f);
    f = fopen("/sys/bus/event_source/devices/power/events/energy-pkg.scale", "r"); if (!f || fscanf(f, "%lf", scale) != 1) return -1; fclose(f);
    struct perf_event_attr a; memset(&a, 0, sizeof a); a.size = sizeof a; a.type = type; a.config = ev;
    return (int)syscall(SYS_perf_event_open, &a, -1, 0, -1, 0);
}
int main(int argc, char** argv)
{
    if (argc < 4) return 2;
    int rounds = atoi(argv[1]), na = argc - 3; FILE* out = fopen(argv[2], "w"); if (!out) die(argv[2]);
    Arm* arms = calloc((size_t)na, sizeof *arms);
    for (int i = 0; i < na; i++)
    {
        FILE* f = fopen(argv[3 + i], "r"); if (!f) die(argv[3 + i]); char l[2048];
        while (fgets(l, sizeof l, f))
        {
            l[strcspn(l, "\n")] = 0; Arm* a = &arms[i];
            if (!strncmp(l, "@name=", 6)) snprintf(a->name, sizeof a->name, "%s", l + 6);
            else if (!strcmp(l, "@thp=off")) a->thp_off = 1;
            else if (!strncmp(l, "@cmd=", 5)) { char af[1024]; Cmd* c = &a->c[a->n++]; if (sscanf(l + 5, "%d %511s %1023s", &c->cpu, c->dir, af) != 3) return 2; c->argv = args_of(af); }
        }
        fclose(f);
    }
    int noctr = getenv("QRUN_NOCTR") != NULL; int fds[5] = { -1, -1, -1, -1, -1 }; if (!noctr) { int f5[5] = { ctr(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, 1, 0), ctr(PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, 0, 1),
                   ctr(PERF_TYPE_SOFTWARE, PERF_COUNT_SW_PAGE_FAULTS, 0, 0), ctr(PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, 1, 0), ctr(PERF_TYPE_SOFTWARE, PERF_COUNT_SW_CONTEXT_SWITCHES, 0, 0) }; memcpy(fds, f5, sizeof fds); }
    double es = 0; int ef = energy(&es);
    fprintf(out, "round\tarm\twall_ms\tcyc_u\tcyc_k\tfaults\tins_u\tcpu_ms\tjoules\trunning\tfirst_exit_ms\tcsw\n");
    for (int r = -1; r < rounds; r++) for (int k = 0; k < na; k++)
    {
        int at = r < 0 ? k : (r & 1) ? (na - 1 - k + r) % na : (k + r) % na; Arm* a = &arms[at];
        uint64_t b[5][3], e[5][3], eb = 0, ee = 0;
        memset(b, 0, sizeof b); memset(e, 0, sizeof e); for (int i = 0; i < 5 && !noctr; i++) { if (read(fds[i], b[i], 24) != 24) die("read"); }
        for (int i = 0; i < 5 && !noctr; i++) ioctl(fds[i], PERF_EVENT_IOC_ENABLE, 0);
        if (ef >= 0 && read(ef, &eb, 8) != 8) die("energy");
        struct timespec c0, c1; (void)c0; (void)c1; uint64_t t0 = now(), t1 = 0; pid_t p[MAXC];
        for (int i = 0; i < a->n; i++)
        {
            p[i] = fork();
            if (p[i] == 0)
            {
                cpu_set_t s; CPU_ZERO(&s); CPU_SET(a->c[i].cpu, &s);
                if (sched_setaffinity(0, sizeof s, &s) || (a->thp_off && prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0)) || chdir(a->c[i].dir)) _exit(120);
                execv(a->c[i].argv[0], a->c[i].argv); _exit(127);
            }
        }
        int bad = 0;
        for (int i = 0; i < a->n; i++) { int st; if (wait(&st) < 0) die("wait"); if (st) bad++; if (!i) t1 = now(); }
        uint64_t t2 = now(); if (ef >= 0 && read(ef, &ee, 8) != 8) die("energy");
        for (int i = 0; i < 5 && !noctr; i++) ioctl(fds[i], PERF_EVENT_IOC_DISABLE, 0);
        for (int i = 0; i < 5 && !noctr; i++) if (read(fds[i], e[i], 24) != 24) die("read");
        if (bad) { fprintf(stderr, "%s: %d failed\n", a->name, bad); return 1; }
        double run = 1; for (int i = 0; i < 5; i++) { double en = (double)(e[i][1] - b[i][1]); if (en > 0 && (double)(e[i][2] - b[i][2]) / en < run) run = (double)(e[i][2] - b[i][2]) / en; }
        if (r >= 0) fprintf(out, "%d\t%s\t%.4f\t%llu\t%llu\t%llu\t%llu\t%.4f\t%.5f\t%.4f\t%.4f\t%llu\n", r, a->name, (double)(t2 - t0) / 1e6, (unsigned long long)(e[0][0] - b[0][0]), (unsigned long long)(e[1][0] - b[1][0]),
            (unsigned long long)(e[2][0] - b[2][0]), (unsigned long long)(e[3][0] - b[3][0]), (double)(e[0][1] - b[0][1]) / 1e6, (double)(ee - eb) * es, run, (double)(t1 - t0) / 1e6, (unsigned long long)(e[4][0] - b[4][0]));
    }
    fclose(out); return 0;
}
