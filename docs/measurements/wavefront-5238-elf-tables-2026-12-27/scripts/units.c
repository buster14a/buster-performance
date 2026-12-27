// Hash and compile exactly the units in buster's wf_bench table. One output directory per invocation.
#define _GNU_SOURCE
#include "buster/tools/dev/corpora.h"
#include <time.h>

static void compile(const WfCorpus* c, char* driver, char* root, bool opt)
{
    char* out = wf_corpora_text("%s/%s", root, c->kind->label);
    if (mkdir(out, 0700) != 0)
    {
        perror(out);
        exit(1);
    }
    WfTexts args = { 0 };
    wf_texts_add(&args, driver);
    for (unsigned i = 0u; i < c->flags.count; i += 1u)
    {
        wf_texts_add(&args, c->flags.items[i]);
    }
    for (unsigned i = 0u; i < c->units.count; i += 1u)
    {
        wf_texts_add(&args, c->units.items[i]);
    }
    if (c->units.count == 1u)
    {
        wf_texts_add(&args, "-o");
        wf_texts_add(&args, wf_corpora_text("%s/%s.o", out, c->kind->label));
    }
    if (opt)
    {
        wf_texts_add(&args, "-O2");
    }
    fflush(stdout);
    const pid_t pid = fork();
    if (pid == 0)
    {
        if (chdir(c->directory ? c->directory : out) == 0)
        {
            execv(driver, args.items);
        }
        perror(driver);
        _exit(1);
    }
    int status;
    if (pid < 0 || waitpid(pid, &status, 0) != pid || status != 0)
    {
        fprintf(stderr, "%s failed on %s\n", driver, c->kind->label);
        exit(1);
    }
    const WfTexts objects = wf_corpora_entries(out, S_IFREG, false);
    if (objects.failed || objects.count != c->units.count)
    {
        fprintf(stderr, "%u files from %u units\n", objects.count, c->units.count);
        exit(1);
    }
}

int main(int argc, char** argv)
{
    if (argc < 8)
    {
        fprintf(stderr, "usage: units INPUTS BASE HEAD OUT1 OUT2 cc|opt single|all [system headers...]\n");
        exit(2);
    }
    const WfCorporaRoots roots = {
        .corpus = wf_corpora_text("%s/corpus", argv[1]),
        .lua = wf_corpora_text("%s/lua/src", argv[1]),
        .ctest = wf_corpora_text("%s/c-testsuite/tests/single-exec", argv[1]),
        .rad = wf_corpora_text("%s/raddebugger", argv[1]),
        .headers = argv + 8,
        .header_count = (uint32_t)(argc - 8),
    };
    for (unsigned i = 0u; i < WF_CORPORA; i += 1u)
    {
        WfCorpus c = wf_corpora_load(&roots, i);
        char hash[17];
        char* wrong = wf_corpora_check(&c, hash);
        if (wrong)
        {
            fprintf(stderr, "%s\n", wrong);
            exit(1);
        }
        if (c.units.count == 1u || strcmp(argv[7], "all") == 0)
        {
            // lnk expands __TIME__. Keep both compiles in the same wall-clock second without changing any input or flag.
            struct timespec start = { 0 };
            if (i == WF_CORPUS_LNK)
            {
                struct timespec now;
                if (clock_gettime(CLOCK_REALTIME, &now) != 0)
                {
                    exit(1);
                }
                // Avoid the clock tick itself. Use the same high-resolution clock for both checks.
                const struct timespec next = { .tv_sec = now.tv_sec + 1, .tv_nsec = 100000000 };
                if (clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &next, NULL) != 0 ||
                    clock_gettime(CLOCK_REALTIME, &start) != 0)
                {
                    exit(1);
                }
            }
            compile(&c, argv[2], argv[4], strcmp(argv[6], "opt") == 0);
            compile(&c, argv[3], argv[5], strcmp(argv[6], "opt") == 0);
            if (i == WF_CORPUS_LNK)
            {
                struct timespec end;
                if (clock_gettime(CLOCK_REALTIME, &end) != 0 || end.tv_sec != start.tv_sec)
                {
                    fputs("lnk crossed a second boundary\n", stderr);
                    exit(1);
                }
                printf("lnk same second %ld.%09ld to %ld.%09ld\n", (long)start.tv_sec, start.tv_nsec, (long)end.tv_sec, end.tv_nsec);
            }
            printf("%s %s %u objects\n", c.kind->label, hash, c.units.count);
        }
    }
    return 0;
}
