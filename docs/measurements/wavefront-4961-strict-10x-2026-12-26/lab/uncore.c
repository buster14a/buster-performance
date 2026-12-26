// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// AMD UMC package observations on benchpress, not process counters.
// A single CPU-2 thread does all the work. The CPU designated by the
// kernel for each UMC PMU is only the counter's target in perf_event_open.
#define BUSTER_PAIR 1
static void pair_digest(const char* x) { (void)x; }
#include "sample.c"
#undef main
#include <immintrin.h>

enum { Channels = 2, Events = 2, Samples = 3 };
typedef struct Traffic Traffic;
struct Traffic
{
    uint64_t count[Channels][Events];
    uint64_t ns[Channels];
    uint64_t outer;
    uint64_t wall;
    uint64_t start;
    int fd[Channels][Events];
};

static int read_info(int id, const char* field)
{
    char path[128];
    int value = 0;
    int n = snprintf(path, sizeof(path), "/sys/bus/event_source/devices/amd_umc_%d/%s", id, field);
    require(n > 0 && n < (int)sizeof(path), "UMC sysfs");
    FILE* f = fopen(path, "r");
    require(f && fscanf(f, "%d", &value) == 1, "UMC");
    fclose(f);
    return value;
}

static uint64_t tick(void)
{
    struct timespec t;
    require(clock_gettime(CLOCK_MONOTONIC_RAW, &t) == 0, "monotonic raw");
    return (uint64_t)t.tv_sec * 1000000000u + t.tv_nsec;
}

static int umc_type[Channels];
static int umc_cpu[Channels];

static void begin(Traffic* s)
{
    for (int c = 0; c < Channels; ++c)
    {
        for (int i = 0; i < Events; ++i)
        {
            struct perf_event_attr attr = {
                .type = (uint32_t)umc_type[c],
                .size = sizeof(attr),
                .config = (i == 0) ? 0x10a : 0x20a,
                .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
                .disabled = i == 0,
                .pinned = i == 0,
            };
            const int lead = i == 0 ? -1 : s->fd[c][0];
            s->fd[c][i] = (int)syscall(SYS_perf_event_open, &attr, -1, umc_cpu[c], lead, PERF_FLAG_FD_CLOEXEC);
            require(s->fd[c][i] >= 0, "open UMC");
        }
    }
    for (int c = 0; c < Channels; ++c)
    {
        require(ioctl(s->fd[c][0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP) == 0, "measure UMC");
    }
    s->start = tick();
}

static void end(Traffic* s)
{
    s->outer = tick() - s->start;
    for (int c = 0; c < Channels; ++c)
    {
        require(ioctl(s->fd[c][0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP) == 0, "disable UMC");
    }
    for (int c = 0; c < Channels; ++c)
    {
        uint64_t buf[3 + Events];
        require(read(s->fd[c][0], buf, sizeof(buf)) == sizeof(buf) && buf[0] == Events, "UMC read");
        require(buf[1] > 0 && buf[1] == buf[2], "multiplexed UMC");
        s->ns[c] = buf[1];
        for (int i = 0; i < Events; ++i)
        {
            s->count[c][i] = buf[3 + i];
            close(s->fd[c][i]);
        }
    }
}

static void quiet(Traffic* t, uint64_t target)
{
    begin(t);
    do
    {
        for (int i = 0; i < 32; ++i)
        {
            _mm_pause();
        }
    }
    while (tick() - t->start < target);
    end(t);
}

static void record(const char* mode, const char* workload, int r, int step, const Traffic* t)
{
    printf("traffic\t%s\t%s\t%d\t%d\t%lu\t%lu", mode, workload, r, step, t->wall, t->outer);
    for (int c = 0; c < Channels; ++c)
    {
        printf("\t%lu\t%lu\t%lu", t->ns[c], t->count[c][0], t->count[c][1]);
    }
    puts("");
}

static void measure(Task* task, const char* mode, const char* driver, int reps)
{
    const char* p = task->corpus.kind->label;
    require(!task->fresh, "UMC comparisons use existing tmpfs files");
    task->fresh = true;
    (void)run_task(task, (char*)driver, NULL);
    verify_outputs(task, mode, wf_corpora_name(driver));
    task->fresh = false;
    uint64_t target = run_task(task, (char*)driver, NULL).wall;
    fflush(stdout);
    for (int r = 0; r < reps; ++r)
    {
        Traffic t[Samples] = { 0 };
        quiet(t, target);
        begin(&t[1]);
        t[1].wall = run_task(task, (char*)driver, NULL).wall;
        end(&t[1]);
        target = t[1].outer;
        quiet(&t[2], target);
        for (int i = 0; i < Samples; ++i)
        {
            record(mode, p, r, i, &t[i]);
        }
        fflush(stdout);
    }
}

// Unit check only. No compiler speed is inferred from this loop. Each pass
// streams 128 MiB (4 x LLC) after first touch. Non-temporal writes avoid
// needing a read for ownership. Read all bytes to defeat dead-load removal.
static void sanity(void)
{
    const size_t n = 128u << 20;
    __m512i* a = aligned_alloc(64, n);
    require(a != NULL, "unit check allocation");
    for (size_t j = 0; j < n / 64; ++j)
    {
        a[j] = _mm512_set1_epi64((long long)j);
    }
    _mm_mfence();
    for (int r = 0; r < 5; ++r)
    {
        Traffic t[2] = { 0 };
        __m512i v = _mm512_setzero_si512();
        begin(&t[0]);
        for (size_t j = 0; j < n / 64; ++j)
        {
            v = _mm512_add_epi64(v, a[j]);
        }
        __asm__ volatile ("" : : "v"(v) : "memory");
        end(&t[0]);
        begin(&t[1]);
        for (size_t j = 0; j < n / 64; ++j)
        {
            _mm512_stream_si512(a + j, _mm512_set1_epi64((long long)(j + (size_t)r + 10u)));
        }
        _mm_sfence();
        end(&t[1]);
        record("calibration", "128MiB", r, 0, &t[0]);
        record("calibration", "128MiB", r, 1, &t[1]);
        fflush(stdout);
    }
    free(a);
}

int main(int argc, char** argv)
{
    cpu_set_t allowed;
    require(sched_getaffinity(0, sizeof(allowed), &allowed) == 0 && CPU_COUNT(&allowed) == 1 && CPU_ISSET(2, &allowed), "CPU 2");
    require(getenv("BUSTER_9700X_HELD") && !strcmp(getenv("BUSTER_9700X_HELD"), "1"), "shared lock");
    require(argc == 7, "uncore batch|cold|strict CORPORA REPS DIR DRIVER CHECK");
    for (int c = 0; c < Channels; ++c)
    {
        umc_type[c] = read_info(c, "type");
        umc_cpu[c] = read_info(c, "cpumask");
        printf("channel\t%d\t%d\t%d\n", c, umc_type[c], umc_cpu[c]);
    }
    if (atoi(argv[6]))
    {
        sanity();
    }
    const int reps = atoi(argv[3]);
    char* here = getcwd(NULL, 0);
    char* out = realpath(argv[4], NULL);
    char* driver = realpath(argv[5], NULL);
    require(here && out && driver && reps > 0, "paths");
    setenv("BUSTER_CAMPAIGN_DIRECTORY", here, 1);
    const WfCorporaRoots roots = wfb_corpora_roots();
    unsigned ran = 0;
    for (unsigned i = 0; i < WF_CORPORA; ++i)
    {
        if (wfb_corpora_named(argv[2], wf_corpus_kinds[i].label))
        {
            WfCorpus corpus = wf_corpora_load(&roots, (WfCorpusId)i);
            require(wfb_corpora_is_right(&corpus, false), "corpus mismatch");
            Task t = make_task(corpus, !strcmp(argv[1], "strict") ? "batch" : argv[1], out);
            measure(&t, argv[1], driver, reps);
            require(chdir(here) == 0, "return directory");
            ++ran;
        }
    }
    require(ran != 0, "selected corpora");
    return 0;
}
