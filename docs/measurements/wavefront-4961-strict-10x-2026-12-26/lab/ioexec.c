// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Aggregate raw wrapper counts and calibrate invariant TSC using the same
// intervals. These runs carry instrumentation and cannot qualify a speedup.
#define BUSTER_PAIR 1
static void pair_digest(const char* x) { (void)x; }
#include "sample.c"
#undef main

static uint64_t ticks(void)
{
    uint32_t lo, hi;
    __asm__ volatile ("lfence\nrdtsc\nlfence" : "=a"(lo), "=d"(hi) : : "memory");
    return (uint64_t)hi << 32 | lo;
}

static uint64_t ns(void)
{
    struct timespec t;
    require(clock_gettime(CLOCK_MONOTONIC_RAW, &t) == 0, "monotonic raw");
    return (uint64_t)t.tv_sec * 1000000000u + t.tv_nsec;
}

int main(int argc, char** argv)
{
    require(argc == 6, "ioexec mode projects reps directory driver");
    cpu_set_t allowed;
    require(sched_getaffinity(0, sizeof(allowed), &allowed) == 0 && CPU_COUNT(&allowed) == 1 && CPU_ISSET(2, &allowed), "cpu 2");
    require(getenv("BUSTER_9700X_HELD") && !strcmp(getenv("BUSTER_9700X_HELD"), "1"), "shared lock");
    const int reps = atoi(argv[3]);
    char* here = getcwd(NULL, 0);
    char* out = realpath(argv[4], NULL);
    char* driver = realpath(argv[5], NULL);
    require(here && out && driver && reps > 0, "arguments");
    setenv("BUSTER_CAMPAIGN_DIRECTORY", here, 1);
    const WfCorporaRoots roots = wfb_corpora_roots();
    unsigned ran = 0;
    for (unsigned i = 0; i < WF_CORPORA; ++i)
    {
        if (wfb_corpora_named(argv[2], wf_corpus_kinds[i].label))
        {
            WfCorpus corpus = wf_corpora_load(&roots, (WfCorpusId)i);
            require(wfb_corpora_is_right(&corpus, false), "input mismatch");
            Task t = make_task(corpus, !strcmp(argv[1], "strict") ? "batch" : argv[1], out);
            fflush(stdout);
            t.fresh = true;
            (void)run_task(&t, driver, NULL);
            verify_outputs(&t, argv[1], wf_corpora_name(driver));
            t.fresh = getenv("NEW_FILES") != NULL;
            const uint64_t start = ns();
            const uint64_t begin = ticks();
            for (int j = 0; j < reps; ++j)
            {
                (void)run_task(&t, driver, NULL);
            }
            const uint64_t finish = ticks();
            const uint64_t end = ns();
            printf("clock\t%s\t%s\t%d\t%u\t%lu\t%lu\n", argv[1], corpus.kind->label, reps,
                    t.separate ? t.count : 1u, end - start, finish - begin);
            fflush(stdout);
            require(chdir(here) == 0, "return directory");
            ++ran;
        }
    }
    require(ran > 0, "selected corpora");
    return 0;
}
