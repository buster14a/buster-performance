#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <x86intrin.h>

#include "walk.inc"

enum
{
    COPIES = 16,
    MOST = 256,
    REPEATS = 7,
    CAPACITY = 3 * MOST + 16,
};

typedef struct Fixture Fixture;
struct Fixture
{
    Link link;
    uint8_t bytes[40 * MOST + 1024];
    uint8_t* atom;
    uint64_t size;
    FixupId begin;
    uint32_t fixups;
    uint32_t offsets[CAPACITY];
    uint8_t kinds[CAPACITY];
    SymbolId targets[CAPACITY];
    int32_t addends[CAPACITY];
    int64_t wide[CAPACITY];
    uint32_t references[16];
    uint32_t starts[MOST];
    int32_t expected[2 * MOST];
    int32_t entries[2 * MOST];
};

static Fixture fixtures[COPIES];

static void put32(uint8_t* bytes, uint32_t word)
{
    memcpy(bytes, &word, sizeof(word));
}

static void add_fixup(Fixture* fixture, uint32_t offset, uint8_t kind, SymbolId target, int64_t addend)
{
    const uint32_t fixup = fixture->fixups;
    const bool wide = addend < INT32_MIN || addend > INT32_MAX;
    fixture->offsets[fixup] = offset;
    fixture->kinds[fixup] = (uint8_t)(kind | (wide ? BUSTER_LINK_FIXUP_WIDE : 0));
    fixture->targets[fixup] = target;
    fixture->addends[fixup] = wide ? (int32_t)fixup : (int32_t)addend;
    fixture->wide[fixup] = addend;
    fixture->fixups += 1;
}

static uint32_t add_cie(Fixture* fixture, bool lsda)
{
    static const uint8_t zr[] = { 16, 0, 0, 0, 0, 0, 0, 0, 1, 'z', 'R', 0, 1, 0x78, 16, 1, 0x1b, 0, 0, 0 };
    static const uint8_t zplr[] = { 24, 0, 0, 0, 0, 0, 0, 0, 1, 'z', 'P', 'L', 'R', 0, 1, 0x78, 16, 7, 0x1b, 0, 0, 0, 0, 0x1b, 0x1b, 0, 0, 0 };
    const uint32_t at = (uint32_t)fixture->size;
    const size_t size = lsda ? sizeof(zplr) : sizeof(zr);
    memcpy(fixture->atom + at, lsda ? zplr : zr, size);
    fixture->size += size;
    if (lsda)
    {
        add_fixup(fixture, at + 19, BUSTER_LINK_FIXUP_PC32, 0, 0);
    }
    return at;
}

static void setup(Fixture* fixture, uint32_t count, uint32_t placement, uint32_t shape)
{
    fixture->atom = fixture->bytes + placement;
    fixture->size = 0;
    fixture->fixups = 0;
    fixture->link = (Link){
        .atoms = {
            .bytes = &fixture->atom,
            .size = &fixture->size,
            .fixup_begin = &fixture->begin,
            .fixup_count = &fixture->fixups,
        },
        .symbols = {
            .reference = fixture->references,
        },
        .fixups = {
            .offset = fixture->offsets,
            .target = fixture->targets,
            .addend = fixture->addends,
            .kind = fixture->kinds,
            .wide_addends = fixture->wide,
        },
    };
    uint32_t cies[BUSTER_EXECUTABLE_EH_FRAME_CIES];
    uint32_t n_cies = shape == 1 ? BUSTER_EXECUTABLE_EH_FRAME_CIES : 1;
    for (uint32_t cie = 0; cie < n_cies; cie += 1)
    {
        cies[cie] = add_cie(fixture, shape == 2);
    }
    for (uint32_t fde = 0; fde < count; fde += 1)
    {
        if (shape == 3 && fde % 7 == 6 && n_cies < BUSTER_EXECUTABLE_EH_FRAME_CIES)
        {
            cies[n_cies] = add_cie(fixture, (n_cies & 1) != 0);
            n_cies += 1;
        }
        const uint32_t cie = (fde + placement) % n_cies;
        const bool lsda = shape == 2 || (shape == 3 && (cie & 1) != 0);
        const uint32_t at = (uint32_t)fixture->size;
        const uint32_t length = 20 + 4 * (fde % 4);
        const uint32_t target = fde % 16;
        const int64_t addend = shape == 4 ? (int64_t)INT32_MIN - 3 : (int64_t)target - 8;
        fixture->references[target] = 0x200000 + 32 * target;
        memset(fixture->atom + at, 0, 4 + length);
        put32(fixture->atom + at, length);
        put32(fixture->atom + at + 4, at + 4 - cies[cie]);
        put32(fixture->atom + at + 12, 16);
        add_fixup(fixture, at + 8, BUSTER_LINK_FIXUP_PC32, target, addend);
        if (lsda)
        {
            fixture->atom[at + 16] = 4;
            add_fixup(fixture, at + 17, BUSTER_LINK_FIXUP_PC32, target, 0);
        }
        fixture->starts[fde] = at;
        fixture->expected[2 * fde] = (int32_t)((int64_t)fixture->references[target] + addend - 0x1000);
        fixture->expected[2 * fde + 1] = (int32_t)(0x1000 + at);
        fixture->size += 4 + length;
    }
    if ((placement & 1) != 0)
    {
        put32(fixture->atom + fixture->size, 0);
        fixture->size += 4;
    }
}

typedef uint32_t Walk(const Link*, AtomId, int32_t*, uint64_t, uint64_t);

static uint64_t timestamp(void)
{
    _mm_lfence();
    const uint64_t ticks = __rdtsc();
    _mm_lfence();
    return ticks;
}

static uint64_t sample(Walk* walk, bool entries, uint32_t iterations)
{
    const uint64_t begin = timestamp();
    uint64_t total = 0;
    for (uint32_t repeat = 0; repeat < iterations; repeat += 1)
    {
        for (uint32_t copy = 0; copy < COPIES; copy += 1)
        {
            Fixture* fixture = &fixtures[copy];
            total += walk(&fixture->link, 0, entries ? fixture->entries : 0, 0x1000, 0x2000);
        }
    }
    const uint64_t end = timestamp();
    asm volatile("" : : "r"(total) : "memory");
    return end - begin;
}

static int order(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

int main(void)
{
    static const uint32_t counts[] = { 0, 1, 2, 3, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 256 };
    bool ok = true;
    puts("shape,entries,fdes,base_ticks,head_ticks,head_over_base");
    for (uint32_t shape = 0; ok && shape < 5; shape += 1)
    {
        for (uint32_t row = 0; ok && row < sizeof(counts) / sizeof(counts[0]); row += 1)
        {
            const uint32_t count = counts[row];
            for (uint32_t copy = 0; copy < COPIES; copy += 1)
            {
                Fixture* fixture = &fixtures[copy];
                setup(fixture, count, 3 * copy, shape);
                ok = ok && executable_eh_frame_walk_base(&fixture->link, 0, fixture->entries, 0x1000, 0x2000) == count &&
                     memcmp(fixture->expected, fixture->entries, 8 * count) == 0;
                ok = ok && executable_eh_frame_walk_head(&fixture->link, 0, fixture->entries, 0x1000, 0x2000) == count &&
                     memcmp(fixture->expected, fixture->entries, 8 * count) == 0;
            }
            if (!ok)
            {
                fprintf(stderr, "invalid fixture or unexpected results at shape %u, count %u\n", shape, count);
            }
            for (uint32_t entries = 0; ok && entries < 2; entries += 1)
            {
                uint64_t base[REPEATS];
                uint64_t head[REPEATS];
                const uint32_t iterations = 4096 / (count + 1);
                for (uint32_t run = 0; run < REPEATS; run += 1)
                {
                    if ((run & 1) == 0)
                    {
                        base[run] = sample(executable_eh_frame_walk_base, entries != 0, iterations);
                        head[run] = sample(executable_eh_frame_walk_head, entries != 0, iterations);
                    }
                    else
                    {
                        head[run] = sample(executable_eh_frame_walk_head, entries != 0, iterations);
                        base[run] = sample(executable_eh_frame_walk_base, entries != 0, iterations);
                    }
                }
                qsort(base, REPEATS, sizeof(base[0]), order);
                qsort(head, REPEATS, sizeof(head[0]), order);
                printf("%u,%u,%u,%.3f,%.3f,%.5f\n", shape, entries, count, base[REPEATS / 2] / (double)(iterations * COPIES), head[REPEATS / 2] / (double)(iterations * COPIES),
                       (double)head[REPEATS / 2] / (double)base[REPEATS / 2]);
            }
        }
    }
    return ok ? 0 : 1;
}
