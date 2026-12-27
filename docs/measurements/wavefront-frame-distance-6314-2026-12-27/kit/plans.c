// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Offline counterfactuals only. Leave instruction selection, prefixes,
// variable-size objects and scratch space unchanged. Report gains and losses.
#define BUSTER_PLANS
#include "bounds.c"

typedef enum Plan Plan;
enum Plan
{
    SMALL,
    EARLY,
    DENSITY,
    FIVE,
    SIXTEEN,
    HOT,
    HOT_GUARD,
    HOT_PREFIX,
    POST,
    PROFILE,
    ORDER,
    PACK,
    BLOCK,
    BLOCK_PROFILE,
    MIX,
    MIX_PROFILE,
    PLAN_COUNT
};

static const char* const names[] = {
    "small",
    "early-uses",
    "early-density",
    "five",
    "hot16",
    "hot",
    "hot-guard",
    "hot-prefix",
    "local-sites",
    "local-hits",
    "slot-sites",
    "compact",
    "block-sites",
    "block-hits",
    "mixed-sites",
    "mixed-hits",
};

typedef struct Rank Rank;
struct Rank
{
    uint32_t index;
    uint32_t denom;
    uint64_t score;
};

typedef struct Delta Delta;
struct Delta
{
    Pair shorter;
    Pair longer;
    uint32_t moved;
    bool grew;
    bool refused;
};

typedef struct Result Result;
struct Result
{
    uint32_t changed;
    uint32_t moved;
    uint32_t skipped;
    uint32_t refused;
    uint32_t lost_sites;
    uint32_t lost_hits;
    uint64_t max_loss;
    const char* worst;
    Pair shorter;
    Pair longer;
};

typedef struct Replay Replay;
struct Replay
{
    Rank* order;
    uint32_t* depth;
    uint32_t* size;
    bool* seen;
};

static int compare_rank(const void* a, const void* b)
{
    const Rank* const x = a;
    const Rank* const y = b;
    const uint64_t xy = x->score * y->denom;
    const uint64_t yx = y->score * x->denom;
    const int tie = (x->index > y->index) - (x->index < y->index);
    return xy != yx ? (xy < yx) - (xy > yx) : tie;
}

static Rank priority(const Item* it, uint32_t i, Plan plan)
{
    const uint32_t units = align_up(it->size, 8) / 8;
    const uint32_t uses = it->uses;
    Rank r = { .index = i, .denom = 1 };
    switch (plan)
    {
        case SMALL:
            r.score = units <= 2;
            break;
        case EARLY:
            r.score = uses;
            break;
        case DENSITY:
            r.score = uses;
            r.denom = units;
            break;
        case FIVE:
            r.score = units == 2 ? uses : 0;
            break;
        case SIXTEEN:
            r.score = units == 2 && uses >= 6;
            break;
        case HOT:
        case HOT_GUARD:
        case HOT_PREFIX:
            r.score = units <= 2 && uses >= 3 * units;
            break;
        case PROFILE:
        case MIX_PROFILE:
            r.score = it->all.hits;
            r.denom = units;
            break;
        case POST:
        case ORDER:
        case MIX:
            r.score = it->all.sites;
            r.denom = units;
            break;
        default:
            break;
    }
    return r;
}

static void accumulate(const Frame* f, Result* r, const Delta d)
{
    r->changed += d.moved != 0;
    r->moved += d.moved;
    r->skipped += d.grew;
    r->refused += d.refused;
    r->lost_sites += d.shorter.sites < d.longer.sites;
    r->lost_hits += d.shorter.hits < d.longer.hits;
    r->shorter = plus(r->shorter, d.shorter);
    r->longer = plus(r->longer, d.longer);
    if (d.longer.hits > d.shorter.hits && d.longer.hits - d.shorter.hits > r->max_loss)
    {
        r->max_loss = d.longer.hits - d.shorter.hits;
        r->worst = f->name;
    }
}

static Delta score(const Frame* f, Replay* p)
{
    Delta d = { 0 };
    uint32_t cursor = 0;
    memset(p->seen, 0, f->n * sizeof(*p->seen));
    for (uint32_t j = 0; j < f->n; j += 1)
    {
        const uint32_t i = p->order[j].index;
        require(i < f->n && !p->seen[i], "duplicate object", i);
        p->seen[i] = true;
        const Item* const it = &f->items[i];
        const uint32_t size = p->size[i];
        const bool half = size < it->size;
        const uint32_t align = half ? 8 : it->align;
        require(!half || (fits_half(it) && size == 8), "illegal split", i);
        require(p->depth[i] >= cursor + size && p->depth[i] % align == 0 &&
                p->depth[i] + f->bias < 0x7fff0000u, "overlap or misalignment", i);
        cursor = p->depth[i];
        d.moved += it->depth != p->depth[i];
    }
    require(cursor <= f->area + f->slot_count * 16, "scratch intrusion", f->n);
    for (uint32_t j = 0; j < f->site_count; j += 1)
    {
        const Site s = f->sites[j];
        const uint32_t i = s.item;
        require(s.into < p->depth[i] && s.into < align_up(p->size[i], 8), "illegal interior", j);
        const bool before = f->items[i].depth - s.into + f->bias <= 128;
        const bool after = p->depth[i] - s.into + f->bias <= 128;
        if (!before && after)
        {
            d.shorter = plus(d.shorter, s.cost);
        }
        else if (before && !after)
        {
            d.longer = plus(d.longer, s.cost);
        }
    }
    return d;
}

static void identity(const Frame* f, Replay* p)
{
    for (uint32_t i = 0; i < f->n; i += 1)
    {
        p->depth[i] = f->items[i].depth;
        p->size[i] = f->items[i].size;
        p->order[i] = (Rank){ .index = i, .denom = 1 };
    }
}

// Reorder only the given region. Count a growth rejection as no change.
// Five and hot-prefix bound how much goes ahead of the stable remainder.
static Delta propose(const Frame* f, Replay* p, Plan plan)
{
    const bool local = plan <= PROFILE;
    const bool slots = plan == ORDER || plan == PACK;
    const uint32_t lo = slots ? f->n - f->slot_count : 0;
    const uint32_t hi = local ? f->local_count : f->n;
    const uint32_t cap = local ? f->items[hi - 1].depth : f->area + f->slot_count * 16;
    identity(f, p);
    for (uint32_t i = lo; i < hi; i += 1)
    {
        p->order[i] = priority(&f->items[i], i, plan);
    }
    qsort(p->order + lo, hi - lo, sizeof(*p->order), compare_rank);
    if (plan == FIVE || plan == HOT_PREFIX)
    {
        uint32_t chosen = 0;
        uint32_t bytes = 0;
        while (chosen < hi && p->order[chosen].score > 0 && bytes < 80)
        {
            bytes = align_up(bytes + f->items[p->order[chosen].index].size, 8);
            chosen += 1;
        }
        for (uint32_t j = chosen; j < hi; j += 1)
        {
            p->order[j].score = 0;
        }
        qsort(p->order + chosen, hi - chosen, sizeof(*p->order), compare_rank);
    }
    uint32_t cursor = slots ? f->area : 0;
    int64_t predicted = 0;
    for (uint32_t j = lo; j < hi; j += 1)
    {
        const uint32_t i = p->order[j].index;
        const Item* const it = &f->items[i];
        const bool half = plan == PACK && fits_half(it);
        p->size[i] = half ? 8 : it->size;
        cursor = align_up(cursor + p->size[i], half ? 8 : it->align);
        p->depth[i] = cursor;
        for (uint32_t budget = 80; budget <= 128; budget += 16)
        {
            predicted += (int64_t)it->uses * ((cursor <= budget) - (it->depth <= budget));
        }
    }
    Delta d = { 0 };
    if (cursor > cap)
    {
        d.grew = true;
    }
    else if (plan == HOT_GUARD && predicted <= 0)
    {
        d.refused = true;
    }
    else
    {
        d = score(f, p);
    }
    return d;
}

// Keep the entire object region intact. Move a prefix of physical colors
// in front of it. Pick the best k with hindsight for one metric only.
static Delta block(const Frame* f, Replay* p, Plan plan)
{
    Delta best = { 0 };
    uint64_t gain = 0;
    const uint32_t slots = f->n - f->slot_count;
    for (uint32_t k = 1; k <= f->slot_count && f->bias + 16 * k <= 128; k += 1)
    {
        identity(f, p);
        for (uint32_t i = 0; i < k; i += 1)
        {
            p->order[i].index = slots + i;
            p->depth[slots + i] = 16 * (i + 1);
        }
        for (uint32_t i = 0; i < slots; i += 1)
        {
            p->order[k + i].index = i;
            p->depth[i] += 16 * k;
        }
        const Delta d = score(f, p);
        const uint64_t plus_count = plan == BLOCK ? d.shorter.sites : d.shorter.hits;
        const uint64_t minus_count = plan == BLOCK ? d.longer.sites : d.longer.hits;
        if (plus_count > minus_count + gain)
        {
            gain = plus_count - minus_count;
            best = d;
        }
    }
    return best;
}

static void evaluate(const Frame* f, void* context)
{
    Result* const results = context;
    if (eligible(f) && f->n > 0)
    {
        Replay p = {
            .order = allocate(f->n, sizeof(Rank)),
            .depth = allocate(f->n, sizeof(uint32_t)),
            .size = allocate(f->n, sizeof(uint32_t)),
            .seen = allocate(f->n, sizeof(bool)),
        };
        identity(f, &p);
        const Delta d = score(f, &p);
        require(d.moved == 0 && d.shorter.sites == 0 && d.longer.sites == 0, "identity", f->n);
        for (Plan plan = 0; plan < PLAN_COUNT; plan += 1)
        {
            const bool object = plan <= PROFILE && f->local_count >= 2 && f->items[f->local_count - 1].depth > 80;
            const bool colors = (plan == ORDER || plan == PACK) && f->slot_count >= 1 && f->area + f->bias < 128;
            const bool mixed = (plan == MIX || plan == MIX_PROFILE) && f->n >= 2;
            const bool rotate = (plan == BLOCK || plan == BLOCK_PROFILE) && f->area > 0;
            if (rotate)
            {
                accumulate(f, &results[plan], block(f, &p, plan));
            }
            else if (object || colors || mixed)
            {
                accumulate(f, &results[plan], propose(f, &p, plan));
            }
        }
        free(p.seen);
        free(p.size);
        free(p.depth);
        free(p.order);
    }
}

int main(int argc, char** argv)
{
    Image image = { 0 };
    load_sample(&image, argc, argv);
    Result totals[PLAN_COUNT] = { 0 };
    frames(&image, argv[2], evaluate, totals);
    puts("plan\tchanged_fns\tmoved\tgrowth_reject\tguard_reject\tshorter\tlonger\tnet_bytes\tlosing_fns\tshorter_hits\tlonger_hits\tnet_hits\tlosing_hit_fns\tworst_loss\tworst_function");
    for (Plan i = 0; i < PLAN_COUNT; i += 1)
    {
        const Result* const r = &totals[i];
        if (image.hits != NULL || (i != PROFILE && i != MIX_PROFILE && i != BLOCK_PROFILE))
        {
            printf("%s\t%u\t%u\t%u\t%u\t%lu\t%lu\t%ld\t%u", names[i], r->changed, r->moved, r->skipped, r->refused,
                   r->shorter.sites, r->longer.sites, ((int64_t)r->shorter.sites - (int64_t)r->longer.sites) * 3, r->lost_sites);
            if (image.hits != NULL)
            {
                printf("\t%lu\t%lu\t%ld\t%u\t%lu\t%s\n", r->shorter.hits, r->longer.hits, (int64_t)r->shorter.hits - (int64_t)r->longer.hits,
                       r->lost_hits, r->max_loss, r->worst != NULL ? r->worst : "-");
            }
            else
            {
                puts("\t-\t-\t-\t-\t-\t-");
            }
        }
    }
    release(&image);
    return EXIT_SUCCESS;
}
