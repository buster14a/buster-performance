// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Validate the relaxed bound against direct enumeration on small observed
// frames. Check every non-compacting plan against the per-function bound.
// Count work for the proposed bounded pass without timing the offline model.
#define BUSTER_EXAMINE
#include "plans.c"

typedef struct Study Study;
struct Study
{
    uint64_t checked;
    uint64_t enumerated;
    uint64_t eligible;
    uint64_t words;
    uint64_t all;
    uint64_t active;
    uint64_t clipped;
    uint64_t ranked;
    uint64_t winners;
    uint64_t scans;
    uint64_t vectors;
    bool hits;
    bool detail;
};

// An optimum with only eight-byte alignment has a permutation with no
// holes. Try every permutation. Recompute the reach of every interior
// displacement directly, without the histogram or the knapsack recurrence.
static void permute(const Frame* f, uint32_t used, uint32_t cursor, uint32_t* depths, Pair* best)
{
    if (cursor >= 128 || used == (1u << f->n) - 1u)
    {
        Pair near = { 0 };
        for (uint32_t j = 0; j < f->site_count; j += 1)
        {
            const Site s = f->sites[j];
            if ((used & (1u << s.item)) && depths[s.item] - s.into <= 128)
            {
                near = plus(near, s.cost);
            }
        }
        *best = maximum(*best, near);
    }
    else
    {
        for (uint32_t i = 0; i < f->n; i += 1)
        {
            if (!(used & (1u << i)))
            {
                depths[i] = align_up(cursor + f->items[i].size, 8);
                permute(f, used | (1u << i), depths[i], depths, best);
            }
        }
    }
}

static void audit(const Frame* f, Limit mixed, Study* s)
{
    if (f->n <= 8 && f->n != 0)
    {
        Pair best = { 0 };
        uint32_t depths[8] = { 0 };
        permute(f, 0, f->bias, depths, &best);
        Pair before = { 0 };
        for (uint32_t k = LOCAL; k <= COLOR; k += 1)
        {
            before = plus(before, subtract(f->refs[k], f->deep[k]));
        }
        const Pair want = plus(before, mixed.whole);
        require(best.sites == want.sites && best.hits == want.hits, "enumeration vs DP", f->n);
        s->enumerated += 1;
    }
}

static void study(const Frame* f, void* context)
{
    Study* const s = context;
    if (eligible(f))
    {
        Limit bounds[3] = { 0 };
        Result results[PLAN_COUNT] = { 0 };
        evaluate_limit(f, bounds);
        evaluate(f, results);
        audit(f, bounds[2], s);
        s->checked += 1;
        for (Plan i = 0; i < PLAN_COUNT; i += 1)
        {
            const Result* const r = &results[i];
            const Pair best = bounds[i <= PROFILE ? 0 : i == ORDER ? 1 : 2].whole;
            require(i == PACK || (r->shorter.sites <= best.sites + r->longer.sites &&
                                  r->shorter.hits <= best.hits + r->longer.hits), "plan vs bound", i);
        }
        // Model a second live-alloca mask scan for eligible extents only.
        if (f->local_count != 0 && f->items[f->local_count - 1].depth > 80)
        {
            s->eligible += 1;
            s->words += (f->ir + 63) / 64;
            s->all += f->local_count;
            if (f->local_count >= 2)
            {
                const uint32_t count = f->local_count < 256 ? f->local_count : 256;
                Rank items[256];
                for (uint32_t i = 0; i < count; i += 1)
                {
                    items[i] = priority(&f->items[i], i, WINDOW256);
                }
                qsort(items, count, sizeof(*items), compare_rank);
                uint32_t used = 0;
                uint32_t end = 0;
                while (used < count && end < 128 && items[used].score != 0)
                {
                    const Item* const it = &f->items[items[used++].index];
                    end = align_up(end + it->size, it->align);
                }
                require(used <= 16, "more than 16 winners", used);
                const uint32_t scans = used + (used < count && end < 128);
                s->active += 1;
                s->clipped += count < f->local_count;
                s->ranked += count;
                s->winners += used;
                s->scans += scans;
                s->vectors += scans * ((count + 15) / 16);
                if (s->detail)
                {
                    const Result r = results[WINDOW256];
                    printf("%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%ld\t%ld\n", f->name, f->bias, f->local_count,
                           count, used, r.skipped, r.moved, f->items[count - 1].depth,
                           3 * ((int64_t)r.shorter.sites - (int64_t)r.longer.sites),
                           (int64_t)r.shorter.hits - (int64_t)r.longer.hits);
                }
            }
        }
    }
}

int main(int argc, char** argv)
{
    Image image = { 0 };
    load_sample(&image, argc, argv);
    Study s = { .hits = image.hits != NULL, .detail = getenv("DETAIL") != NULL };
    require(!s.detail || s.hits, "detail requires hits", argc);
    if (s.detail)
    {
        puts("function\tbias\tlocals\twindow\twinners\tgrowth_reject\tmoved\tdepth\tnet_bytes\tnet_hits");
    }
    frames(&image, argv[2], study, &s);
    if (!s.detail)
    {
        puts("checked\tenumerated\teligible\twords\tlocals\tactive\tclipped\tranked\twinners\tscans\tkey_vectors");
        printf("%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n", s.checked, s.enumerated,
               s.eligible, s.words, s.all, s.active, s.clipped, s.ranked, s.winners, s.scans, s.vectors);
    }
    release(&image);
    return EXIT_SUCCESS;
}
