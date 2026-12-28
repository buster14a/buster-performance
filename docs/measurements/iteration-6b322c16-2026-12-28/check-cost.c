// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// From the directory of fetch-pinned wavefront, with one corpus number, 0 to 7.
#define _GNU_SOURCE
#include "corpora.h"
#include <time.h>

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return ts.tv_sec * 1000000000ull + ts.tv_nsec;
}

int main(int argc, char** argv)
{
    if (argc != 2 || strlen(argv[1]) != 1u || argv[1][0] < '0' || argv[1][0] > '7')
    {
        fprintf(stderr, "usage: check-cost N (0..7)\n");
        exit(2);
    }
    const WfCorporaRoots roots = {
        .corpus = "corpus",
        .lua = "lua/src",
        .ctest = "c-testsuite/tests/single-exec",
        .rad = "raddebugger",
    };
    WfCorpus corpora[WF_CORPORA];
    const uint64_t start = now_ns();
    const int id = atoi(argv[1]);
    for (int i = 0; i < WF_CORPORA; i += 1)
    {
        corpora[i] = wf_corpora_load(&roots, i);
    }
    char digest[17];
    const char* wrong = wf_corpora_check(&corpora[id], digest);
    const uint64_t elapsed = now_ns() - start;
    printf("%s\t%s\t%lu\n", corpora[id].kind->label, digest, elapsed);
    if (wrong != NULL)
    {
        fprintf(stderr, "%s\n", wrong);
    }
    return wrong != NULL;
}
