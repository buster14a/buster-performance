// Count minor faults and peak resident memory per driver and corpus. No timing.
// From the Buster tree, clang -O2 -Wall -Wextra -Werror -I. /path/to/peak.c -o build/peak
// Arguments are absolute paths to inputs, a scratch directory, base, head, then RAD header flags.
#define _GNU_SOURCE
#include "src/buster/tools/dev/corpora.h"
#include <sys/resource.h>

static bool measure(const WfCorpus* corpus, const char* scratch, char* driver, unsigned arm, unsigned round, bool opt)
{
    WfTexts av = { 0 };
    wf_texts_add(&av, driver);
    for (unsigned i = 0u; i < corpus->flags.count; ++i)
    {
        wf_texts_add(&av, corpus->flags.items[i]);
    }
    if (opt)
    {
        wf_texts_add(&av, "--wf-opt");
        wf_texts_add(&av, "-O2");
    }
    for (unsigned i = 0u; i < corpus->units.count; ++i)
    {
        wf_texts_add(&av, corpus->units.items[i]);
    }
    if (corpus->directory != NULL)
    {
        wf_texts_add(&av, "-o");
        wf_texts_add(&av, wf_corpora_text("%s/out.o", scratch));
    }
    fflush(stdout);
    const pid_t pid = fork();
    if (pid == 0)
    {
        if (chdir(corpus->directory != NULL ? corpus->directory : scratch) == 0)
        {
            execv(driver, av.items);
        }
        perror(driver);
        _exit(127);
    }
    int status = 0;
    struct rusage usage = { 0 };
    const bool ok = pid > 0 && wait4(pid, &status, 0, &usage) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    if (ok)
    {
        printf("%s\t%s\t%s\t%u\t%ld\t%ld\t%ld\n", corpus->kind->label, opt ? "opt" : "cc",
               arm == 0u ? "base" : "head", round, usage.ru_maxrss, usage.ru_minflt, usage.ru_majflt);
    }
    free(av.items);
    return ok;
}

int main(int argc, char** argv)
{
    bool ok = argc >= 6;
    if (ok)
    {
        const WfCorporaRoots roots = {
            .corpus = wf_corpora_text("%s/corpus", argv[1]),
            .lua = wf_corpora_text("%s/lua/src", argv[1]),
            .ctest = wf_corpora_text("%s/c-testsuite/tests/single-exec", argv[1]),
            .rad = wf_corpora_text("%s/raddebugger", argv[1]),
            .headers = argv + 5,
            .header_count = (uint32_t)argc - 5u,
        };
        puts("corpus\tdriver\tarm\tround\tpeak_KiB\tminor_faults\tmajor_faults");
        for (unsigned g = 0u; g < WF_CORPORA && ok; ++g)
        {
            const WfCorpus corpus = wf_corpora_load(&roots, (WfCorpusId)g);
            char hash[17];
            const char* const wrong = wf_corpora_check(&corpus, hash);
            if (wrong != NULL)
            {
                fprintf(stderr, "%s\n", wrong);
                ok = false;
            }
            for (unsigned opt = 0u; opt < 2u && ok; ++opt)
            {
                for (unsigned i = 0u; i < 6u && ok; ++i)
                {
                    const unsigned arm = (i ^ (i >> 1u)) & 1u;
                    char* const driver = wf_corpora_text("%s/buster-%s", argv[3 + arm], opt != 0u ? "opt" : "cc");
                    ok = measure(&corpus, argv[2], driver, arm, i / 2u, opt != 0u);
                }
            }
        }
    }
    return ok ? 0 : 1;
}
