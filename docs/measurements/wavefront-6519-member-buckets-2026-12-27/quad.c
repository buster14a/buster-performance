// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Four-arm counterpart of #4961 lab/pair.c. Reuse its corpus, fresh executable
// copies, posix_spawn/wait4, fresh destinations and whole-object list digests.
#define BUSTER_PAIR 1
static void pair_digest(const char* digest);
#include "sample.c"
#undef main

static char expected[65];

static void pair_digest(const char* digest)
{
    if (!expected[0])
    {
        memcpy(expected, digest, sizeof(expected));
    }
    require(!strcmp(expected, digest), "object bytes differ");
}

static void measure(Task* task, const char* mode, const char* out, const char* const* exe, int rounds)
{
    char copy[8][4096];
    require(wfb_make_copies(out, exe, 4u, 2u, copy), "two copies per arm");
    const bool fresh = task->fresh;
    expected[0] = 0;
    task->fresh = true;
    for (unsigned a = 0; a < 4u; a += 1u)
    {
        (void)run_task(task, copy[a], NULL);
        verify_outputs(task, mode, wf_corpora_name(exe[a]));
    }
    task->fresh = fresh;

    // One excluded warmup. A balanced Latin square and its mirror put each
    // arm first, last and behind each other arm over every four rounds.
    static const unsigned offset[] = { 0, 1, 3, 2 };
    for (int r = -1; r < rounds; r += 1)
    {
        for (unsigned k = 0; k < 8u; k += 1u)
        {
            const unsigned pos = k < 4u ? k : 7u - k;
            const unsigned arm = ((unsigned)r + offset[pos]) & 3u;
            const unsigned id = arm + (k & 4u);
            for (unsigned rep = 0; rep < 2u; rep += 1u)
            {
                const Sample s = run_task(task, copy[id], NULL);
                if (r >= 0)
                {
                    printf("run\t%s\t%s\t%s\t%d\t%u\t%u\t%u\t%u\t%lu\t%lu\t%ld\n",
                           mode, task->corpus.kind->label, wf_corpora_name(exe[arm]), r, k, id, rep,
                           s.children, s.wall, s.faults, s.rss);
                }
            }
        }
        fflush(stdout);
    }
    verify_outputs(task, mode, "last");
    for (unsigned j = 0u; j < 8u; j += 1u)
    {
        require(unlink(copy[j]) == 0, "discard private executable copy");
    }
}

int main(int argc, char** argv)
{
    require(argc == 9, "quad cold|batch PROJECTS ROUNDS OUT od of cd cf");
    const int rounds = atoi(argv[3]);
    require(rounds >= 4 && rounds % 4 == 0, "balanced rounds");
    cpu_set_t allowed;
    require(sched_getaffinity(0, sizeof(allowed), &allowed) == 0 && CPU_COUNT(&allowed) == 1 && CPU_ISSET(2, &allowed), "CPU 2");
    require(getenv("BUSTER_9700X_HELD") && !strcmp(getenv("BUSTER_9700X_HELD"), "1"), "shared lock");
    char* here = getcwd(NULL, 0);
    char* out = realpath(argv[4], NULL);
    require(here && out, "paths");
    const char* exe[4];
    for (unsigned i = 0; i < 4; i += 1u)
    {
        exe[i] = realpath(argv[5 + i], NULL);
        require(exe[i] && access(exe[i], X_OK) == 0, "driver");
    }
    setenv("BUSTER_CAMPAIGN_DIRECTORY", here, 1);
#ifdef BUSTER_DENSE
    // A tiny source which actually pulls in the 42,000-field saturation case.
    const WfCorpusKind dense = { .label = "dense" };
    WfCorpus corpus = { .kind = &dense, .directory = here };
    wf_texts_add(&corpus.flags, "-c");
    wf_texts_add(&corpus.units, "tiny.c");
    require(!strcmp(argv[1], "cold") && !strcmp(argv[2], dense.label), "dense input");
    printf("inputs of dense: 1 unit, see dense.log for SHA-256\n");
    Task task = make_task(corpus, argv[1], out);
    measure(&task, argv[1], out, exe, rounds);
    return 0;
#else
    const WfCorporaRoots roots = wfb_corpora_roots();
    unsigned ran = 0u;
    for (unsigned i = 0u; i < WF_CORPORA; i += 1u)
    {
        if (wfb_corpora_named(argv[2], wf_corpus_kinds[i].label))
        {
            WfCorpus corpus = wf_corpora_load(&roots, (WfCorpusId)i);
            require(wfb_corpora_is_right(&corpus, false), "pinned inputs");
            if (!strcmp(corpus.kind->label, "lnk"))
            {
                setenv("EXTRA", "-D__TIME__=\"12:34:56\"", 1);
            }
            Task task = make_task(corpus, argv[1], out);
            unsetenv("EXTRA");
            measure(&task, argv[1], out, exe, rounds);
            require(chdir(here) == 0, "restore cwd");
            ran += 1u;
        }
    }
    require(ran > 0u, "project list");
    return 0;
#endif
}
