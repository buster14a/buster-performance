// Gate for #3454's emission_layout_check twin: the exact scalar check against the AVX-512 one over valid layouts,
// per record count, on the 9700X. Build: clang -O3 -march=native -DUNIT='"path/to/emission_metadata.c"' gate.c
// `direct` calls the layout check with a constant flag; `entry` calls emission_metadata_check with no events and the
// flag a run-time argument, as the compiler's callers do. Each cell is the median of SAMPLES samples of ticks per call; a sample times CALLS calls. `repeat` calls one
// layout again and again (the scalar loop's exit is predicted); `mixed` walks 64 layouts whose counts are the
// cell's count plus 0 to 7 in a shuffled order (as a compile's functions differ), and reports ticks per call there.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <x86intrin.h>
#include UNIT

#define SAMPLES 41
static __attribute__((noinline)) EmissionCheck check_scalar(const EmissionLayout* layout) { return emission_layout_check(layout, true); }
static __attribute__((noinline)) EmissionCheck check_vector(const EmissionLayout* layout) { return emission_layout_check(layout, false); }
// The production entry: the metadata check with no events, its `scalar` a run-time argument as the callers pass it.
static __attribute__((noinline)) EmissionCheck entry(const EmissionMetadata* metadata, const EmissionLayout* layout, bool scalar) { return emission_metadata_check(metadata, layout, scalar); }
static const EmissionMetadata empty = { 0 };
static volatile bool yes = true;
static volatile bool no = false;
static __attribute__((noinline)) EmissionCheck entry_scalar(const EmissionLayout* layout) { return entry(&empty, layout, yes); }
static __attribute__((noinline)) EmissionCheck entry_vector(const EmissionLayout* layout) { return entry(&empty, layout, no); }
typedef EmissionCheck (*Check)(const EmissionLayout*);

static uint64_t state = 0x9e3779b97f4a7c15ull;
static uint32_t next(void) { state ^= state << 13; state ^= state >> 7; state ^= state << 17; return (uint32_t)(state >> 16); }

static int compare(const void* a, const void* b) { const double x = *(const double*)a, y = *(const double*)b; return (x > y) - (x < y); }

// A valid layout of `count` records whose columns end at a protected page (guard) or have room after them.
static EmissionLayout make(uint32_t count, int guard)
{
    const size_t page = 4096;
    const size_t bytes = ((size_t)count * 4 + page - 1) / page * page + page;
    uint32_t* columns[2];
    for (int c = 0; c < 2; c += 1)
    {
        uint8_t* base = mmap(0, bytes + page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (base == MAP_FAILED) { perror("mmap"); exit(1); }
        if (guard) { mprotect(base + bytes, page, PROT_NONE); columns[c] = (uint32_t*)(base + bytes - (size_t)count * 4); }
        else { columns[c] = (uint32_t*)(base + 64); }
    }
    uint32_t at = 0;
    for (uint32_t i = 0; i < count; i += 1)
    {
        at += (next() & 15) == 0 ? next() & 15 : 0;
        columns[0][i] = at;
        at += 1 + next() % 9;
        columns[1][i] = at;
    }
    return (EmissionLayout){ .starts = columns[0], .ends = columns[1], .count = count, .size = at };
}

static double sample(Check check, const EmissionLayout* layouts, uint32_t layout_count, uint32_t calls, uint32_t* sink)
{
    uint32_t errors = 0;
    const uint64_t begin = __rdtsc();
    for (uint32_t i = 0; i < calls; i += 1)
    {
        errors += check(&layouts[i % layout_count]).error;
    }
    const uint64_t end = __rdtsc();
    *sink += errors;
    return (double)(end - begin) / calls;
}

int main(int argc, char** argv)
{
    const int guard = argc > 1 && strcmp(argv[1], "guard") == 0;
    static const uint32_t extra[] = { 80, 96, 97, 112, 127, 128, 129, 160, 192, 255, 256, 257, 320, 384, 511, 512, 513, 768, 1023, 1024, 1025, 1536, 2047, 2048, 2049, 3072, 4095, 4096, 4097, 6144, 8191, 8192, 8193, 12288, 16384, 18029, 32768 };
    uint32_t sink = 0;
    printf("placement\tmode\tcount\tdirect-scalar\tdirect-vector\tdirect-ratio\tentry-scalar\tentry-vector\tentry-ratio\n");
    for (int mode = 0; mode < 2; mode += 1)
    {
        for (uint32_t index = 0; index < 66 + sizeof(extra) / sizeof(extra[0]); index += 1)
        {
            const uint32_t count = index < 66 ? index : extra[index - 66];
            EmissionLayout layouts[64];
            const uint32_t layout_count = mode == 0 ? 1 : 64;
            double total = 0;
            for (uint32_t l = 0; l < layout_count; l += 1)
            {
                layouts[l] = make(count + (mode == 0 ? 0 : next() & 7), guard);
                total += layouts[l].count + 4;
            }
            const double mean = total / layout_count;
            uint32_t calls = (uint32_t)(200000 / mean);
            calls = calls < 64 ? 64 : calls;
            calls = (calls + layout_count - 1) / layout_count * layout_count;
            printf("%s\t%s\t%u", guard ? "guard" : "slack", mode == 0 ? "repeat" : "mixed", count);
            for (int form = 0; form < 2; form += 1)
            {
                const Check scalar_check = form == 0 ? check_scalar : entry_scalar;
                const Check vector_check = form == 0 ? check_vector : entry_vector;
                double scalar[SAMPLES], vector[SAMPLES];
                for (int warm = 0; warm < 4; warm += 1) { sample(scalar_check, layouts, layout_count, calls, &sink); sample(vector_check, layouts, layout_count, calls, &sink); }
                for (int s = 0; s < SAMPLES; s += 1)
                {
                    if (s & 1) { scalar[s] = sample(scalar_check, layouts, layout_count, calls, &sink); vector[s] = sample(vector_check, layouts, layout_count, calls, &sink); }
                    else { vector[s] = sample(vector_check, layouts, layout_count, calls, &sink); scalar[s] = sample(scalar_check, layouts, layout_count, calls, &sink); }
                }
                qsort(scalar, SAMPLES, sizeof(double), compare);
                qsort(vector, SAMPLES, sizeof(double), compare);
                printf("\t%.2f\t%.2f\t%.3f", scalar[SAMPLES / 2], vector[SAMPLES / 2], vector[SAMPLES / 2] / scalar[SAMPLES / 2]);
            }
            printf("\n");
        }
    }
    if (sink != 0) { printf("unexpected errors %u\n", sink); return 1; }
    return 0;
}
