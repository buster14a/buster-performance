// ibsagg.c: IBS fetch samples (ibs2tsv.sh's TSV: address, IcMiss, FetchOcMiss, L2Miss, L1TlbMiss, Lat) per symbol of a
// PIE linked at 0 and run with ASLR off (base 0x555555554000), by `nm -n --defined-only`.
//   ibsagg NM TSV... > per-symbol table: symbol, samples, ic misses, oc misses, l2 misses, latency sum
//   ibsagg -l SYMBOL LINE NM TSV...: one symbol's samples per LINE-byte block (offset from the symbol's start)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct { uint64_t address; char name[128]; } Symbol;
typedef struct { uint64_t samples, ic, oc, l2, tlb, lat; } Count;

static Symbol symbols[20000];
static Count counts[20000];
static int symbol_count;

static int find(uint64_t a)
{
    int lo = 0, hi = symbol_count - 1, r = -1;
    while (lo <= hi)
    {
        int mid = (lo + hi) / 2;
        if (symbols[mid].address <= a) { r = mid; lo = mid + 1; } else { hi = mid - 1; }
    }
    return r;
}

int main(int argc, char** argv)
{
    int arg = 1;
    const char* only = 0;
    uint64_t line = 0;
    if (argc > 3 && strcmp(argv[1], "-l") == 0) { only = argv[2]; line = strtoull(argv[3], 0, 0); arg = 4; }
    FILE* f = fopen(argv[arg++], "r");
    char buf[512];
    while (f && fgets(buf, sizeof buf, f))
    {
        char type; uint64_t a; char name[256];
        if (sscanf(buf, "%lx %c %255s", &a, &type, name) == 3 && (type == 't' || type == 'T') && symbol_count < 20000)
        {
            symbols[symbol_count].address = a;
            snprintf(symbols[symbol_count].name, 128, "%s", name);
            symbol_count += 1;
        }
    }
    if (f) fclose(f);
    int target = -1;
    for (int i = 0; only && i < symbol_count; i++) if (strcmp(symbols[i].name, only) == 0) target = i;
    uint64_t start = target >= 0 ? symbols[target].address : 0, end = target >= 0 && target + 1 < symbol_count ? symbols[target + 1].address : 0;
    uint64_t blocks = only ? (end - start + line - 1) / line : 0;
    Count* per = only ? calloc(blocks + 1, sizeof(Count)) : 0;
    Count total = { 0 };
    for (; arg < argc; arg++)
    {
        FILE* t = fopen(argv[arg], "r");
        while (t && fgets(buf, sizeof buf, t))
        {
            uint64_t a; int ic, oc, l2, tlb, lat;
            if (sscanf(buf, "%lx %d %d %d %d %d", &a, &ic, &oc, &l2, &tlb, &lat) != 6) continue;
            a -= 0x555555554000ull;
            Count* c = 0;
            if (only) { if (a >= start && a < end) c = &per[(a - start) / line]; }
            else { int s = find(a); c = s >= 0 ? &counts[s] : 0; }
            total.samples += 1;
            if (!c) continue;
            c->samples += 1; c->ic += ic == 1; c->oc += oc == 1; c->l2 += l2 == 1; c->tlb += tlb == 1; c->lat += lat > 0 ? (uint64_t)lat : 0;
        }
        if (t) fclose(t);
    }
    if (only)
    {
        for (uint64_t b = 0; b < blocks; b++)
            if (per[b].samples) printf("%lx\t%lx\t%lu\t%lu\t%lu\t%lu\t%lu\n", start + b * line, b * line, per[b].samples, per[b].ic, per[b].oc, per[b].l2, per[b].lat);
    }
    else
    {
        for (int i = 0; i < symbol_count; i++)
            if (counts[i].samples) printf("%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n", symbols[i].name, counts[i].samples, counts[i].ic, counts[i].oc, counts[i].l2, counts[i].tlb, counts[i].lat);
        fprintf(stderr, "total samples %lu\n", total.samples);
    }
    return 0;
}
