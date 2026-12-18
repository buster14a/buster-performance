#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

typedef struct JobCmd
{
    char* cwd;
    char** argv;
    size_t argc;
} JobCmd;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static int cmp_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static void set_cpu_single(int cpu)
{
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0)
    {
        perror("sched_setaffinity");
        exit(1);
    }
}

static void set_cpu_list(const int* cpus, int ncpus)
{
    cpu_set_t set;
    CPU_ZERO(&set);
    for (int i = 0; i < ncpus; i += 1)
    {
        CPU_SET(cpus[i], &set);
    }
    if (sched_setaffinity(0, sizeof(set), &set) != 0)
    {
        perror("sched_setaffinity");
        exit(1);
    }
}

static int parse_cpus(const char* spec, int* out, int max_out)
{
    int n = 0;
    const char* p = spec;
    while (*p != '\0' && n < max_out)
    {
        char* end = NULL;
        long a = strtol(p, &end, 10);
        if (end == p)
        {
            break;
        }
        if (*end == '-')
        {
            long b = strtol(end + 1, &end, 10);
            for (long c = a; c <= b && n < max_out; c += 1)
            {
                out[n++] = (int)c;
            }
        }
        else
        {
            out[n++] = (int)a;
        }
        p = (*end == ',') ? (end + 1) : end;
    }
    return n;
}

static JobCmd* load_cmds(const char* path, size_t* out_count)
{
    FILE* f = fopen(path, "r");
    if (f == NULL)
    {
        perror(path);
        exit(1);
    }
    size_t cap = 64u;
    size_t count = 0u;
    JobCmd* list = calloc(cap, sizeof(JobCmd));
    char* line = NULL;
    size_t lcap = 0u;
    ssize_t r;
    while ((r = getline(&line, &lcap, f)) > 0)
    {
        while (r > 0 && (line[r - 1] == '\n' || line[r - 1] == '\r'))
        {
            line[--r] = '\0';
        }
        if (r == 0 || line[0] == '#')
        {
            continue;
        }
        if (count == cap)
        {
            cap *= 2u;
            list = realloc(list, cap * sizeof(JobCmd));
        }
        size_t acap = 32u;
        size_t argc = 0u;
        char** argv = malloc(acap * sizeof(char*));
        char* cwd = NULL;
        char* tok = line;
        int field = 0;
        for (;;)
        {
            char* tab = strchr(tok, '\t');
            if (tab != NULL)
            {
                *tab = '\0';
            }
            if (field == 0)
            {
                cwd = strdup(tok);
            }
            else
            {
                if (argc + 2u > acap)
                {
                    acap *= 2u;
                    argv = realloc(argv, acap * sizeof(char*));
                }
                argv[argc++] = strdup(tok);
            }
            field += 1;
            if (tab == NULL)
            {
                break;
            }
            tok = tab + 1;
        }
        argv[argc] = NULL;
        list[count].cwd = cwd;
        list[count].argv = argv;
        list[count].argc = argc;
        count += 1u;
    }
    free(line);
    fclose(f);
    *out_count = count;
    return list;
}

static bool run_pass(const JobCmd* cmds, size_t ncmds, int jobs, const int* cpus, int ncpus, bool pin_slots,
                     uint64_t* wall_ns_out, long* minflt_out, double* user_ms_out, double* sys_ms_out)
{
    pid_t* pids = calloc((size_t)jobs, sizeof(pid_t));
    int* slot_cpu = calloc((size_t)jobs, sizeof(int));
    for (int s = 0; s < jobs; s += 1)
    {
        pids[s] = -1;
        slot_cpu[s] = cpus[s % ncpus];
    }

    struct rusage ru0;
    struct rusage ru1;
    getrusage(RUSAGE_CHILDREN, &ru0);
    const uint64_t t0 = now_ns();

    size_t next = 0u;
    int inflight = 0;
    bool ok = true;

    while ((next < ncmds || inflight > 0) && ok)
    {
        while (inflight < jobs && next < ncmds && ok)
        {
            int slot = -1;
            for (int s = 0; s < jobs; s += 1)
            {
                if (pids[s] < 0)
                {
                    slot = s;
                    break;
                }
            }
            if (slot < 0)
            {
                break;
            }
            if (pin_slots)
            {
                set_cpu_single(slot_cpu[slot]);
            }
            posix_spawn_file_actions_t fa;
            posix_spawn_file_actions_init(&fa);
            const JobCmd* c = &cmds[next];
            if (c->cwd != NULL && c->cwd[0] != '\0' && strcmp(c->cwd, ".") != 0)
            {
                posix_spawn_file_actions_addchdir_np(&fa, c->cwd);
            }
            pid_t pid = -1;
            const int rc = posix_spawn(&pid, c->argv[0], &fa, NULL, c->argv, environ);
            posix_spawn_file_actions_destroy(&fa);
            if (rc != 0)
            {
                fprintf(stderr, "jobrunner: posix_spawn failed for %s: %s\n", c->argv[0], strerror(rc));
                ok = false;
                break;
            }
            pids[slot] = pid;
            inflight += 1;
            next += 1u;
        }
        if (pin_slots && ncpus > 1)
        {
            set_cpu_list(cpus, ncpus);
        }
        if (inflight > 0)
        {
            int status = 0;
            pid_t done = -1;
            do
            {
                done = waitpid(-1, &status, 0);
            }
            while (done < 0 && errno == EINTR);
            if (done < 0)
            {
                perror("waitpid");
                ok = false;
                break;
            }
            for (int s = 0; s < jobs; s += 1)
            {
                if (pids[s] == done)
                {
                    pids[s] = -1;
                    inflight -= 1;
                    break;
                }
            }
            if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
            {
                fprintf(stderr, "jobrunner: child pid=%d failed status=0x%x\n", (int)done, status);
                ok = false;
            }
        }
    }

    while (inflight > 0)
    {
        int status = 0;
        pid_t done = waitpid(-1, &status, 0);
        if (done <= 0)
        {
            break;
        }
        inflight -= 1;
    }

    const uint64_t t1 = now_ns();
    getrusage(RUSAGE_CHILDREN, &ru1);
    *wall_ns_out = t1 - t0;
    *minflt_out = ru1.ru_minflt - ru0.ru_minflt;
    *user_ms_out = ((double)(ru1.ru_utime.tv_sec - ru0.ru_utime.tv_sec) * 1e3) +
                   ((double)(ru1.ru_utime.tv_usec - ru0.ru_utime.tv_usec) * 1e-3);
    *sys_ms_out = ((double)(ru1.ru_stime.tv_sec - ru0.ru_stime.tv_sec) * 1e3) +
                  ((double)(ru1.ru_stime.tv_usec - ru0.ru_stime.tv_usec) * 1e-3);
    free(pids);
    free(slot_cpu);
    return ok;
}

int main(int argc, char** argv)
{
    int jobs = 1;
    int reps = 5;
    int warmup = 1;
    bool thp_off = false;
    bool pin_slots = true;
    const char* cpu_spec = "2";
    const char* cmd_file = NULL;
    const char* label = "run";

    for (int i = 1; i < argc; i += 1)
    {
        if ((strcmp(argv[i], "-j") == 0 || strcmp(argv[i], "--jobs") == 0) && i + 1 < argc)
        {
            jobs = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc)
        {
            reps = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--warmup") == 0 && i + 1 < argc)
        {
            warmup = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--cpus") == 0 && i + 1 < argc)
        {
            cpu_spec = argv[++i];
        }
        else if (strcmp(argv[i], "--thp-off") == 0)
        {
            thp_off = true;
        }
        else if (strcmp(argv[i], "--no-pin-slots") == 0)
        {
            pin_slots = false;
        }
        else if (strcmp(argv[i], "--label") == 0 && i + 1 < argc)
        {
            label = argv[++i];
        }
        else if (strcmp(argv[i], "--cmd-file") == 0 && i + 1 < argc)
        {
            cmd_file = argv[++i];
        }
    }

    if (cmd_file == NULL || jobs < 1 || reps < 1)
    {
        fprintf(stderr, "usage: jobrunner --cmd-file FILE [-j N] [--cpus 2|0-7] [--reps R] [--warmup W] [--thp-off] [--label TAG]\n");
        return 2;
    }

    int cpus[64];
    const int ncpus = parse_cpus(cpu_spec, cpus, 64);
    if (ncpus < 1)
    {
        fprintf(stderr, "jobrunner: invalid --cpus %s\n", cpu_spec);
        return 2;
    }
    set_cpu_list(cpus, ncpus);
    if (thp_off)
    {
        if (prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) != 0)
        {
            perror("prctl(PR_SET_THP_DISABLE)");
            return 1;
        }
    }

    size_t ncmds = 0u;
    JobCmd* cmds = load_cmds(cmd_file, &ncmds);
    if (ncmds == 0u)
    {
        fprintf(stderr, "jobrunner: empty cmd file %s\n", cmd_file);
        return 2;
    }

    for (int w = 0; w < warmup; w += 1)
    {
        uint64_t wns = 0u;
        long mf = 0;
        double ums = 0.0;
        double sms = 0.0;
        if (!run_pass(cmds, ncmds, jobs, cpus, ncpus, pin_slots, &wns, &mf, &ums, &sms))
        {
            return 1;
        }
        printf("WARMUP\t%s\tw=%d\twall_ms=%.4f\tminflt=%ld\tuser_ms=%.3f\tsys_ms=%.3f\n",
               label, w, (double)wns * 1e-6, mf, ums, sms);
        fflush(stdout);
    }

    uint64_t* wall = calloc((size_t)reps, sizeof(uint64_t));
    long* minflts = calloc((size_t)reps, sizeof(long));
    double user_sum = 0.0;
    double sys_sum = 0.0;
    long mf_sum = 0;

    for (int r = 0; r < reps; r += 1)
    {
        double ums = 0.0;
        double sms = 0.0;
        if (!run_pass(cmds, ncmds, jobs, cpus, ncpus, pin_slots, &wall[r], &minflts[r], &ums, &sms))
        {
            return 1;
        }
        user_sum += ums;
        sys_sum += sms;
        mf_sum += minflts[r];
        printf("SAMPLE\t%s\tr=%d\twall_ms=%.4f\tminflt=%ld\tuser_ms=%.3f\tsys_ms=%.3f\n",
               label, r, (double)wall[r] * 1e-6, minflts[r], ums, sms);
        fflush(stdout);
    }

    qsort(wall, (size_t)reps, sizeof(uint64_t), cmp_u64);
    const uint64_t med = wall[reps / 2];
    const uint64_t p25 = wall[reps / 4];
    const uint64_t p75 = wall[(reps * 3) / 4];
    printf("SUMMARY\t%s\tcmds=%zu\tjobs=%d\tthp=%s\treps=%d\tmed_ms=%.4f\tp25_ms=%.4f\tp75_ms=%.4f\tmin_ms=%.4f\tmax_ms=%.4f\tavg_minflt=%.1f\tavg_user_ms=%.3f\tavg_sys_ms=%.3f\n",
           label, ncmds, jobs, thp_off ? "off" : "on", reps,
           (double)med * 1e-6, (double)p25 * 1e-6, (double)p75 * 1e-6,
           (double)wall[0] * 1e-6, (double)wall[reps - 1] * 1e-6,
           (double)mf_sum / (double)reps, user_sum / (double)reps, sys_sum / (double)reps);
    fflush(stdout);
    return 0;
}
