// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Standalone protocol experiment with explicit effects.
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { N = 6, MAX_TEXT = 128 };
typedef struct
{
    unsigned generation;
    unsigned width;
} Declaration;

typedef struct
{
    Declaration lazy;
    unsigned before;
    unsigned after;
    unsigned changed_after;
} Snapshot;

typedef struct
{
    unsigned target;
    unsigned literal;
    unsigned align;
    bool reads;
    bool completes;
} Body;

static const Body bodies[N+1] = {
    [1] = {.target=3, .literal=7, .align=4, .reads=true},
    [2] = {.target=1, .literal=55, .align=4}, // error checking only
    [3] = {.target=5, .literal=9, .align=8, .reads=true},
    [4] = {.target=3, .literal=7, .align=16, .completes=true},
    [5] = {.target=4, .literal=9, .align=16},
    [6] = {.target=6, .literal=66, .align=4}, // false positive from a name scan
};

typedef struct
{
    unsigned generation;
    unsigned target;
    unsigned literal;
    unsigned alignment;
    unsigned fixup;
    unsigned size;
    unsigned diagnostic;
    uint8_t bytes[12];
    bool complete;
    bool reads;
} Fragment;

typedef struct
{
    unsigned offset[N+1];
    unsigned site[N+1];
    unsigned target[N+1];
    unsigned symbols[N+1];
    unsigned order[N];
    unsigned literal[N];
    unsigned literal_id[N+1];
    unsigned nlit;
    unsigned nsyms;
    unsigned count;
    unsigned length;
    unsigned error;
    uint8_t text[MAX_TEXT];
} Object;

static Fragment lower(const Snapshot* s, unsigned id, unsigned errors)
{
    const Body* b = bodies + id;
    // The historical view of this name depends on definition position, not publish order.
    unsigned view = id <= s->changed_after ? s->before : s->after;
    unsigned value = view + (b->reads ? s->lazy.width : 0);
    Fragment f = {
        .generation = s->lazy.generation,
        .target = b->target,
        .literal = b->literal,
        .alignment = b->align,
        .fixup = 1,
        .size = 11,
        .diagnostic = (errors & (1u << id)) ? id : 0,
        .bytes = {0xe8,0,0,0,0,0xb8,(uint8_t)value,0,0,0,0xc3},
        .complete = b->completes,
        .reads = b->reads,
    };
    return f;
}

static void name(Object* o, unsigned id)
{
    if (!o->symbols[id]) o->symbols[id] = ++o->nsyms;
}

static void commit(Object* o, Snapshot* current, unsigned id, const Fragment* f)
{
    assert(!o->site[id] && o->count < N);
    if (f->complete)
    {
        current->lazy.width = 8;
        current->lazy.generation++;
    }
    name(o, f->target);
    unsigned i = 0;
    while (i < o->nlit && o->literal[i] != f->literal) i++;
    if (i == o->nlit) o->literal[o->nlit++] = f->literal;
    o->literal_id[id] = i;
    o->order[o->count++] = id;
    unsigned pos = (o->length + f->alignment - 1) & ~(f->alignment - 1);
    assert(pos + f->size <= MAX_TEXT);
    memset(o->text + o->length, 0x90, pos - o->length);
    memcpy(o->text + pos, f->bytes, f->size);
    o->offset[id] = pos;
    o->site[id] = pos + f->fixup;
    o->target[id] = f->target;
    o->length = pos + f->size;
}

static Object run(const unsigned* dispatch, unsigned mask, unsigned errors, unsigned* retries)
{
    const Snapshot base = {.lazy={.generation=1, .width=4}, .before=10, .after=20, .changed_after=3};
    Snapshot current = base;
    Fragment slots[N+1] = {0};
    Object o;
    memset(&o, 0, sizeof o);
    for (unsigned i = 0; i < N; i++)
    {
        unsigned id = dispatch[i];
        if (mask & (1u << id)) slots[id] = lower(&base, id, errors);
    }
    name(&o, 4); // alias root
    name(&o, 1); // kept root
    bool progress = true;
    while (progress && !o.error)
    {
        progress = false;
        for (unsigned id = N; id && !o.error; id--)
        {
            if (o.symbols[id] && !o.site[id])
            {
                Fragment f = slots[id];
                bool stale = f.reads && f.generation != current.lazy.generation;
                if (!f.size || stale)
                {
                    if (stale) (*retries)++;
                    f = lower(&current, id, errors);
                }
                o.error = f.diagnostic;
                if (!o.error) commit(&o, &current, id, &f);
                progress = true;
            }
        }
    }
    if (!o.error)
    {
        // Check-only traversal may diagnose, but cannot leave a symbol or section behind.
        Object check;
        memcpy(&check, &o, sizeof o);
        Snapshot temp = current;
        Fragment f = lower(&temp, 2, errors);
        o.error = f.diagnostic;
        if (!o.error) commit(&check, &temp, 2, &f);
    }
    for (unsigned i = 0; i < o.count && !o.error; i++)
    {
        unsigned id = o.order[i];
        unsigned p = o.site[id];
        assert(o.site[o.target[id]]);
        uint32_t displacement = o.offset[o.target[id]] - (p + 4);
        for (unsigned j = 0; j < 4; j++) o.text[p+j] = (uint8_t)(displacement >> (8*j));
    }
    assert(base.lazy.width == 4 && base.lazy.generation == 1);
    return o;
}

static unsigned cases;
static unsigned replays;
static Object reference;

static void permute(unsigned* ids, unsigned first)
{
    if (first == N)
    {
        for (unsigned mask = 0; mask < (1u << N); mask++)
        {
            unsigned retries = 0;
            Object got = run(ids, mask << 1, 1u << 6, &retries);
            assert(!memcmp(&got, &reference, sizeof got));
            assert(retries == (mask & 1u) + ((mask >> 2) & 1u));
            replays += retries;
            cases++;
        }
    }
    for (unsigned i = first; i < N; i++)
    {
        unsigned swap = ids[i];
        ids[i] = ids[first];
        ids[first] = swap;
        permute(ids, first+1);
        ids[first] = ids[i];
        ids[i] = swap;
    }
}

static void emit(const Object* o)
{
    puts(".text");
    for (unsigned n = 1; n <= o->nsyms; n++)
    {
        for (unsigned id = 1; id <= N; id++)
        {
            if (o->symbols[id] == n) printf(".type f%u,@function\n",id);
        }
    }
    for (unsigned i = 0; i < o->count; i++)
    {
        unsigned id = o->order[i];
        unsigned end = i+1 == o->count ? o->length : o->offset[o->order[i+1]];
        printf("f%u:\n",id);
        for (unsigned p = o->offset[id]; p < end; p++) printf(".byte %u\n",o->text[p]);
    }
    puts(".weak alias\n.set alias,f4\n.section .rodata");
    for (unsigned i = 0; i < o->nlit; i++) printf("lit%u: .byte %u\n",i,o->literal[i]);
    puts(".data");
    for (unsigned i = 0; i < o->count; i++)
    {
        unsigned id = o->order[i];
        printf("s%u: .quad lit%u\n",id,o->literal_id[id]);
    }
    puts(".bss\n.zero 16");
}

int main(void)
{
    unsigned ids[N] = {1,2,3,4,5,6};
    unsigned retries = 0;
    reference = run(ids, 0, 0, &retries);
    assert(!reference.error && reference.count == 4 && reference.nlit == 2);
    assert(reference.order[0]==4 && reference.order[1]==3 && reference.order[2]==1 && reference.order[3]==5);
    assert(reference.symbols[4]==1 && reference.symbols[1]==2 && reference.symbols[3]==3 && reference.symbols[5]==4);
    assert(run(ids,126,126,&retries).error == 4);
    assert(run(ids,126,14,&retries).error == 3);
    assert(run(ids,126,4,&retries).error == 2);
    permute(ids, 0);
    assert(cases == 46080 && replays == 46080);
    Object shuffled = run(ids,126,64,&retries);
    emit(&shuffled);
    fprintf(stderr, "%u schedules, %u stale retries, 3 diagnostic cases, publication 4 3 1 5\n",cases,replays);
    return 0;
}
