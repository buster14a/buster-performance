// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Filter the bounded replay by minimum number of live static allocations.
#define BUSTER_EXAMINE
#include "plans.c"

typedef struct Sampled Sampled;
struct Sampled
{
    uint64_t reached;
    uint64_t keys;
    uint64_t moved;
    uint64_t fns;
    uint64_t longer;
    uint64_t shorter;
    uint64_t losses;
    uint64_t avoided;
    uint64_t added;
};

enum
{
    CUTS = 9,
};
static const uint32_t minimum[CUTS] = {
    2,
    3,
    4,
    5,
    6,
    7,
    8,
    12,
    16,
};

static void consider(const Frame* f, void* context)
{
    Sampled* const totals = context;
    if (eligible(f) && f->local_count >= 2 && f->items[f->local_count - 1].depth > 80)
    {
        Replay p = {
            .order = allocate(f->n, sizeof(Rank)),
            .depth = allocate(f->n, sizeof(uint32_t)),
            .size = allocate(f->n, sizeof(uint32_t)),
            .seen = allocate(f->n, sizeof(bool)),
        };
        const Delta d = propose(f, &p, WINDOW256);
        for (uint32_t j = 0; j < CUTS; j += 1)
        {
            if (f->local_count >= minimum[j])
            {
                Sampled* const r = &totals[j];
                r->reached += 1;
                r->keys += f->local_count < 256 ? f->local_count : 256;
                r->fns += d.moved > 0;
                r->moved += d.moved;
                r->shorter += d.shorter.sites;
                r->longer += d.longer.sites;
                r->losses += d.shorter.sites < d.longer.sites;
                r->avoided += d.shorter.hits;
                r->added += d.longer.hits;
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
    Sampled totals[CUTS] = { 0 };
    const bool sample = argc == 5 && strcmp(argv[1], "--set") != 0;
    const bool group = argc >= 4 && strcmp(argv[1], "--set") == 0;
    require(group ? argc % 2 == 0 : argc == 3 || sample, "use OBJ FRAMES [EXE LOG] or --set OBJ FRAMES ...", argc);
    for (int i = group ? 2 : 1; i < (group ? argc : 2); i += 2)
    {
        Image image = { 0 };
        decode(&image, argv[i]);
        if (sample)
        {
            count_executed(&image, argv[3], argv[4]);
        }
        frames(&image, argv[i + 1], consider, totals);
        release(&image);
    }
    puts("minimum\treached\tkeys\tchanged_fns\tmoved\tshorter\tlonger\tnet_bytes\tlosing_fns\tshorter_hits\tlonger_hits\tnet_hits");
    for (uint32_t j = 0; j < CUTS; j += 1)
    {
        const Sampled r = totals[j];
        printf("%u\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%ld\t%lu", minimum[j], r.reached, r.keys, r.fns, r.moved, r.shorter, r.longer,
               3 * ((int64_t)r.shorter - (int64_t)r.longer), r.losses);
        if (sample)
        {
            printf("\t%lu\t%lu\t%ld\n", r.avoided, r.added, (int64_t)r.avoided - (int64_t)r.added);
        }
        else
        {
            puts("\t-\t-\t-");
        }
    }
    return EXIT_SUCCESS;
}
