// cgblocks.c: a function's per-block execution counts for #3894's layout experiment.
//   cgblocks CALLGRIND BASE ADDRESSES DUMP E_INDEX N_INDEX > HOT
// CALLGRIND: callgrind's output with --dump-instr=yes ("positions: instr line"); BASE: where valgrind loaded the PIE
// (callgrind's addresses less BASE are the file's); ADDRESSES: the function's instruction addresses in order (hex, one a
// line, from objdump); DUMP: the experiment build's BUSTER_X3894_DUMP, whose E_INDEX-th "E" line (from 0) is the
// function's emission (blocks, records, each block's first record) and N_INDEX-th "N" line its layout's numbering (old
// blocks, instructions, new blocks, each old block's new id or -1). Each new block's count is its instructions' largest
// self count (stubs included); each old block takes its new block's. Prints "match OLD INSTRUCTIONS", then "OLD COUNT".
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static char* read_line(FILE* f)
{
    size_t cap = 1 << 16, n = 0;
    char* s = malloc(cap);
    int c;
    while ((c = fgetc(f)) != EOF && c != '\n')
    {
        if (n + 1 == cap) s = realloc(s, cap *= 2);
        s[n++] = (char)c;
    }
    if (c == EOF && n == 0) { free(s); return NULL; }
    s[n] = 0;
    return s;
}

// The DUMP's k-th line starting with `tag`, as numbers after the tag.
static long* dump_line(const char* path, char tag, int k, int* count)
{
    FILE* f = fopen(path, "r");
    char* s;
    int seen = 0;
    long* v = NULL;
    while (f && (s = read_line(f)) != NULL)
    {
        if (s[0] == tag && s[1] == ' ' && seen++ == k)
        {
            int cap = 1024, n = 0;
            v = malloc(sizeof(long) * cap);
            char* p = s + 2;
            char* end;
            for (long x = strtol(p, &end, 10); end != p; p = end, x = strtol(p, &end, 10))
            {
                if (n == cap) v = realloc(v, sizeof(long) * (cap *= 2));
                v[n++] = x;
            }
            *count = n;
        }
        free(s);
    }
    if (f) fclose(f);
    return v;
}

int main(int argc, char** argv)
{
    if (argc != 7) { fprintf(stderr, "usage: cgblocks CALLGRIND BASE ADDRESSES DUMP E_INDEX N_INDEX\n"); return 2; }
    const uint64_t base = strtoull(argv[2], NULL, 0);
    // The function's instructions.
    FILE* af = fopen(argv[3], "r");
    uint64_t* addresses = malloc(sizeof(uint64_t) * 200000);
    int instructions = 0;
    char buf[256];
    while (af && fgets(buf, sizeof buf, af) && instructions < 200000) addresses[instructions++] = strtoull(buf, NULL, 16);
    if (af) fclose(af);
    if (instructions == 0) { fprintf(stderr, "no addresses\n"); return 1; }
    const uint64_t lo = addresses[0], hi = addresses[instructions - 1] + 16;
    uint64_t* self = calloc(hi - lo, sizeof(uint64_t));
    // Callgrind's self counts by address in [lo, hi).
    FILE* cg = fopen(argv[1], "r");
    char* s;
    uint64_t address = 0;
    int skip = 0;
    while (cg && (s = read_line(cg)) != NULL)
    {
        if (strncmp(s, "calls=", 6) == 0) { skip = 1; free(s); continue; }
        char c = s[0];
        if (!((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '*')) { free(s); continue; }
        char* p = s;
        if (p[0] == '0' && p[1] == 'x') address = strtoull(p, &p, 16);
        else if (p[0] == '+') address += strtoull(p + 1, &p, 0);
        else if (p[0] == '-') address -= strtoull(p + 1, &p, 0);
        else if (p[0] == '*') p += 1;
        else address = strtoull(p, &p, 0);
        // The line field, then Ir.
        char* q = p;
        strtoull(q, &q, 0);
        while (*q == ' ') q++;
        if (*q == '+' || *q == '-' || *q == '*') { while (*q && *q != ' ') q++; }
        uint64_t ir = strtoull(q, NULL, 10);
        if (!skip && address >= base + lo && address < base + hi) self[address - base - lo] += ir;
        skip = 0;
        free(s);
    }
    if (cg) fclose(cg);
    int en = 0, nn = 0;
    long* e = dump_line(argv[4], 'E', atoi(argv[5]), &en);
    long* n = dump_line(argv[4], 'N', atoi(argv[6]), &nn);
    if (!e || !n) { fprintf(stderr, "no E/N line\n"); return 1; }
    const long blocks = e[0], records = e[1];
    if (records != instructions || en != blocks + 2) { fprintf(stderr, "records %ld vs instructions %d, E fields %d vs %ld\n", records, instructions, en, blocks + 2); return 1; }
    const long old_blocks = n[0], ir_instructions = n[1], new_blocks = n[2];
    if (new_blocks != blocks || nn != old_blocks + 3) { fprintf(stderr, "new blocks %ld vs %ld, N fields %d\n", new_blocks, blocks, nn); return 1; }
    uint64_t* counts = calloc(blocks, sizeof(uint64_t));
    for (long b = 0; b < blocks; b++)
    {
        const long first = e[2 + b], end = b + 1 < blocks ? e[3 + b] : records;
        for (long r = first; r < end; r++)
        {
            const uint64_t x = self[addresses[r] - lo];
            counts[b] = x > counts[b] ? x : counts[b];
        }
    }
    printf("match %ld %ld\n", old_blocks, ir_instructions);
    for (long b = 0; b < old_blocks; b++)
        if (n[3 + b] >= 0) printf("%ld %lu\n", b, counts[n[3 + b]]);
    uint64_t total = 0, hot = 0;
    for (long b = 0; b < blocks; b++) { total += counts[b] != 0; hot += counts[b] >= 1000; }
    fprintf(stderr, "blocks %ld: executed %lu, >= 1000 runs %lu\n", blocks, total, hot);
    return 0;
}
