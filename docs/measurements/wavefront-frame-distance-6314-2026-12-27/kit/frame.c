// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Offline replay of regions in an observed frame. A location in a decoded
// instruction is not an SSA identity. The strict replay keeps a row whole,
// including its internal offsets, and never materializes a rewritten binary.
#define BUSTER_FRAME_LIBRARY
#include "counts.c"

typedef enum Kind Kind;
enum Kind
{
    LOCAL,
    TEMP,
    COLOR,
    SAVED,
    RESERVED,
    EMITTER,
    OTHER,
    KIND_COUNT
};

typedef struct Pair Pair;
struct Pair
{
    uint64_t sites;
    uint64_t hits;
};

static Pair plus(Pair a, Pair b)
{
    return (Pair){ a.sites + b.sites, a.hits + b.hits };
}

typedef struct Interval Interval;
struct Interval
{
    uint32_t slot;
    uint32_t start;
    uint32_t end;
    uint32_t width;
    bool kept;
};

typedef struct Item Item;
struct Item
{
    Kind kind;
    uint32_t depth;   // base address rbp - bias - depth
    uint32_t size;    // after zero-size substitution
    uint32_t align;
    uint32_t uses;    // at placement for allocas, before #6292 folding
    uint32_t weight;  // ordered colors only
    uint32_t members;
    uint32_t widest;
    uint32_t span;
    bool address;
    Pair all;
    Pair cells[16];   // shallowest eight-byte cell first
};

typedef struct Site Site;
struct Site
{
    uint32_t item;
    uint32_t into;
    Pair cost;
};

typedef struct Frame Frame;
struct Frame
{
    const char* name;
    uint32_t ir;
    uint32_t pmops;
    bool unshared;
    bool indirect;
    bool dynamic;
    bool special;
    uint32_t pushes;
    uint32_t bias;
    uint32_t area;
    uint32_t b2;
    uint32_t local_count;
    uint32_t temp_count;
    uint32_t slot_count;
    uint32_t n;
    uint32_t intervals;
    uint32_t kept;
    uint32_t site_count;
    uint32_t tail;
    Item* items;
    Site* sites;
    Pair refs[KIND_COUNT];
    Pair deep[KIND_COUNT];
    Pair lea[KIND_COUNT];
};

typedef struct Row Row;
struct Row
{
    uint32_t tag;
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    uint32_t e;
    uint32_t f;
    uint32_t g;
};

static uint32_t align_up(uint32_t v, uint32_t align)
{
    require(align != 0 && (align & (align - 1)) == 0 && v <= UINT32_MAX - align + 1, "bad alignment", v);
    return (v + align - 1) & ~(align - 1);
}

static int by_lifetime(const void* a, const void* b)
{
    const Interval* const x = a;
    const Interval* const y = b;
    const int slot = (x->slot > y->slot) - (x->slot < y->slot);
    return slot != 0 ? slot : (x->start > y->start) - (x->start < y->start);
}

static void inventory(Frame* f, const Row* rows, uint32_t count)
{
    require(count >= 4 && rows[0].tag == 'B' && rows[count - 3].tag == 'S' && rows[count - 2].tag == 'E' &&
            rows[count - 1].tag == 'F' && rows[0].a == rows[count - 1].g, "malformed frame trace", count);
    const Row begin = rows[0];
    const Row slots = rows[count - 3];
    const Row emit = rows[count - 2];
    f->ir = begin.b;
    f->unshared = begin.d != 0;
    f->indirect = begin.e != 0;
    f->dynamic = begin.f != 0;
    f->pmops = rows[count - 1].d + rows[count - 1].e;
    f->pushes = slots.g;
    f->bias = emit.a;
    f->slot_count = slots.b;
    f->area = align_up(slots.a, 16);
    f->b2 = slots.c;
    // The pinned units have no wide slots. Refuse to treat their positive
    // displacements as part of the narrow stack on any other input.
    require(slots.d == 0 && slots.e == 0 && slots.f == 0 && f->slot_count <= UINT16_MAX, "unsupported wide frame", begin.a);
    require(f->bias == bias(f->pushes) && f->b2 >= f->area + (f->slot_count + 2) * 16 &&
            emit.b == f->bias + align_up(f->b2, 16) + 32 && emit.b <= emit.c && emit.c <= emit.d &&
            emit.d <= emit.e && emit.e <= emit.f && emit.f < 0x7fff0000u && emit.g < 0x7fff0000u - emit.f, "stack partition", begin.a);
    f->items = allocate((size_t)count + f->slot_count, sizeof(*f->items));
    Interval* const iv = allocate(count, sizeof(*iv));
    uint32_t cursor = 0;
    uint32_t weights = 0;
    for (uint32_t i = 1; i < count - 3; i += 1)
    {
        const Row r = rows[i];
        if (r.tag == 'A' || r.tag == 'T')
        {
            require(f->intervals == 0 && weights == 0 && r.b != 0 && r.b <= slots.a && r.c >= 8 && r.c <= 16,
                    "invalid object", i);
            Item* const it = &f->items[f->n++];
            it->kind = r.tag == 'A' ? LOCAL : TEMP;
            it->depth = r.a;
            it->size = r.b;
            it->align = r.c;
            it->uses = r.d;
            cursor = align_up(cursor + it->size, it->align);
            require(cursor == it->depth && cursor <= slots.a, "object layout mismatch", i);
            if (it->kind == LOCAL)
            {
                require(f->temp_count == 0 && (r.f == 0 ? 8 : r.f) == r.b && (r.g < 8 ? 8 : r.g) == r.c &&
                        r.e < f->ir, "bad alloca", i);
                f->local_count += 1;
            }
            else
            {
                require(r.c == 16, "temporary alignment", i);
                f->temp_count += 1;
            }
        }
        else if (r.tag == 'W')
        {
            require(r.e == 0 && r.d == f->slot_count && r.a == weights && r.a < r.d && r.c < r.d, "bad slot order", i);
            f->items[f->n + r.a].weight = r.b;
            weights += 1;
        }
        else
        {
            require(r.tag == 'V' && r.a < f->slot_count && r.b > 0 && r.b <= 16 && r.c <= r.d && r.e < begin.c,
                    "bad interval", i);
            iv[f->intervals++] = (Interval){ r.a, r.c, r.d, r.b, r.f != 0 };
        }
    }
    require(cursor == slots.a && (weights == 0 || weights == f->slot_count), "missing object or order", cursor);
    qsort(iv, f->intervals, sizeof(*iv), by_lifetime);
    for (uint32_t i = 0; i < f->intervals; i += 1)
    {
        const Interval v = iv[i];
        Item* const it = &f->items[f->n + v.slot];
        if (i != 0 && iv[i - 1].slot == v.slot)
        {
            require(!f->unshared && iv[i - 1].end < v.start, "overlapping lifetimes", i);
        }
        it->members += 1;
        f->kept += v.kept;
        it->widest = it->widest < v.width ? v.width : it->widest;
    }
    for (uint32_t i = 0; i < f->slot_count; i += 1)
    {
        Item* const it = &f->items[f->n++];
        it->kind = COLOR;
        it->depth = f->area + 16 * (i + 1);
        it->size = 16;
        it->align = 16;
        require(it->members > 0, "missing occupants", i);
    }
    free(iv);
}

static uint32_t containing(const Frame* f, uint32_t d)
{
    uint32_t lo = 0;
    uint32_t hi = f->n;
    while (lo < hi)
    {
        const uint32_t m = lo + ((hi - lo) >> 1);
        const bool deeper = f->items[m].depth < d;
        lo = deeper ? m + 1 : lo;
        hi = deeper ? hi : m;
    }
    return lo;
}

static void locate(Frame* f, Reference r, Pair cost)
{
    const uint32_t depth = (uint32_t)-(int64_t)r.disp;
    const uint32_t d = depth > f->bias ? depth - f->bias : 0;
    Kind kind = OTHER;
    if (depth <= f->pushes * 8)
    {
        require(!r.lea && (depth & 7) == 0 && r.width == 8, "unexpected access in saved area", depth);
        kind = SAVED;
    }
    else if (d > f->b2)
    {
        kind = EMITTER;
    }
    else if (d > f->area + f->slot_count * 16)
    {
        kind = RESERVED;
    }
    else if (d != 0 && !r.evex && !r.indexed)
    {
        const uint32_t i = containing(f, d);
        if (i < f->n)
        {
            Item* const it = &f->items[i];
            const uint32_t into = it->depth - d;
            const uint32_t span = into + (r.lea ? 1 : r.width);
            const uint32_t bytes = align_up(it->size, 8);
            if (span <= bytes)
            {
                f->tail += span > it->size;
                kind = it->kind;
                const uint32_t j = (bytes - 1 - into) / 8;
                if (j < 16)
                {
                    it->cells[j] = plus(it->cells[j], cost);
                }
                it->all = plus(it->all, cost);
                it->span = it->span < span ? span : it->span;
                it->address |= r.lea;
                f->sites[f->site_count++] = (Site){ i, into, cost };
            }
        }
    }
    f->special |= kind == OTHER || r.indexed || r.evex;
    f->refs[kind] = plus(f->refs[kind], cost);
    if (r.bytes == 4)
    {
        f->deep[kind] = plus(f->deep[kind], cost);
    }
    if (r.lea)
    {
        f->lea[kind] = plus(f->lea[kind], cost);
    }
}

typedef void (*Visitor)(const Frame*, void*);

static void frames(const Image* image, const char* path, Visitor visit, void* context)
{
    const WfObj* const obj = &image->obj;
    const WfObjFunc* const funcs = obj->funcs.data;
    const uint64_t text = obj->sections[obj->text_section].sh_size;
    uint32_t* const function = allocate(text, sizeof(*function));
    for (uint32_t k = 0; k < obj->funcs.count; k += 1)
    {
        require(funcs[k].start < text && function[funcs[k].start] == 0, "aliased function", k);
        function[funcs[k].start] = k + 1;
    }
    uint64_t bytes;
    Row* const rows = (Row*)(void*)wf_corpus_read_file(path, &bytes);
    require(rows != NULL && bytes % sizeof(Row) == 0 && bytes < UINT32_MAX, "bad trace length", 0);
    uint32_t seen = 0;
    uint32_t first = 0;
    for (uint32_t at = 0; at < bytes / sizeof(Row); at += 1)
    {
        const Row r = rows[at];
        if (r.tag == 'F')
        {
            require(r.a < text && function[r.a] != 0, "missing trace symbol", r.a);
            const uint32_t k = function[r.a] - 1;
            function[r.a] = 0;
            const WfObjFunc* const fn = &funcs[k];
            Frame f = { .name = fn->name };
            inventory(&f, rows + first, at + 1 - first);
            require(f.pushes == image->saves[k] && r.b == fn->end - fn->start, "symbol or prologue mismatch", r.a);
            f.sites = allocate(fn->insn_end - fn->insn_first, sizeof(*f.sites));
            for (uint32_t i = fn->insn_first; i < fn->insn_end; i += 1)
            {
                const Reference ref = image->refs[i];
                if (ref.base_bp && ref.disp < 0)
                {
                    locate(&f, ref, (Pair){ 1, image->hits == NULL ? 0 : image->hits[i] });
                }
            }
            visit(&f, context);
            free(f.sites);
            free(f.items);
            first = at + 1;
            seen += 1;
        }
    }
    require(first == bytes / sizeof(Row) && seen == obj->funcs.count, "incomplete trace coverage", seen);
    free(rows);
    free(function);
}

static void load_sample(Image* image, int argc, char** argv)
{
    require(argc == 3 || argc == 5, "usage: tool OBJECT FRAMES [EXECUTABLE CALLGRIND]", argc);
    decode(image, argv[1]);
    if (argc == 5)
    {
        count_executed(image, argv[3], argv[4]);
    }
}

static bool fits_half(const Item* it)
{
    return it->kind == COLOR && it->widest <= 8 && it->span <= 8 && !it->address;
}
