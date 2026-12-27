// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Offline exact geometric ceiling under 8/16-byte alignment, bounded by the
// existing end of the movable region. The two objectives are independent.
#define BUSTER_EXAMINE
#include "plans.c"

enum
{
    CAP = 16,
    BUCKETS = CAP + 1,
    STATES = BUCKETS * BUCKETS * BUCKETS * (CAP / 2 + 1),
    SCOPES = 4,
};

// One unit is eight bytes. "Odd" refers to size rounded up to units.
typedef struct Set Set;
struct Set
{
    uint32_t units;
    uint32_t odd8;
    uint32_t odd16;
    uint32_t even16;
};

typedef struct State State;
struct State
{
    uint64_t trial;
    Set set;
    Pair best;
    State* next;
};

typedef struct Work Work;
struct Work
{
    uint64_t trial;
    State* heads[BUCKETS];
    State states[STATES];
};

typedef struct Summary Summary;
struct Summary
{
    uint64_t functions;
    uint64_t exhaustive;
    uint64_t tightened;
    Pair relaxed;
    Pair aligned;
};

typedef struct Audit Audit;
struct Audit
{
    Work* w;
    Summary result[SCOPES];
};

static Set member(const Item* it)
{
    const uint32_t s = align_up(it->size, 8) / 8;
    require(it->align == 8 || it->align == 16, "unsupported alignment", it->align);
    return (Set){
        .units = s,
        .odd8 = it->align == 8 && (s & 1),
        .odd16 = it->align == 16 && (s & 1),
        .even16 = it->align == 16 && !(s & 1),
    };
}

static Set join(Set a, Set b)
{
    return (Set){
        .units = a.units + b.units,
        .odd8 = a.odd8 + b.odd8,
        .odd16 = a.odd16 + b.odd16,
        .even16 = a.even16 + b.even16,
    };
}

static Set remaining(Set a, Set b)
{
    require(a.units >= b.units && a.odd8 >= b.odd8 && a.odd16 >= b.odd16 && a.even16 >= b.even16, "repeated row", b.units);
    return (Set){
        .units = a.units - b.units,
        .odd8 = a.odd8 - b.odd8,
        .odd16 = a.odd16 - b.odd16,
        .even16 = a.even16 - b.even16,
    };
}

// To avoid a gap, every odd 16-aligned item needs an odd starting
// position. An odd 8-aligned item supplies one, as can the initial
// cursor. Put the even items at an even position. If the set is
// entirely even and starts odd, its first 16-aligned item needs a gap.
static uint32_t end_at(uint32_t start, Set set)
{
    const uint32_t odd = start & 1;
    const uint32_t available = set.odd8 + odd;
    const bool initial_gap = odd && set.odd8 == 0 && set.odd16 == 0 && set.even16 != 0;
    const uint32_t pad = set.odd16 > available ? set.odd16 - available : (uint32_t)initial_gap;
    return start + set.units + pad;
}

static void record(Work* w, Set s, Pair value)
{
    require(s.units <= CAP && s.odd8 + s.odd16 + 2 * s.even16 <= s.units, "bad signature", s.units);
    const uint32_t index = ((s.units * BUCKETS + s.odd8) * BUCKETS + s.odd16) * (CAP / 2 + 1) + s.even16;
    State* const entry = &w->states[index];
    if (entry->trial != w->trial)
    {
        entry->trial = w->trial;
        entry->set = s;
        entry->best = value;
        entry->next = w->heads[s.units];
        w->heads[s.units] = entry;
    }
    else
    {
        entry->best = maximum(entry->best, value);
    }
}

// Choose the whole prefix in descending capacity order, reserving X for
// the only possible crossing. Insert and skip compete in the same table.
static Pair choose(Work* w, const Item* items, uint32_t n, uint32_t x, uint32_t cap, uint32_t limit, Set all)
{
    const Set cross = x < n ? member(items + x) : (Set){ 0 };
    Pair values[BUCKETS] = { 0 };
    for (uint32_t k = 1; k <= cap && k <= cross.units; k += 1)
    {
        values[k] = plus(values[k - 1], items[x].cells[k - 1]);
    }
    w->trial += 1;
    memset(w->heads, 0, sizeof(w->heads));
    record(w, (Set){ 0 }, (Pair){ 0 });
    for (uint32_t i = 0; i < n; i += 1)
    {
        const Set b = member(items + i);
        if (i != x && b.units <= cap)
        {
            for (int t = (int)(cap - b.units); t >= 0; t -= 1)
            {
                for (State* z = w->heads[t]; z != NULL; z = z->next)
                {
                    record(w, join(z->set, b), plus(z->best, items[i].all));
                }
            }
        }
    }
    Pair best = { 0 };
    for (uint32_t t = 0; t <= cap; t += 1)
    {
        for (const State* z = w->heads[t]; z != NULL; z = z->next)
        {
            const uint32_t p = end_at(0, z->set);
            const uint32_t q = end_at(p, cross);
            const uint32_t start = q - cross.units;
            // A whole X also occurs as part of a prefix. A fully distant
            // X belongs to the tail. Test those under x == n instead.
            if (p <= cap && (x == n || (start < cap && cap < q)))
            {
                const Set tail = remaining(all, join(z->set, cross));
                if (end_at(q, tail) <= limit)
                {
                    best = maximum(best, plus(z->best, values[x < n ? cap - start : 0]));
                }
            }
        }
    }
    return best;
}

// Independent check. Try every complete permutation, including its
// distant tail, and inspect original byte offsets rather than cell values.
static void exhaustive(const Frame* f, uint32_t first, uint32_t n, uint32_t used, uint32_t pos, uint32_t limit,
                       uint32_t* depths, Pair* best)
{
    if (used == (1u << n) - 1u)
    {
        Pair near = { 0 };
        for (uint32_t j = 0; j < f->site_count; j += 1)
        {
            const Site s = f->sites[j];
            if (s.item >= first && s.item - first < n && f->bias + depths[s.item - first] - s.into <= 128)
            {
                near = plus(near, s.cost);
            }
        }
        *best = maximum(*best, near);
    }
    else
    {
        for (uint32_t i = 0; i < n; i += 1)
        {
            if (!(used & (1u << i)))
            {
                const Item* const it = &f->items[first + i];
                depths[i] = align_up(pos + it->size, it->align);
                if (depths[i] <= limit)
                {
                    exhaustive(f, first, n, used | (1u << i), depths[i], limit, depths, best);
                }
            }
        }
    }
}

static Pair solve(const Frame* f, Work* w, Summary* totals, uint32_t first, uint32_t n, uint32_t begin, uint32_t end)
{
    Pair near = { 0 };
    Set all = { 0 };
    const Item* const items = f->items + first;
    const uint32_t cap = f->bias + begin >= 128 ? 0 : (128 - f->bias - begin) / 8;
    require(end >= begin && begin % 16 == 0 && end % 8 == 0, "region not in units", end);
    for (uint32_t k = 0; k < n; k += 1)
    {
        all = join(all, member(items + k));
    }
    for (uint32_t j = 0; j < f->site_count; j += 1)
    {
        const Site s = f->sites[j];
        if (s.item >= first && s.item - first < n && f->bias + f->items[s.item].depth - s.into <= 128)
        {
            near = plus(near, s.cost);
        }
    }
    const uint32_t extent = (end - begin) / 8;
    require(end_at(0, all) <= extent, "unpackable input", extent);
    Limit relaxed = { 0 };
    limit(f, first, first + n, begin, &relaxed);
    Pair best = near;
    if (cap > 0 && (relaxed.whole.sites != 0 || relaxed.whole.hits != 0))
    {
        best = choose(w, items, n, n, cap, extent, all);
        for (uint32_t x = 0; x < n; x += 1)
        {
            if (items[x].size > 8)
            {
                best = maximum(best, choose(w, items, n, x, cap, extent, all));
            }
        }
    }
    if (n <= 8 && n > 0)
    {
        Pair brute = { 0 };
        uint32_t depths[8] = { 0 };
        exhaustive(f, first, n, 0, begin, end, depths, &brute);
        require(brute.sites == best.sites && brute.hits == best.hits, "permutation disagreement", n);
        totals->exhaustive += 1;
    }
    const Pair gain = subtract(best, near);
    require(gain.sites <= relaxed.whole.sites && gain.hits <= relaxed.whole.hits, "relaxation violated", n);
    totals->functions += n != 0;
    totals->relaxed = plus(totals->relaxed, relaxed.whole);
    totals->aligned = plus(totals->aligned, gain);
    totals->tightened += gain.sites < relaxed.whole.sites || gain.hits < relaxed.whole.hits;
    return gain;
}

static void inspect(const Frame* f, void* context)
{
    Audit* const audit = context;
    if (eligible(f) && f->n > 0)
    {
        qsort(f->sites, f->site_count, sizeof(*f->sites), by_cell);
        const uint32_t nl = f->local_count;
        const uint32_t local_end = nl != 0 ? f->items[nl - 1].depth : 0;
        const uint32_t full = f->area + f->slot_count * 16;
        const uint32_t width = nl < 256 ? nl : 256;
        const Pair local = solve(f, audit->w, &audit->result[0], 0, nl, 0, local_end);
        solve(f, audit->w, &audit->result[1], f->n - f->slot_count, f->slot_count, f->area, full);
        solve(f, audit->w, &audit->result[2], 0, f->n, 0, full);
        if (width >= 6 && local_end > 80)
        {
            const Pair window = solve(f, audit->w, &audit->result[3], 0, width, 0, f->items[width - 1].depth);
            require(window.sites <= local.sites && window.hits <= local.hits, "prefix exceeds full choice", nl);
            Replay p = {
                .order = allocate(f->n, sizeof(Rank)),
                .depth = allocate(f->n, sizeof(uint32_t)),
                .size = allocate(f->n, sizeof(uint32_t)),
                .seen = allocate(f->n, sizeof(bool)),
            };
            const Delta d = propose(f, &p, WINDOW256);
            require(d.shorter.sites <= d.longer.sites + window.sites && d.shorter.hits <= d.longer.hits + window.hits,
                    "trial beats optimum", nl);
            free(p.seen);
            free(p.size);
            free(p.depth);
            free(p.order);
        }
    }
}

int main(int argc, char** argv)
{
    Image image = { 0 };
    load_sample(&image, argc, argv);
    Audit* const audit = allocate(1, sizeof(*audit));
    audit->w = allocate(1, sizeof(*audit->w));
    frames(&image, argv[2], inspect, audit);
    const char* const regions[] = { "locals", "colors", "mixed", "window" };
    puts("region\tfunctions\texhaustive\ttightened\tloose_bytes\taligned_bytes\tloose_hits\taligned_hits");
    for (uint32_t k = 0; k < SCOPES; k += 1)
    {
        const Summary s = audit->result[k];
        printf("%s\t%lu\t%lu\t%lu\t%lu\t%lu", regions[k], s.functions, s.exhaustive, s.tightened,
               3 * s.relaxed.sites, 3 * s.aligned.sites);
        if (image.hits != NULL)
        {
            printf("\t%lu\t%lu\n", s.relaxed.hits, s.aligned.hits);
        }
        else
        {
            puts("\t-\t-");
        }
    }
    free(audit->w);
    free(audit);
    release(&image);
    return 0;
}
