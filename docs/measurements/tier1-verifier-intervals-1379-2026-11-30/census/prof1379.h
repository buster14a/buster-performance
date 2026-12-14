// Throwaway instrumentation for #1379's census: calls and TSC ticks of each verifier function by return address.
#ifndef BUSTER_PROF1379_H
#define BUSTER_PROF1379_H
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <x86intrin.h>
typedef struct Prof1379Entry Prof1379Entry;
struct Prof1379Entry
{
    uint64_t ra;
    uint64_t calls;
    uint64_t ticks;
    uint64_t size;
    uint32_t id;
    uint32_t used;
};
static Prof1379Entry prof1379_table[16384];
static uint32_t prof1379_depth;
static void* prof1379_site;
static uint64_t prof1379_count[32];
static __attribute__((unused)) void prof1379_add(uint32_t id, void* ra, uint64_t ticks, uint64_t size)
{
    uint64_t h = ((uint64_t)(uintptr_t)ra * 0x9E3779B97F4A7C15ull + id) >> 50;
    while (prof1379_table[h].used && (prof1379_table[h].ra != (uint64_t)(uintptr_t)ra || prof1379_table[h].id != id))
    {
        h = (h + 1) & 16383;
    }
    Prof1379Entry* e = &prof1379_table[h];
    e->used = 1;
    e->ra = (uint64_t)(uintptr_t)ra;
    e->id = id;
    e->calls += 1;
    e->ticks += ticks;
    e->size += size;
}
__attribute__((destructor, unused)) static void prof1379_dump(void)
{
    const char* path = getenv("BUSTER_PROF1379");
    FILE* out = path ? fopen(path, "a") : NULL;
    for (uint32_t k = 0; out && k < 16384; k += 1)
    {
        if (prof1379_table[k].used)
        {
            fprintf(out, "%u %llx %llu %llu %llu\n", prof1379_table[k].id, (unsigned long long)prof1379_table[k].ra, (unsigned long long)prof1379_table[k].calls, (unsigned long long)prof1379_table[k].ticks, (unsigned long long)prof1379_table[k].size);
        }
    }
    for (uint32_t k = 0; out && k < 32; k += 1)
    {
        fprintf(out, "C %u %llu\n", k, (unsigned long long)prof1379_count[k]);
    }
    if (out)
    {
        fclose(out);
    }
}
#endif
