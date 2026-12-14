// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Kernel-alone harness for the skipped-group warp (#4961, lever L-skip): replays every wf_warp_inactive_if call of a
// compile (WF_DUMP_WARP dump: bytes, recorded end and #elif results), checks a kernel's end positions against the
// recorded ones, and times it. Usage: skipk DUMP ref|cand REPS
#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct HElif HElif;
struct HElif
{
    uint64_t pos;
    uint64_t res;
};

static bool harness_elif(const HElif* el, uint32_t nel, uint64_t hpos)
{
    bool res = false;
    bool found = false;
    for (uint32_t i = 0u; i < nel; i += 1u)
    {
        if (el[i].pos == hpos)
        {
            res = el[i].res != 0u;
            found = true;
        }
    }
    if (!found)
    {
        fprintf(stderr, "unrecorded #elif at %llu\n", (unsigned long long)hpos);
        exit(2);
    }
    return res;
}

#include "ref_warp.inc"
#include "cand_warp.inc"

typedef struct Rec Rec;
struct Rec
{
    const uint8_t* src;
    uint64_t n;
    uint64_t out;
    bool allow;
    const HElif* el;
    uint32_t nel;
};

int main(int argc, char** argv)
{
    if (argc < 4) return 1;
    FILE* f = fopen(argv[1], "rb");
    if (f == NULL) return 1;
    fseek(f, 0, SEEK_END);
    const long fsz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* const raw = malloc((size_t)fsz);
    if (fread(raw, 1, (size_t)fsz, f) != (size_t)fsz) return 1;
    fclose(f);
    // Each record's bytes go to one arena with 1 KB of zeros after each, as the engine pads its source.
    uint8_t* const arena = calloc(1, (size_t)fsz + 4096u * 1024u);
    Rec* const recs = calloc(8192u, sizeof(Rec));
    uint32_t nrec = 0u;
    uint64_t total = 0u;
    long off = 0;
    uint64_t aoff = 0u;
    while (off < fsz && nrec < 8192u)
    {
        uint64_t hdr[6];
        memcpy(hdr, raw + off, sizeof(hdr));
        off += (long)sizeof(hdr);
        Rec* const r = &recs[nrec++];
        r->n = hdr[1];
        r->out = hdr[2];
        r->allow = hdr[3] != 0u;
        r->nel = (uint32_t)hdr[4];
        r->el = (const HElif*)(raw + off);
        off += (long)(16u * hdr[4]);
        memcpy(arena + aoff, raw + off, r->n);
        r->src = arena + aoff;
        off += (long)r->n;
        aoff += (r->n + 1024u + 63u) & ~UINT64_C(63);
        total += r->out;
    }
    const bool cand = strcmp(argv[2], "cand") == 0;
    const uint32_t reps = (uint32_t)strtoul(argv[3], NULL, 10);
    uint32_t bad = 0u;
    for (uint32_t i = 0u; i < nrec; i += 1u)
    {
        const Rec* const r = &recs[i];
        const uint64_t got = cand ? cand_warp(r->src, 0u, r->n, r->allow, r->el, r->nel) : ref_warp(r->src, 0u, r->n, r->allow, r->el, r->nel);
        if (got != r->out)
        {
            if (bad < 5u) fprintf(stderr, "record %u: end %llu, recorded %llu\n", i, (unsigned long long)got, (unsigned long long)r->out);
            bad += 1u;
        }
    }
    struct timespec t0, t1;
    uint64_t sink = 0u;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (uint32_t k = 0u; k < reps; k += 1u)
    {
        for (uint32_t i = 0u; i < nrec; i += 1u)
        {
            const Rec* const r = &recs[i];
            sink += cand ? cand_warp(r->src, 0u, r->n, r->allow, r->el, r->nel) : ref_warp(r->src, 0u, r->n, r->allow, r->el, r->nel);
        }
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    const double ns = (double)(t1.tv_sec - t0.tv_sec) * 1e9 + (double)(t1.tv_nsec - t0.tv_nsec);
    printf("%s: %u records, %llu skipped bytes, %u mismatches; %.3f ns/rep, %.4f ns/byte (sink %llu)\n", cand ? "cand" : "ref",
           nrec, (unsigned long long)total, bad, ns / reps, ns / reps / (double)total, (unsigned long long)(sink & 1u));
    return bad != 0u;
}
