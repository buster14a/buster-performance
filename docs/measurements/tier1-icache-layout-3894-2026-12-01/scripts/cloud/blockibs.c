// blockibs.c: IBS fetch samples per block of one function, keyed by the block's smallest pre-layout id (the same in
// base and head, whose IR before allocation is the same).
//   blockibs DUMP E_INDEX N_INDEX ADDRESSES TSV... > "OLD NEW START BYTES SAMPLES IC OC LAT" lines
// DUMP, E_INDEX, N_INDEX, ADDRESSES as cgblocks.c's (ADDRESSES: the function's instructions' file addresses); TSV:
// ibs2tsv.sh's samples of a run with ASLR off (base 0x555555554000).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static long* dump_line(const char* path, char tag, int k, int* count)
{
    FILE* f = fopen(path, "r");
    static char line[1 << 20];
    int seen = 0;
    long* v = NULL;
    while (f && fgets(line, sizeof line, f))
    {
        if (line[0] == tag && line[1] == ' ' && seen++ == k)
        {
            int cap = 1024, n = 0;
            v = malloc(sizeof(long) * cap);
            char* p = line + 2;
            char* end;
            for (long x = strtol(p, &end, 10); end != p; p = end, x = strtol(p, &end, 10))
            {
                if (n == cap) v = realloc(v, sizeof(long) * (cap *= 2));
                v[n++] = x;
            }
            *count = n;
        }
    }
    if (f) fclose(f);
    return v;
}

int main(int argc, char** argv)
{
    if (argc < 5) { fprintf(stderr, "usage: blockibs DUMP E_INDEX N_INDEX ADDRESSES TSV...\n"); return 2; }
    int en = 0, nn = 0;
    long* e = dump_line(argv[1], 'E', atoi(argv[2]), &en);
    long* n = dump_line(argv[1], 'N', atoi(argv[3]), &nn);
    FILE* af = fopen(argv[4], "r");
    static uint64_t addresses[200000];
    int count = 0;
    char buf[256];
    while (af && fgets(buf, sizeof buf, af) && count < 200000) addresses[count++] = strtoull(buf, NULL, 16);
    if (!e || !n || e[1] != count || n[2] != e[0]) { fprintf(stderr, "dump and addresses disagree\n"); return 1; }
    const long blocks = e[0], old_blocks = n[0];
    long* old = malloc(sizeof(long) * blocks);
    for (long b = 0; b < blocks; b++) old[b] = -1;
    for (long o = old_blocks - 1; o >= 0; o--) if (n[3 + o] >= 0) old[n[3 + o]] = o;
    uint64_t* start = malloc(sizeof(uint64_t) * (blocks + 1));
    for (long b = 0; b < blocks; b++) start[b] = addresses[e[2 + b]];
    start[blocks] = addresses[count - 1] + 16;
    uint64_t (*c)[4] = calloc(blocks, sizeof *c);
    for (int a = 5; a < argc; a++)
    {
        FILE* t = fopen(argv[a], "r");
        while (t && fgets(buf, sizeof buf, t))
        {
            uint64_t x; int ic, oc, l2, tlb, lat;
            if (sscanf(buf, "%lx %d %d %d %d %d", &x, &ic, &oc, &l2, &tlb, &lat) != 6) continue;
            x -= 0x555555554000ull;
            if (x < start[0] || x >= start[blocks]) continue;
            long lo = 0, hi = blocks - 1;
            while (lo < hi) { long mid = (lo + hi + 1) / 2; if (start[mid] <= x) lo = mid; else hi = mid - 1; }
            c[lo][0] += 1; c[lo][1] += ic == 1; c[lo][2] += oc == 1; c[lo][3] += lat > 0 ? lat : 0;
        }
        if (t) fclose(t);
    }
    for (long b = 0; b < blocks; b++)
        printf("%ld %ld %lx %lu %lu %lu %lu %lu\n", old[b], b, start[b], start[b + 1] - start[b], c[b][0], c[b][1], c[b][2], c[b][3]);
    return 0;
}
