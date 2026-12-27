// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
#include "frame.c"

typedef struct Totals Totals;
struct Totals
{
    uint64_t n;
    uint64_t ir;
    uint64_t pmops;
    uint64_t slots;
    uint64_t intervals;
    uint64_t kept;
    uint64_t shared;
    uint64_t special;
    uint64_t dynamic;
    uint64_t unshared;
    uint64_t indirect;
    uint64_t tail;
    uint64_t compact;
    uint64_t bins[3][6];
    uint64_t aligned[3];
    uint64_t items[3];
    Pair refs[KIND_COUNT];
    Pair deep[KIND_COUNT];
    Pair lea[KIND_COUNT];
};


static void record(const Frame* f, void* context)
{
    Totals* const t = context;
    t->n += 1;
    t->ir += f->ir;
    t->pmops += f->pmops;
    t->slots += f->slot_count;
    t->intervals += f->intervals;
    t->kept += f->kept;
    t->special += f->special;
    t->indirect += f->indirect;
    t->unshared += f->unshared;
    t->dynamic += f->dynamic;
    t->tail += f->tail;
    for (uint32_t j = 0; j < f->n; j += 1)
    {
        const Item* const it = &f->items[j];
        const uint32_t s = it->kind == COLOR ? it->widest : it->size;
        const uint32_t bin = (s > 8) + (s > 16) + (s > 32) + (s > 64) + (s > 128);
        t->bins[it->kind][bin] += 1;
        t->aligned[it->kind] += it->align == 16;
        t->items[it->kind] += 1;
        t->shared += it->members > 1;
        t->compact += fits_half(it);
    }
    for (uint32_t k = 0; k < KIND_COUNT; k += 1)
    {
        t->refs[k] = plus(t->refs[k], f->refs[k]);
        t->deep[k] = plus(t->deep[k], f->deep[k]);
        t->lea[k] = plus(t->lea[k], f->lea[k]);
    }
}

int main(int argc, char** argv)
{
    Image image = { 0 };
    load_sample(&image, argc, argv);
    Totals t = { 0 };
    frames(&image, argv[2], record, &t);
    printf("functions\tir\tphysical\tslots\tintervals\tkept\tshared\thalf\tunknown_functions\tdynamic\tunshared\tindirect\trounded_tail\n");
    printf("%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n",
           t.n, t.ir, t.pmops, t.slots, t.intervals, t.kept, t.shared, t.compact, t.special, t.dynamic, t.unshared, t.indirect, t.tail);
    const char* const names[] = { "local", "temp", "color", "saved", "reserved", "emitter", "other" };
    puts("kind\titems\talign16\t1-8\t9-16\t17-32\t33-64\t65-128\t129+\tsites\tdisp32\tlea\thits\thit32\thit_lea");
    for (uint32_t k = 0; k < KIND_COUNT; k += 1)
    {
        printf("%s", names[k]);
        if (k < 3)
        {
            printf("\t%lu\t%lu", t.items[k], t.aligned[k]);
            for (uint32_t j = 0; j < 6; j += 1)
            {
                printf("\t%lu", t.bins[k][j]);
            }
        }
        else
        {
            printf("\t-\t-\t-\t-\t-\t-\t-\t-");
        }
        printf("\t%lu\t%lu\t%lu", t.refs[k].sites, t.deep[k].sites, t.lea[k].sites);
        if (image.hits != NULL)
        {
            printf("\t%lu\t%lu\t%lu\n", t.refs[k].hits, t.deep[k].hits, t.lea[k].hits);
        }
        else
        {
            puts("\t-\t-\t-");
        }
    }
    release(&image);
    return EXIT_SUCCESS;
}
