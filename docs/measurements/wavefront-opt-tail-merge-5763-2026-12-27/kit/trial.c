// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// An M0 paired run with counters from exec (as in #6075's watch.c) and answer checks.
#define main unused_wob_main
#include <buster/tools/dev/opt_bench.c>
#undef main
#include <linux/perf_event.h>
#include <sys/resource.h>
#include <sys/syscall.h>

typedef struct Trial Trial;
struct Trial
{
    const char* workload;
    unsigned order;
    bool mix;
    bool sql;
    bool rad;
    char location[128];
    char output[160];
    char db[160];
    char rdi[160];
    char script[160];
    char program[160];
    char target[160];
    char* expected;
    size_t length;
    double series[5][2][128];
};

typedef struct Reading Reading;
struct Reading
{
    uint64_t wall;
    uint64_t events[4][3];
    struct rusage usage;
};

static void check(bool valid, const char* why)
{
    if (!valid)
    {
        fprintf(stderr, "failed %s, errno=%d\n", why, errno);
        exit(1);
    }
}

static void remove_if_present(const char* path)
{
    check(unlink(path) == 0 || errno == ENOENT, path);
}

static void clean(const Trial* t)
{
    static const char* const files[] = { "test.db", "test.db-wal", "test.db-journal", "test.db-shm", "out", "test.rdi" };
    for (unsigned i = 0u; i < sizeof(files) / sizeof(*files); i += 1u)
    {
        char path[160];
        snprintf(path, sizeof(path), "%s/%s", t->location, files[i]);
        remove_if_present(path);
    }
}

static void run(Trial* t, const char* arm, bool verify, Reading* sample)
{
    const char* name = t->mix || t->sql || t->rad ? t->workload : "lua";
    snprintf(t->program, sizeof(t->program), "suite/%s.%s.%u", arm, name, t->order);
    char* mix[] = { t->program, "--shrink-memory", "--reprepare", "--stats", "--journal", "wal", "--size", "5", "--heap",
                    "40000000", "64", "--testset", "mix1", t->db, verify ? "--verify" : NULL, NULL };
    char* sql[] = { t->program, "--size", "25", "--verify", "--testset", "main", NULL };
    char* rad[] = { t->program, "--rdi", "common/debug", t->target, "--thread_count:1", NULL };
    char* lua[] = { t->program, t->script, NULL };
    char** args = t->mix ? mix : t->sql ? sql : t->rad ? rad : lua;

    clean(t);
    int sync[2];
    check(pipe2(sync, O_CLOEXEC) == 0, "pipe");
    int out = open(t->output, O_CREAT | O_WRONLY | O_CLOEXEC | O_TRUNC, 0600);
    check(out >= 0, "open");
    const pid_t pid = fork();
    check(pid != -1, "fork");
    if (pid == 0)
    {
        close(sync[1]);
        char byte = 0;
        check(dup2(out, STDOUT_FILENO) == STDOUT_FILENO, "stdout");
        check(read(sync[0], &byte, 1) == 1, "go");
        execv(t->program, args);
        check(false, t->program);
    }
    close(out);
    close(sync[0]);
    static const unsigned hw[] = {
        PERF_COUNT_HW_CPU_CYCLES,
        PERF_COUNT_HW_INSTRUCTIONS,
        PERF_COUNT_HW_BRANCH_INSTRUCTIONS,
        PERF_COUNT_HW_BRANCH_MISSES,
    };
    int events[4];
    for (unsigned i = 0u; i < 4u && sample != NULL; i += 1u)
    {
        struct perf_event_attr attr = {
            .type = PERF_TYPE_HARDWARE,
            .size = sizeof(attr),
            .config = hw[i],
            .read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
            .disabled = 1,
            .inherit = 1,
            .exclude_kernel = 1,
            .exclude_hv = 1,
            .enable_on_exec = 1,
        };
        events[i] = (int)syscall(SYS_perf_event_open, &attr, pid, -1, -1, PERF_FLAG_FD_CLOEXEC);
        check(events[i] >= 0, "perf_event_open");
    }
    struct rusage usage;
    int status;
    const uint64_t start = wob_now_ns();
    check(write(sync[1], "x", 1) == 1, "start");
    check(wait4(pid, &status, 0, &usage) == pid, "wait4");
    const uint64_t ns = wob_now_ns() - start;
    check(WIFEXITED(status) && WEXITSTATUS(status) == 0, t->program);
    close(sync[1]);
    if (sample != NULL)
    {
        sample->usage = usage;
        sample->wall = ns;
        for (unsigned i = 0u; i < 4u; i += 1u)
        {
            uint64_t* const pmu = sample->events[i];
            const size_t size = sizeof(sample->events[i]);
            check(read(events[i], pmu, size) == (ssize_t)size, "PMU read");
            check(pmu[0] != 0u && pmu[1] > 0u && pmu[2] == pmu[1], "PMU coverage");
            close(events[i]);
        }
    }
}

static void answer(Trial* t, bool save)
{
    static char got[16777216];
    FILE* const file = fopen(t->rad ? t->rdi : t->output, "rb");
    check(file != NULL, "answer");
    size_t n = fread(got, 1u, sizeof(got) - 1u, file);
    check(n > 0u && feof(file) && !ferror(file) && fclose(file) == 0, "read answer");
    got[n] = 0;
    char* at = got;
    if (t->mix || t->sql)
    {
        at = strstr(got, "Verification Hash: ");
        check(at != NULL, "verification hash");
        n = strcspn(at, "\n");
        if (t->mix)
        {
            check(strstr(at, "1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739") != NULL, "M0 digest");
        }
    }
    if (save)
    {
        t->length = n;
        t->expected = malloc(n);
        check(t->expected != NULL, "reference allocation");
        memcpy(t->expected, at, n);
        fprintf(stderr, "clang reference %s %zu bytes ", t->workload, n);
        if (!t->rad)
        {
            fwrite(at, 1u, n, stderr);
        }
        fputc('\n', stderr);
    }
    else
    {
        check(n == t->length && memcmp(t->expected, at, n) == 0, t->program);
    }
}

static long usec(struct timeval v)
{
    return v.tv_sec * 1000000L + v.tv_usec;
}

int main(int argc, char** argv)
{
    check(argc >= 7 && argc <= 14, "usage: trial A B ORDER REPS TMPDIR TASK...");
    const char* const arms[] = { argv[1], argv[2] };
    const unsigned reps = (unsigned)atoi(argv[4]);
    const unsigned order = (unsigned)atoi(argv[3]);
    const unsigned count = (unsigned)argc - 6u;
    check(strlen(argv[5]) < 120u && reps <= 128u && strlen(arms[0]) == strlen(arms[1]), "args");
    cpu_set_t set;
    if (reps > 0u)
    {
        check(sched_getaffinity(0, sizeof(set), &set) == 0 && CPU_COUNT(&set) == 1 && CPU_ISSET(2, &set), "affinity");
    }

    static Trial tasks[8];
    for (unsigned k = 0u; k < count; k += 1u)
    {
        const char* const task = argv[k + 6u];
        Trial* const t = tasks + k;
        t->workload = task;
        t->order = order;
        t->mix = strcmp(task, "mix1") == 0;
        t->sql = strcmp(task, "main") == 0;
        t->rad = strcmp(task, "rad") == 0;
        snprintf(t->location, sizeof(t->location), "%s", argv[5]);
        snprintf(t->output, sizeof(t->output), "%s/out", t->location);
        snprintf(t->db, sizeof(t->db), "%s/test.db", t->location);
        snprintf(t->rdi, sizeof(t->rdi), "%s/test.rdi", t->location);
        snprintf(t->script, sizeof(t->script), "lua/%s.lua", task);
        snprintf(t->target, sizeof(t->target), "--out:%s/test.rdi", t->location);
        run(t, "c23x", true, NULL);
        answer(t, true);
        for (unsigned a = 0u; a < 2u; a += 1u)
        {
            run(t, arms[a], true, NULL);
            answer(t, false);
        }
    }

    printf("task\torder\tpair\tstep\tarm\tbuild\tns\tuser_us\tsys_us\tnvcsw\tnivcsw\tcycles\tce\tcr\tinsns\tie\tir\tbranches\tbe\tbr\tmisses\tme\tmr\n");
    for (unsigned r = 0u; r < reps; r += 1u)
    {
        // One interleaved comparison of the two builds at this placement. Alternate AB, BA for each workload.
        for (unsigned k = 0u; k < count; k += 1u)
        {
            Trial* const t = tasks + k;
            for (unsigned j = 0u; j < 2u; j += 1u)
            {
                const unsigned a = j ^ ((r + k) & 1u);
                Reading d;
                run(t, arms[a], false, &d);
                if (!t->mix)
                {
                    answer(t, false);
                }
                printf("%s\t%u\t%u\t%u\t%u\t%s\t%lu\t%ld\t%ld\t%ld\t%ld", t->workload, order, r, j, a, arms[a], d.wall,
                       usec(d.usage.ru_utime), usec(d.usage.ru_stime), d.usage.ru_nvcsw, d.usage.ru_nivcsw);
                t->series[0][a][r] = (double)d.wall;
                for (unsigned i = 0u; i < 4u; i += 1u)
                {
                    const uint64_t* const p = d.events[i];
                    printf("\t%lu\t%lu\t%lu", p[0], p[1], p[2]);
                    t->series[i + 1u][a][r] = (double)p[0];
                }
                fputc('\n', stdout);
            }
        }
        fflush(stdout);
    }
    clean(tasks);
    static const char* const metric[] = { "ns", "cycles", "insns", "branches", "misses" };
    for (unsigned k = 0u; k < count; k += 1u)
    {
        Trial* const t = tasks + k;
        for (unsigned i = 0u; i < 5u && reps > 0u; i += 1u)
        {
            WobStats s;
            check(wob_compute_stats(t->series[i][0], t->series[i][1], reps, &s), "summary");
            fprintf(stderr, "metric\t%s\t%s\t%s\t%u\t%u\t%s\t%.1f\t%.1f\t%.6f\t%.6f\t%.6f\t%.6g\t%.1f\t%.1f\n",
                    arms[0], arms[1], t->workload, order, reps, metric[i], s.med_a, s.med_b, s.ratio_med, s.ci_lo, s.ci_hi,
                    s.wilcoxon_p, s.iqr_a, s.iqr_b);
        }
        free(t->expected);
    }
    return 0;
}
