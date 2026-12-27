// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Relax alignment to eight bytes, keep the prologue, and give the layouts
// hindsight separately on sites and on hits. No packing gain, no code changes.
#include "frame.c"

typedef struct Limit Limit;
struct Limit
{
    Pair deep;
    Pair cell;
    Pair whole;
};

static uint64_t bigger(uint64_t a, uint64_t b)
{
    return a > b ? a : b;
}

static Pair maximum(Pair a, Pair b)
{
    return (Pair){ bigger(a.sites, b.sites), bigger(a.hits, b.hits) };
}

static Pair subtract(Pair a, Pair b)
{
    require(a.sites >= b.sites && a.hits >= b.hits, "bound tighter than observed layout", a.sites);
    return (Pair){ a.sites - b.sites, a.hits - b.hits };
}

static bool eligible(const Frame* f)
{
    return !f->indirect && !f->unshared && !f->dynamic && !f->special;
}

// A whole layout has at most one object crossing the disp8 boundary.
// dp[0] admits only whole objects. dp[1] also permits one shallow prefix
// of one object. No requirement that the distant remainder can be packed.
// The cell relaxation even allows non-adjacent cells to move separately.
static void limit(const Frame* f, uint32_t first, uint32_t last, uint32_t begin, Limit* total)
{
    Pair dp[2][17] = { 0 };
    Pair cell[17] = { 0 };
    Pair near = { 0 };
    const uint32_t capacity = f->bias + begin < 128 ? (128 - f->bias - begin) / 8 : 0;
    for (uint32_t j = 0; j < f->site_count; j += 1)
    {
        const Site s = f->sites[j];
        if (first <= s.item && s.item < last)
        {
            if (f->bias + f->items[s.item].depth - s.into <= 128)
            {
                near = plus(near, s.cost);
            }
            else
            {
                total->deep = plus(total->deep, s.cost);
            }
        }
    }
    for (uint32_t i = first; i < last; i += 1)
    {
        const Item* const it = &f->items[i];
        const uint32_t cost = align_up(it->size, 8) / 8;
        Pair prefix[17] = { 0 };
        for (uint32_t j = 1; j <= capacity && j <= cost; j += 1)
        {
            const Pair w = it->cells[j - 1];
            prefix[j] = plus(prefix[j - 1], w);
            for (uint32_t k = capacity; k > 0; k -= 1)
            {
                cell[k] = maximum(cell[k], plus(cell[k - 1], w));
            }
        }
        // Cells beyond the first 16 cannot enter a short prefix. Account
        // for them too in the fully splittable relaxation below.
        for (uint32_t k = capacity; k > 0; k -= 1)
        {
            if (cost <= k)
            {
                dp[0][k] = maximum(dp[0][k], plus(dp[0][k - cost], it->all));
                dp[1][k] = maximum(dp[1][k], plus(dp[1][k - cost], it->all));
            }
            for (uint32_t j = 1; j < cost && j <= k; j += 1)
            {
                dp[1][k] = maximum(dp[1][k], plus(dp[0][k - j], prefix[j]));
            }
        }
    }
    // Regroup the deeper cells by operand start, irrespective of width.
    // Allocate by the number of sites, even for a sparse very large frame.
    for (uint32_t j = 0; j < f->site_count; j += 1)
    {
        const Site s = f->sites[j];
        if (first <= s.item && s.item < last)
        {
            const uint32_t n = align_up(f->items[s.item].size, 8) / 8;
            const uint32_t c = s.into / 8;
            if (n - 1 - c >= capacity)
            {
                bool seen = false;
                Pair w = { 0 };
                for (uint32_t h = 0; h < f->site_count; h += 1)
                {
                    const Site t = f->sites[h];
                    if (s.item == t.item && c == t.into / 8)
                    {
                        w = plus(w, t.cost);
                        seen |= h < j;
                    }
                }
                if (!seen)
                {
                    for (uint32_t k = capacity; k > 0; k -= 1)
                    {
                        cell[k] = maximum(cell[k], plus(cell[k - 1], w));
                    }
                }
            }
        }
    }
    const Pair whole = dp[1][capacity];
    require(whole.sites <= cell[capacity].sites && whole.hits <= cell[capacity].hits, "cell bound", f->n);
    total->cell = plus(total->cell, subtract(cell[capacity], near));
    total->whole = plus(total->whole, subtract(whole, near));
}

static void evaluate_limit(const Frame* f, void* context)
{
    Limit* const totals = context;
    if (eligible(f))
    {
        limit(f, 0, f->local_count, 0, &totals[0]);
        limit(f, f->n - f->slot_count, f->n, f->area, &totals[1]);
        limit(f, 0, f->n, 0, &totals[2]);
    }
}

#ifndef BUSTER_PLANS
int main(int argc, char** argv)
{
    Image image = { 0 };
    load_sample(&image, argc, argv);
    Limit totals[3] = { 0 };
    frames(&image, argv[2], evaluate_limit, totals);
    puts("region\tdeep\tcell_gain\twhole_gain\twhole_bytes\tdeep_hits\tcell_hit_gain\twhole_hit_gain");
    const char* const names[] = { "locals", "colors", "mixed" };
    for (uint32_t i = 0; i < 3; i += 1)
    {
        const Limit t = totals[i];
        printf("%s\t%lu\t%lu\t%lu\t%lu", names[i], t.deep.sites, t.cell.sites, t.whole.sites, 3 * t.whole.sites);
        if (image.hits != NULL)
        {
            printf("\t%lu\t%lu\t%lu\n", t.deep.hits, t.cell.hits, t.whole.hits);
        }
        else
        {
            puts("\t-\t-\t-");
        }
    }
    release(&image);
    return EXIT_SUCCESS;
}
#endif
