// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Sensitivity to loop weighting, using the verifier's independent enumeration
// of live users at K-Match. Only the score differs across proposals.
#define BUSTER_EXAMINE
#include "plans.c"

enum
{
    SERIES = 6,
};
static const char* const policy[SERIES] = {
    "uniform",
    "inside2",
    "inside4",
    "linear",
    "power2",
    "power10",
};
static const uint32_t weights[SERIES][5] = {
    { 1, 1, 1, 1, 1 },
    { 1, 2, 2, 2, 2 },
    { 1, 4, 4, 4, 4 },
    { 1, 2, 3, 4, 5 },
    { 1, 2, 4, 8, 16 },
    { 1, 10, 100, 1000, 10000 },
};

typedef struct Histogram Histogram;
struct Histogram
{
    uint32_t fn;
    uint32_t i;
    uint32_t count;
    uint32_t depth[5];
};

typedef struct Frequency Frequency;
struct Frequency
{
    Result results[SERIES];
    FILE* trace;
    FILE* counts;
    uint64_t checked;
    uint64_t mismatches;
    uint64_t functions;
    uint64_t rows;
    uint64_t uses;
    uint64_t nested;
};

static Histogram check(Frequency* state, uint32_t fn, uint32_t i)
{
    Histogram h;
    require(fread(&h, sizeof(h), 1, state->counts) == 1 && h.fn == fn && h.i == i, "missing or wrong row", i);
    uint64_t total = 0;
    for (uint32_t j = 0; j < 5; j += 1)
    {
        total += h.depth[j];
    }
    require(h.count == total, "invalid histogram", i);
    return h;
}

static void evaluate_loops(const Frame* f, void* context)
{
    Frequency* const state = context;
    Histogram* const hist = allocate(f->local_count, sizeof(*hist));
    Row r;
    require(fread(&r, sizeof(r), 1, state->trace) == 1 && r.tag == 'B' && r.b == f->ir, "function header", f->ir);
    const uint32_t fn = r.a;
    const bool study = eligible(f) && f->local_count >= 6 && f->items[f->local_count - 1].depth > 80;
    uint32_t seen = 0;
    do
    {
        require(fread(&r, sizeof(r), 1, state->trace) == 1, "truncated frame trace", fn);
        if (r.tag == 'A')
        {
            require(seen < f->local_count && f->items[seen].uses == r.d, "wrong local", seen);
            hist[seen] = check(state, fn, r.e);
            state->checked += 1;
            state->mismatches += hist[seen].count != r.d;
            if (study)
            {
                state->uses += r.d;
                state->nested += hist[seen].count - hist[seen].depth[0];
            }
            seen += 1;
        }
    } while (r.tag != 'F');
    require(seen == f->local_count && check(state, fn, f->ir).count == 0, "function trailer", fn);
    if (study)
    {
        Replay p = {
            .order = allocate(f->n, sizeof(Rank)),
            .depth = allocate(f->n, sizeof(uint32_t)),
            .size = allocate(f->n, sizeof(uint32_t)),
            .seen = allocate(f->n, sizeof(bool)),
        };
        state->functions += 1;
        state->rows += f->ir;
        for (uint32_t w = 0; w < SERIES; w += 1)
        {
            for (uint32_t i = 0; i < seen; i += 1)
            {
                uint64_t score = 0;
                for (uint32_t k = 0; k < 5; k += 1)
                {
                    score += (uint64_t)hist[i].depth[k] * weights[w][k];
                }
                f->items[i].uses = score < 65535 ? (uint32_t)score : 65535;
            }
            accumulate(f, &state->results[w], propose(f, &p, WINDOW256));
        }
        free(p.seen);
        free(p.size);
        free(p.depth);
        free(p.order);
    }
    free(hist);
}

int main(int argc, char** argv)
{
    require(argc == 4 || argc == 6, "usage: loops BASE.o BASE.frames HIST [EXE CG]", argc);
    Image image = { 0 };
    decode(&image, argv[1]);
    if (argc == 6)
    {
        count_executed(&image, argv[4], argv[5]);
    }
    Frequency state = {
        .trace = fopen(argv[2], "rb"),
        .counts = fopen(argv[3], "rb"),
    };
    require(state.trace != NULL && state.counts != NULL, "missing input", 0);
    frames(&image, argv[2], evaluate_loops, &state);
    require(fgetc(state.counts) == EOF && feof(state.counts) && !ferror(state.counts), "surplus bytes", state.checked);
    require(state.mismatches == 0, "disagreement with K-Match use count", state.mismatches);
    puts("weights\tchecked\tfunctions\trows\tuses\tin_loops\tshorter\tlonger\tnet_bytes\tlosing_fns\tshorter_hits\tlonger_hits\tnet_hits\tlosing_hot");
    for (uint32_t w = 0; w < SERIES; w += 1)
    {
        const Result* const a = &state.results[w];
        printf("%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%ld\t%u", policy[w], state.checked, state.functions, state.rows,
               state.uses, state.nested, a->shorter.sites, a->longer.sites,
               3 * ((int64_t)a->shorter.sites - (int64_t)a->longer.sites), a->lost_sites);
        if (image.hits != NULL)
        {
            printf("\t%lu\t%lu\t%ld\t%u\n", a->shorter.hits, a->longer.hits, (int64_t)a->shorter.hits - (int64_t)a->longer.hits,
                   a->lost_hits);
        }
        else
        {
            puts("\t-\t-\t-\t-");
        }
    }
    fclose(state.counts);
    fclose(state.trace);
    release(&image);
    return 0;
}
