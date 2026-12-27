// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Separate, non-qualifying measurement for #6528. No measurement of a compiler.
// The production corpus loader and check see the exact same tree in both arms.
// Compare every file's length and all 256 bits, including the final manifest text.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <inttypes.h>
#include <sys/mman.h>
#include "cli_objrecord.h"

typedef struct
{
    uint64_t bytes;
    char hex[65];
} Digest;

typedef struct
{
    uint64_t total, checking, hashing, bytes;
    unsigned count;
    char hash[17];
    Digest sequence[32768];
} Result;

static Result* current;
static unsigned char* (*provider)(const unsigned char*, size_t, unsigned char*);
static uint64_t wfb_now_ns(void);

static void timed_digest(const uint8_t* data, uint64_t bytes, char hex[65])
{
    const uint64_t t = wfb_now_ns();
    if (provider)
    {
        unsigned char digest[32];
        if (provider(data, bytes, digest) != digest)
        {
            __builtin_trap();
        }
        const char* digits = "0123456789abcdef";
        for (int i = 0; i < 32; i++)
        {
            hex[2 * i] = digits[digest[i] >> 4];
            hex[2 * i + 1] = digits[digest[i] & 15];
        }
        hex[64] = '\0';
    }
    else
    {
        wf_sha256_hex(data, bytes, hex);
    }
    current->hashing += wfb_now_ns() - t;
    if (current->count == sizeof(current->sequence) / sizeof(*current->sequence))
    {
        __builtin_trap();
    }
    Digest* d = &current->sequence[current->count++];
    d->bytes = bytes;
    memcpy(d->hex, hex, sizeof(d->hex));
    current->bytes += bytes;
}

#define wf_sha256_hex timed_digest
#include "corpora.h"
#undef wf_sha256_hex
#define main unused_bench_main
#include "bench.c"
#undef main

static void measure(WfCorpusId which, int alternate, Result* out)
{
    static const WfCorpusId order[WF_CORPORA] = {
        WF_CORPUS_SQLITE3, WF_CORPUS_LUA33, WF_CORPUS_MUSL1336, WF_CORPUS_CTEST220, WF_CORPUS_RADDBG, WF_CORPUS_RADBIN, WF_CORPUS_LNK, WF_CORPUS_SHELL,
    };
    current = out;
    const uint64_t start = wfb_now_ns();
    if (alternate)
    {
        // Charge dynamic loading and initialization to this arm in every fresh process.
        void* lib = dlopen("libcrypto.so.3", RTLD_LOCAL | RTLD_NOW);
        provider = lib ? dlsym(lib, "SHA256") : NULL;
        if (!provider)
        {
            _exit(10);
        }
    }
    const WfCorporaRoots roots = wfb_corpora_roots();
    for (unsigned j = 0; j < WF_CORPORA; j++)
    {
        WfCorpus corpus = wf_corpora_load(&roots, order[j]);
        if (which == order[j])
        {
            const uint64_t t = wfb_now_ns();
            const char* wrong = wf_corpora_check(&corpus, out->hash);
            out->checking = wfb_now_ns() - t;
            if (wrong)
            {
                _exit(11);
            }
        }
    }
    out->total = wfb_now_ns() - start;
    _exit(out->count ? 0 : 12);
}

static void pair(WfCorpusId which, unsigned pad, Result* results)
{
    const unsigned reverse = (pad + which) & 1u;
    for (unsigned i = 0; i < 2; i++)
    {
        const unsigned alt = reverse ^ i;
        Result* out = results + alt;
        out->hashing = out->total = out->checking = out->bytes = out->count = 0;
        const pid_t child = fork();
        if (child == 0)
        {
            measure(which, (int)alt, out);
        }
        int status = 0;
        if (child < 0 || waitpid(child, &status, 0) != child || status != 0)
        {
            fprintf(stderr, "check-cost: child failed at %u/%d, status %d\n", pad, which, status);
            exit(2);
        }
    }
    if (results[0].count != results[1].count || strcmp(results[0].hash, results[1].hash) ||
        memcmp(results[0].sequence, results[1].sequence, sizeof(Digest) * results[0].count))
    {
        fputs("check-cost: different digest sequence\n", stderr);
        exit(3);
    }
    const Result* a = results;
    const Result* b = results + 1;
    printf("%u\t%s\t%s\t%u\t%" PRIu64 "\t%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
           pad, wf_corpus_kinds[which].label, reverse ? "BA" : "AB", b->count, b->bytes, b->hash,
           a->total, a->checking, a->hashing, b->total, b->checking, b->hashing);
    fflush(stdout);
}

int main(int argc, char** argv)
{
    cpu_set_t allowed;
    CPU_ZERO(&allowed);
    if (argc != 2 || !getenv("BUSTER_CAMPAIGN_DIRECTORY") || sched_getaffinity(0, sizeof(allowed), &allowed) ||
        CPU_COUNT(&allowed) != 1 || !CPU_ISSET(2, &allowed))
    {
        exit(2);
    }
    const unsigned n = (unsigned)atoi(argv[1]);
    Result* results = mmap(NULL, 2 * sizeof(Result), PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_SHARED, -1, 0);
    if (results == MAP_FAILED || n < 1 || n > 8)
    {
        exit(2);
    }
    memset(results, 0, 2 * sizeof(Result));
    puts("position\tcorpus\torder\tdigests\tbytes\thash\tA_total_ns\tA_check_ns\tA_hash_ns\tB_total_ns\tB_check_ns\tB_hash_ns");
    fflush(stdout);
    for (unsigned pad = 0; pad < n; pad++)
    {
        for (unsigned c = 0; c < WF_CORPORA; c++)
        {
            pair((WfCorpusId)c, pad, results);
        }
    }
    return munmap(results, 2 * sizeof(Result)) || ferror(stdout);
}
