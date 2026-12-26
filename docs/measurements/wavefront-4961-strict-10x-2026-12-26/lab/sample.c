// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// One-off counters, work inventory and per-process controls for 1ddb37edc7.
// Build with -Itools/wavefront. Reuse exactly the pinned corpus loader and
// posix_spawn/wait4 timer in that revision, without an argv-limited wrapper.
#define main buster_bench_main
#include "wf_bench.c"
#undef main
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>
#include "events.h"

typedef struct Sample Sample;
struct Sample
{
    uint64_t value[4];
    uint64_t enabled;
    uint64_t running;
    uint64_t wall;
    uint64_t faults;
    long rss;
    uint32_t children;
};

static void require(bool ok, const char* what)
{
    if (!ok)
    {
        fprintf(stderr, "sample: %s (%s)\n", what, strerror(errno));
        exit(2);
    }
}

// Attach before releasing the child. The leader enables on exec. The parent,
// the handshake, hashing and all argument construction are outside the group.
// Wall times come only from the separate uninstrumented wf_bench timer.
static void count_child(char** args, const EventGroup* group, Sample* total)
{
    int gate[2];
    require(pipe2(gate, O_CLOEXEC) == 0, "pipe");
    pid_t pid = fork();
    require(pid >= 0, "fork");
    if (pid == 0)
    {
        close(gate[1]);
        char go;
        if (read(gate[0], &go, 1) == 1)
        {
            execv(args[0], args);
        }
        _exit(127);
    }
    close(gate[0]);
    int fd[4];
    for (unsigned i = 0; i < 4; ++i)
    {
        struct perf_event_attr attr = {
            .type = PERF_TYPE_RAW,
            .size = sizeof(attr),
            .config = group->events[i],
            .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
            .disabled = i == 0,
            .pinned = i == 0,
            .exclude_user = group->mode[i] == 'k',
            .exclude_kernel = group->mode[i] == 'u',
            .exclude_hv = 1,
            .enable_on_exec = i == 0,
        };
        fd[i] = (int)syscall(SYS_perf_event_open, &attr, pid, -1, i == 0 ? -1 : fd[0], PERF_FLAG_FD_CLOEXEC);
        require(fd[i] >= 0, group->name);
    }
    require(write(gate[1], "x", 1) == 1, "start");
    close(gate[1]);
    int status;
    require(waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0, args[0]);
    uint64_t buf[7];
    require(read(fd[0], buf, sizeof(buf)) == sizeof(buf) && buf[0] == 4, "incomplete PMU group");
    require(buf[1] > 0 && buf[2] == buf[1], "unavailable or multiplexed PMU group");
    total->enabled += buf[1];
    total->running += buf[2];
    for (unsigned i = 0; i < 4; ++i)
    {
        total->value[i] += buf[3 + i];
        close(fd[i]);
    }
    total->children++;
}

#ifdef BUSTER_UNIT_TIMES
static WfbRun times_by_unit[32][2][2048];
static WfbRun* active_units;
#endif

static void launch(char** args, const EventGroup* group, Sample* total)
{
    if (group)
    {
        count_child(args, group, total);
    }
    else
    {
        WfbRun run;
        require(wfb_spawn_wait4(args, &run), args[0]);
#ifdef BUSTER_UNIT_TIMES
        if (active_units)
        {
            active_units[total->children] = run;
        }
#endif
        total->wall += run.wall_ns;
        total->faults += run.faults;
        if (run.maxrss_kb > total->rss)
        {
            total->rss = run.maxrss_kb;
        }
        total->children++;
    }
}

// Unlike the exec-only accounting above, CPU 2 continues counting during
// posix_spawn and exit_mm. Only launch the program(s) inside this bracket.
static void open_cpu(int* fd, const EventGroup* group)
{
    for (unsigned i = 0u; i < 4u; ++i)
    {
        struct perf_event_attr attr = {
            .type = PERF_TYPE_RAW,
            .size = sizeof(attr),
            .config = group->events[i],
            .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
            .disabled = i == 0,
            .pinned = i == 0,
            .exclude_user = group->mode[i] == 'k',
            .exclude_kernel = group->mode[i] == 'u',
            .exclude_hv = 1,
        };
        fd[i] = (int)syscall(SYS_perf_event_open, &attr, -1, 2, i ? fd[0] : -1, PERF_FLAG_FD_CLOEXEC);
        require(fd[i] >= 0, group->name);
    }
    require(ioctl(fd[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP) == 0, "enable");
}

static void finish_cpu(const int* fd, Sample* s)
{
    require(ioctl(fd[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP) == 0, "disable");
    uint64_t buf[7];
    require(read(fd[0], buf, sizeof(buf)) == sizeof(buf) && buf[0] == 4u, "incomplete CPU group");
    require(buf[1] > 0 && buf[1] == buf[2], "CPU multiplex");
    s->enabled = buf[1];
    s->running = buf[2];
    for (unsigned i = 0u; i < 4u; ++i)
    {
        s->value[i] = buf[3 + i];
        close(fd[i]);
    }
}

typedef struct Task Task;
struct Task
{
    WfCorpus corpus;
    char* out;
    char* destination[2048];
    char* args[2304];
    uint32_t first;
    uint32_t last;
    uint32_t count;
    bool separate;
    bool fresh;
};

static Task make_task(WfCorpus corpus, const char* mode, const char* out)
{
    Task t = {
        .corpus = corpus,
        .out = wfb_text("%s/%s", out, corpus.kind->label),
        .separate = strcmp(mode, "cold") == 0,
        .fresh = getenv("NEW_FILES") != NULL,
    };
    require(t.separate || strcmp(mode, "batch") == 0, "mode");
    require(mkdir(t.out, 0700) == 0 || errno == EEXIST, "mkdir");
    t.first = 1u;
    for (uint32_t k = 0; k < corpus.flags.count; ++k)
    {
        t.args[t.first++] = corpus.flags.items[k];
    }
    if (getenv("EXTRA") != NULL)
    {
        t.args[t.first++] = getenv("EXTRA");
    }
    require(corpus.units.count > 0 && corpus.units.count <= 2048 && t.first < 250, "corpus size");
    const char* filter = getenv("UNIT");
    for (uint32_t k = 0; k < corpus.units.count; ++k)
    {
        const char* base = wf_corpora_name(corpus.units.items[k]);
        if (filter == NULL || strcmp(base, filter) == 0)
        {
            const size_t n = strlen(base);
            require(n >= 3 && !strcmp(base + n - 2, ".c"), "expected .c");
            t.args[t.first + t.count] = corpus.units.items[k];
            t.destination[t.count] = wfb_text("%s/%.*s.o", t.out, (int)n - 2, base);
            ++t.count;
        }
    }
    require(t.count == (filter ? 1u : corpus.units.count), "unit count");
    t.last = t.first + t.count;
    if (t.count == 1u)
    {
        t.args[t.last++] = "-o";
        t.args[t.last++] = t.destination[0];
    }
    require(chdir(corpus.directory ? corpus.directory : t.out) == 0, "chdir");
    return t;
}

static Sample run_task(Task* t, char* driver, const EventGroup* group)
{
    Sample s = { 0 };
    if (t->fresh)
    {
        for (uint32_t k = 0; k < t->count; ++k)
        {
            require(unlink(t->destination[k]) == 0 || errno == ENOENT, "fresh output");
        }
    }
    t->args[0] = driver;
    int fd[4];
    const bool whole = group && getenv("WHOLE");
    if (whole)
    {
        open_cpu(fd, group);
        group = NULL;
    }
    if (t->separate && t->count > 1)
    {
        char* one[260] = { 0 };
        memcpy(one, t->args, sizeof(char*) * t->first);
        for (uint32_t i = 0; i < t->count; ++i)
        {
            one[t->first] = t->args[t->first + i];
            launch(one, group, &s);
        }
    }
    else
    {
        launch(t->args, group, &s);
    }
    if (whole)
    {
        finish_cpu(fd, &s);
    }
    require(s.children == (t->separate ? t->count : 1u), "child count");
    return s;
}

static void verify_outputs(const Task* t, const char* mode, const char* name)
{
    size_t input = 0;
    size_t output = 0;
    char* hashes = malloc(64u * t->count);
    require(hashes != NULL, "allocate digest list");
    for (uint32_t i = 0; i < t->count; ++i)
    {
        struct stat st;
        const char* file = t->args[t->first + i];
        require(stat(file, &st) == 0 && st.st_size >= 0, file);
        input += st.st_size;
        require(stat(t->destination[i], &st) == 0 && st.st_size >= 64, t->destination[i]);
        output += st.st_size;
        char hash[65];
        require(wf_corpora_file(t->destination[i], hash), "object hash");
        memcpy(hashes + 64u * i, hash, 64);
        if (getenv("LIST") != NULL)
        {
            printf("object\t%s\t%s\t%s\t%lu\t%s\n", mode, name, wf_corpora_name(file), (unsigned long)st.st_size, hash);
        }
    }
    char digest[65];
    wf_sha256_hex((const uint8_t*)hashes, t->count * 64u, digest);
#ifdef BUSTER_PAIR
    pair_digest(digest);
#endif
    printf("files\t%s\t%s\t%s\t%u\t%zu\t%zu\t%s\n", mode, t->corpus.kind->label, name, t->count, input, output, digest);
    free(hashes);
}

static void series(Task* t, const char* mode, int reps, uint32_t groups, int arms, char** drivers)
{
    for (int a = 0; a < arms; ++a)
    {
        if (!getenv("SINGLE"))
        {
            for (uint32_t i = 0; i < t->count; ++i)
            {
                require(unlink(t->destination[i]) == 0 || errno == ENOENT, "remove earlier object");
            }
        }
        (void)run_task(t, drivers[a], NULL);
        if (!getenv("NO_FILES"))
        {
            verify_outputs(t, mode, wf_corpora_name(drivers[a]));
        }
    }
    for (int r = 0; r < reps; ++r)
    {
        for (unsigned g = 0; g <= BUSTER_GROUP_COUNT; ++g)
        {
            if ((groups & (1u << g)) != 0)
            {
                const EventGroup* group = g == 0 ? NULL : &events[g - 1u];
                for (int i = 0; i < arms; ++i)
                {
                    const int a = (r % 2 == 0) ? i : arms - i - 1;
                    const Sample s = run_task(t, drivers[a], group);
                    printf("sample\t%s\t%s\t%s\t%d\t%s\t%u\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%ld\n",
                           mode, t->corpus.kind->label, wf_corpora_name(drivers[a]), r,
                           group ? group->name : "time", s.children, s.value[0], s.value[1], s.value[2], s.value[3],
                           s.enabled, s.running, s.wall, s.faults, s.rss);
                }
            }
        }
        fflush(stdout);
    }
}

#ifdef BUSTER_PAIR
#define main sample_main
#endif
int main(int argc, char** argv)
{
    require(argc >= 7, "sample batch|cold corpora REPS GROUP_BITS OUTPUT_DIR DRIVER...");
    const int reps = atoi(argv[3]);
    const uint32_t groups = (uint32_t)strtoul(argv[4], NULL, 0);
    require(reps >= 0 && groups < (2u << BUSTER_GROUP_COUNT), "reps or groups");
    if (reps > 0)
    {
        cpu_set_t allowed;
        require(sched_getaffinity(0, sizeof(allowed), &allowed) == 0 && CPU_COUNT(&allowed) == 1 && CPU_ISSET(2, &allowed), "pin to CPU 2");
        require(getenv("BUSTER_9700X_HELD") != NULL && !strcmp(getenv("BUSTER_9700X_HELD"), "1"), "BUSTER_9700X_HELD");
    }
    char* here = getcwd(NULL, 0);
    char* out = realpath(argv[5], NULL);
    require(here && out, "paths");
    for (int i = 6; i < argc; ++i)
    {
        argv[i] = realpath(argv[i], NULL);
        require(argv[i] && access(argv[i], X_OK) == 0, "driver");
    }
    setenv("BUSTER_CAMPAIGN_DIRECTORY", here, 1);
    const WfCorporaRoots roots = wfb_corpora_roots();
    unsigned ran = 0u;
    for (unsigned i = 0u; i < WF_CORPORA; ++i)
    {
        if (wfb_corpora_named(argv[2], wf_corpus_kinds[i].label))
        {
            WfCorpus corpus = wf_corpora_load(&roots, (WfCorpusId)i);
            require(wfb_corpora_is_right(&corpus, false), "input mismatch");
            Task t = make_task(corpus, argv[1], out);
            fflush(NULL);
            series(&t, argv[1], reps, groups, argc - 6, argv + 6);
            require(chdir(here) == 0, "return directory");
            ++ran;
        }
    }
    require(ran > 0u, "no corpus selected");
    return 0;
}
