#include "row.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { rows = 4096, repeats = 513 };
static struct Row entries[rows], left[rows], right[rows], sorted[rows], output[rows];
static unsigned order[rows];

static unsigned mix(unsigned x)
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    return x;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    const int merge = strcmp(argv[1], "merge") == 0;
    if (!merge && strcmp(argv[1], "gather") != 0) return 2;
    unsigned nl = 0, nr = 0;
    for (unsigned i = 0; i < rows; ++i) {
        entries[i].key = 3*i;
        for (unsigned j = 0; j < sizeof(entries[i].data); ++j)
            entries[i].data[j] = (unsigned char)mix(5*i + 17*j);
        if (mix(i) & 1u) left[nl++] = entries[i];
        else right[nr++] = entries[i];
        order[i] = (i * 641u + 63u) % rows;
    }
    for (unsigned i = 0; i < rows; ++i) sorted[i] = entries[merge ? i : order[i]];
    memset(output, 0xff, sizeof(output));
    for (unsigned pass = 0; pass < repeats; ++pass) {
        if (merge) merge_runs(output, left, nl, right, nr);
        else gather_rows(output, entries, order, rows);
        const unsigned slot = mix(pass) % rows;
        if (memcmp(output + slot, sorted + slot, sizeof(*output))) return 3;
    }
    if (memcmp(output, sorted, sizeof(output))) return 4;
    uint64_t digest = UINT64_C(14695981039346656037);
    const unsigned char *bytes = (const unsigned char *)output;
    for (unsigned i = 0; i < sizeof(output); ++i) {
        digest ^= bytes[i];
        digest *= UINT64_C(1099511628211);
    }
    printf("%016llx\n", (unsigned long long)digest);
    return 0;
}
