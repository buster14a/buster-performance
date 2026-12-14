// Buster #3453. Pair actual COMDAT fixup kernels, then compare every published column and the refusal prefix.
#include <stdio.h>
#include <x86intrin.h>
#include "kernels.inc"

#define CASE_ROWS 1024
#define CASE_RUNS 9
#define CASE_SYMBOL_BEGIN 102
#define CASE_SOURCE_BEGIN 3
#define CASE_PLACED_BEGIN 2
#define CASE_WIDE_BEGIN 3

typedef struct FixupColumns FixupColumns;
struct FixupColumns
{
    uint32_t offset[CASE_ROWS + CASE_SOURCE_BEGIN];
    uint32_t target[CASE_ROWS + CASE_SOURCE_BEGIN];
    int32_t addend[CASE_ROWS + CASE_SOURCE_BEGIN];
    uint8_t kind[CASE_ROWS + CASE_SOURCE_BEGIN];
    int64_t wide[CASE_ROWS + CASE_WIDE_BEGIN];
};

typedef struct Fixture Fixture;
struct Fixture
{
    uint32_t count;
    uint32_t published;
    uint32_t wide_count;
    uint32_t atoms_first[2];
    uint32_t atoms_count[2];
    uint64_t atom_sizes[2];
    uint8_t* atom_bytes[2];
    SymbolId symbols[CASE_ROWS];
    FixupColumns input;
    FixupColumns output;
    LinkFixups source;
    Link link;
};

typedef bool (*Join)(Link*, const LinkFixups*, AtomId, FixupId, uint32_t, SymbolId, const SymbolId*);

static __attribute__((noinline)) bool baseline(Link* link, const LinkFixups* source, AtomId atom, FixupId begin, uint32_t count, SymbolId symbol_begin, const SymbolId* symbols)
{
    const Link from = { .fixups = *source };
    bool result = true;
    for (uint32_t i = 0; result && i < count; i += 1)
    {
        const FixupId fixup = begin + i;
        const uint8_t kind = from.fixups.kind[fixup] & BUSTER_LINK_FIXUP_KIND;
        const SymbolId target = symbols[from.fixups.target[fixup] - symbol_begin];
        result = target != 0 && link_add_fixup(link, atom, from.fixups.offset[fixup], kind, target, link_fixup_addend(&from, fixup)) != 0;
    }
    return result;
}

static __attribute__((noinline)) bool head(Link* link, const LinkFixups* source, AtomId atom, FixupId begin, uint32_t count, SymbolId symbol_begin, const SymbolId* symbols)
{
    return bind_join_record_fixups(link, source, atom, begin, count, symbol_begin, symbols);
}

static LinkFixups fixture_columns(FixupColumns* columns, uint32_t first)
{
    return (LinkFixups){
        .offset = columns->offset,
        .target = columns->target,
        .addend = columns->addend,
        .kind = columns->kind,
        .count = first,
        .capacity = CASE_ROWS + CASE_SOURCE_BEGIN,
        .wide_addends = columns->wide,
        .wide_count = CASE_WIDE_BEGIN,
        .wide_capacity = CASE_ROWS + CASE_WIDE_BEGIN,
    };
}

static void fixture_build(Fixture* fixture, uint32_t count, uint32_t shape)
{
    *fixture = (Fixture){ 0 };
    fixture->count = count;
    fixture->published = shape == 3 ? 0 : shape == 4 ? count / 2 : shape == 5 ? count - 1 : count;
    fixture->source = fixture_columns(&fixture->input, CASE_SOURCE_BEGIN);
    fixture->link = (Link){
        .atoms = {
            .bytes = fixture->atom_bytes,
            .size = fixture->atom_sizes,
            .fixup_begin = fixture->atoms_first,
            .fixup_count = fixture->atoms_count,
            .count = 2,
        },
        .symbols = { .count = CASE_ROWS + 1 },
        .fixups = fixture_columns(&fixture->output, CASE_PLACED_BEGIN),
    };
    fixture->atom_bytes[1] = (uint8_t*)fixture->input.offset;
    fixture->atom_sizes[1] = 8 * count;
    uint32_t wide_count = CASE_WIDE_BEGIN;
    for (uint32_t i = 0; i < count; i += 1)
    {
        const uint32_t at = CASE_SOURCE_BEGIN + i;
        const bool wide = shape == 2 || shape == 6 || (shape != 0 && (i % 3) != 0);
        fixture->input.offset[at] = 8 * i;
        fixture->input.target[at] = CASE_SYMBOL_BEGIN + i;
        fixture->input.kind[at] = BUSTER_LINK_FIXUP_ABS64 | (wide ? BUSTER_LINK_FIXUP_WIDE : 0);
        fixture->input.addend[at] = wide ? (int32_t)wide_count : -3 * (int32_t)i;
        fixture->symbols[i] = i == fixture->published ? 0 : ((i * 13 + 19) % CASE_ROWS) + 1;
        if (wide)
        {
            fixture->input.wide[wide_count++] = (i % 2 != 0 ? -(INT64_C(1) << 42) : INT64_C(1) << 40) + i;
        }
        fixture->wide_count += wide && i < fixture->published;
    }
    if (shape == 6)
    {
        for (uint32_t i = 0; i < count; i += 1)
        {
            fixture->input.addend[CASE_SOURCE_BEGIN + i] = (int32_t)(CASE_WIDE_BEGIN + count - i - 1);
        }
    }
}

static bool fixture_run(Fixture* fixture, Join join)
{
    fixture->link.fixups.count = CASE_PLACED_BEGIN;
    fixture->link.fixups.wide_count = CASE_WIDE_BEGIN;
    fixture->atoms_count[1] = 0;
    fixture->atoms_first[1] = 0;
    return join(&fixture->link, &fixture->source, 1, CASE_SOURCE_BEGIN, fixture->count, CASE_SYMBOL_BEGIN, fixture->symbols);
}

static bool fixture_check(const Fixture* fixture, bool joined)
{
    const uint32_t published = fixture->published;
    bool valid = joined == (published == fixture->count) && fixture->atoms_count[1] == published &&
                 fixture->atoms_first[1] == (published != 0 ? CASE_PLACED_BEGIN : 0) && fixture->link.error == LINK_ERROR_NONE &&
                 fixture->link.fixups.count == CASE_PLACED_BEGIN + published && fixture->link.fixups.wide_count == CASE_WIDE_BEGIN + fixture->wide_count;
    uint32_t next_wide = CASE_WIDE_BEGIN;
    for (uint32_t i = 0; valid && i < published; i += 1)
    {
        const uint32_t to = CASE_PLACED_BEGIN + i;
        const uint32_t from = CASE_SOURCE_BEGIN + i;
        const bool wide = (fixture->input.kind[from] & BUSTER_LINK_FIXUP_WIDE) != 0;
        const int32_t addend = fixture->input.addend[from];
        valid = fixture->output.offset[to] == fixture->input.offset[from] && fixture->output.kind[to] == fixture->input.kind[from] &&
                fixture->output.target[to] == fixture->symbols[i] && fixture->output.addend[to] == (wide ? (int32_t)next_wide : addend) &&
                (!wide || fixture->output.wide[next_wide] == fixture->input.wide[(uint32_t)addend]);
        next_wide += wide;
    }
    return valid;
}

static uint64_t measure(Fixture* fixture, Join join, uint32_t repeats)
{
    uint32_t aux;
    _mm_lfence();
    const uint64_t start = __rdtsc();
    for (uint32_t i = 0; i < repeats; i += 1)
    {
        fixture_run(fixture, join);
    }
    const uint64_t end = __rdtscp(&aux);
    _mm_lfence();
    return end - start;
}

int main(void)
{
    static const uint32_t sizes[] = { 1, 2, 3, 4, 7, 8, 9, 15, 16, 17, 31, 64, 127, 256, 1024 };
    puts("shape,count,repetition,baseline_ticks,head_ticks");
    for (uint32_t shape = 0; shape < 7; shape += 1)
    {
        for (uint32_t n = 0; n < sizeof(sizes) / sizeof(*sizes); n += 1)
        {
            Fixture fixture;
            const uint32_t count = sizes[n];
            fixture_build(&fixture, count, shape);
            if (!fixture_check(&fixture, fixture_run(&fixture, baseline)) || !fixture_check(&fixture, fixture_run(&fixture, head)))
            {
                fprintf(stderr, "invalid shape=%u count=%u\n", shape, count);
                return 1;
            }
            const uint32_t repeats = 65536 / count + 31;
            for (uint32_t run = 0; run < CASE_RUNS; run += 1)
            {
                const bool reverse = (run & 1) != 0;
                const uint64_t first = measure(&fixture, reverse ? head : baseline, repeats);
                const uint64_t second = measure(&fixture, reverse ? baseline : head, repeats);
                printf("%u,%u,%u,%llu,%llu\n", shape, count, run, (unsigned long long)(reverse ? second : first), (unsigned long long)(reverse ? first : second));
            }
        }
    }
    return 0;
}
