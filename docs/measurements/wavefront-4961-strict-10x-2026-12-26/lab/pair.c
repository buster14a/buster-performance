// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use wf_bench's argv, timer and fresh copy code for arbitrary cold lists
// and for uncommitted prototype overlays. See the receipt for round counts.
#define BUSTER_PAIR 1
static void pair_digest(const char* digest);
#include "sample.c"
#undef main

static char expected[65];

#ifdef BUSTER_UNIT_TIMES
static FILE* unit_results;

// Keep the ordinary order and overhead outside wfb_spawn_wait4. The
// launcher stores 24 bytes after a wait. Format only between rounds.
static void record_round(const Task* t, const char* pad, int r, unsigned copies, bool swap)
{
    for (unsigned k = 0; k < 4u * copies; ++k)
    {
        const unsigned j = k ^ (unsigned)swap;
        for (int repeat = 0; repeat < 2; ++repeat)
        {
            fprintf(unit_results, "unit\t%s\t%s\t%d\t%u\t%d\t%u\n",
                    t->corpus.kind->label, pad, r, j, repeat, t->count);
            for (unsigned i = 0; i < t->count; ++i)
            {
                WfbRun* run = &times_by_unit[j][repeat][i];
                fprintf(unit_results, "%lu\t%ld\t%ld\n", run->wall_ns, run->faults, run->maxrss_kb);
            }
        }
    }
}
#endif

static void pair_digest(const char* digest)
{
    if (!expected[0])
    {
        memcpy(expected, digest, 65);
    }
    require(!strcmp(digest, expected), "objects differ");
}

static void check_pair(Task* t, const char* mode, const char* a, const char* b, char (*copy)[4096])
{
    const bool saved = t->fresh;
    t->fresh = true;
    const bool linker = !strcmp(t->corpus.kind->label, "lnk");
    if (linker)
    {
        require(t->count == 1u, "expected linker unity file");
        for (unsigned j = t->last; j > t->first; --j)
        {
            t->args[j] = t->args[j - 1u];
        }
        t->args[t->first++] = "-D__TIME__=\"12:34:56\"";
        ++t->last;
    }
    for (unsigned j = 0u; j < 2u; ++j)
    {
        (void)run_task(t, copy[j], NULL);
        verify_outputs(t, mode, wf_corpora_name(j ? b : a));
    }
    if (linker)
    {
        --t->first;
        --t->last;
        for (unsigned j = t->first; j < t->last; ++j)
        {
            t->args[j] = t->args[j + 1u];
        }
        t->args[t->last] = NULL;
    }
    t->fresh = saved;
}

static void compare_pad(Task* t, const char* mode, const char* pad, const char* a, const char* b,
                        unsigned copies, int rounds, uint32_t mask, const char* where)
{
    const char* const exe[] = { a, b, b, a };
    char copy[32][4096];
    require(wfb_make_copies(where, exe, 4u, copies, copy), "make fresh copies");
    check_pair(t, mode, a, b, copy);

    // Per condition, one warmup, then the requested number of rounds.
    // Always follow the identical physical file on the second execution.
    // A copy of the binary has identical bytes, a different inode and is
    // populated by read and write. Alternate which file leads via SWAP.
    const bool swap = getenv("SWAP") != NULL;
    for (unsigned g = 0u; g <= BUSTER_GROUP_COUNT; ++g)
    {
        if ((mask >> g) & 1u)
        {
            const EventGroup* group = g == 0 ? NULL : &events[g - 1u];
            for (int r = -1; r < rounds; ++r)
            {
                for (unsigned k = 0u; k < 4u * copies; ++k)
                {
                    const unsigned j = k ^ (unsigned)swap;
                    for (int repeat = 0; repeat < 2; ++repeat)
                    {
#ifdef BUSTER_UNIT_TIMES
                        active_units = times_by_unit[j][repeat];
#endif
                        const Sample s = run_task(t, copy[j], group);
                        if (r >= 0)
                        {
                            printf("pair\t%s\t%s\t%s\t%s\t%s\t%d\t%u\t%u\t%d\t%u\t%lu\t%lu\t%ld\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n",
                                   mode, t->corpus.kind->label, pad, wf_corpora_name(exe[j & 3u]), group ? group->name : "time", r,
                                   j, k, repeat, s.children, s.wall, s.faults, s.rss, s.value[0], s.value[1], s.value[2], s.value[3],
                                   s.enabled, s.running);
                        }
                    }
                }
#ifdef BUSTER_UNIT_TIMES
                active_units = NULL;
                if (r >= 0)
                {
                    record_round(t, pad, r, copies, swap);
                }
#endif
                fflush(stdout);
            }
        }
    }
    for (unsigned j = 0u; j < 4u * copies; ++j)
    {
        require(unlink(copy[j]) == 0, "discard private executable copy");
    }
}

int main(int argc, char** argv)
{
    require(argc >= 9, "pair MODE CORPORA ROUNDS MASK OUT PATH/BASE PATH/HEAD PAD...");
    const int rounds = atoi(argv[3]);
    const uint32_t mask = (uint32_t)strtoul(argv[4], NULL, 0);
    const unsigned copies = getenv("COPIES") ? (unsigned)atoi(getenv("COPIES")) : 1u;
    require(rounds >= 0 && mask < (2u << BUSTER_GROUP_COUNT) && copies > 0u && copies <= 8u, "counts");
    if (rounds || mask)
    {
        cpu_set_t allowed;
        require(sched_getaffinity(0, sizeof(allowed), &allowed) == 0 && CPU_COUNT(&allowed) == 1 && CPU_ISSET(2, &allowed), "pin to CPU 2");
        require(getenv("BUSTER_9700X_HELD") != NULL && !strcmp(getenv("BUSTER_9700X_HELD"), "1"), "BUSTER_9700X_HELD");
    }
    char* here = getcwd(NULL, 0);
    char* out = realpath(argv[5], NULL);
    require(here && out, "paths");
#ifdef BUSTER_UNIT_TIMES
    require(mask == 1u && !strcmp(argv[1], "cold") && getenv("BUSTER_UNIT_LOG"), "per-unit timing only");
    unit_results = fopen(getenv("BUSTER_UNIT_LOG"), "w");
    require(unit_results != NULL, "per-unit output");
    require(fcntl(fileno(unit_results), F_SETFD, FD_CLOEXEC) == 0, "private data file");
#endif
    setenv("BUSTER_CAMPAIGN_DIRECTORY", here, 1);
    setenv("WHOLE", "1", 1);
    const WfCorporaRoots roots = wfb_corpora_roots();
    unsigned ran = 0u;
    for (unsigned i = 0u; i < WF_CORPORA; ++i)
    {
        if (wfb_corpora_named(argv[2], wf_corpus_kinds[i].label))
        {
            expected[0] = 0;
            WfCorpus corpus = wf_corpora_load(&roots, (WfCorpusId)i);
            require(wfb_corpora_is_right(&corpus, false), "pinned inputs");
            Task t = make_task(corpus, argv[1], out);
            fflush(NULL);
            for (int j = 8; j < argc; ++j)
            {
                const char* a = wfb_text("%s/%s-%s", here, argv[6], argv[j]);
                const char* b = wfb_text("%s/%s-%s", here, argv[7], argv[j]);
                compare_pad(&t, argv[1], argv[j], a, b, copies, rounds, mask, out);
            }
            require(chdir(here) == 0, "return directory");
            ++ran;
        }
    }
    require(ran > 0u, "corpus list");
#ifdef BUSTER_UNIT_TIMES
    require(!ferror(unit_results) && fclose(unit_results) == 0, "per-unit output");
#endif
    return 0;
}
