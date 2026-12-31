// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare complete live B1 modules while the four instrumented compilers run.
// No digest or IR normalization participates in the equality decision.
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ARMS = 4, PAIRS = 4, CHUNK = 65536 };
static const unsigned pair[PAIRS][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 0, 2 } };
static unsigned char buffer[ARMS][CHUNK];

static int invalid(const char* message, const char* unit)
{
    fprintf(stderr, "%s at %s\n", message, unit);
    return 2;
}

static void report(const char* unit, unsigned built, unsigned refused, uint64_t bytes,
                   const unsigned changed[PAIRS])
{
    printf("%s\t%u\t%u\t%" PRIu64 "\t%u\t%u\t%u\t%u\n",
           unit, built, refused, bytes, changed[0], changed[1], changed[2], changed[3]);
    if (fflush(stdout) != 0) exit(2);
}

int main(int argc, char** argv)
{
    if (argc != 6)
    {
        fprintf(stderr, "usage: live-compare main|extra MERGE FIX RESOLVED EARLY\n");
        return 2;
    }
    int main_set = strcmp(argv[1], "main") == 0;
    if (!main_set && strcmp(argv[1], "extra") != 0) return 2;
    FILE* pipes[ARMS];
    for (unsigned a = 0; a < ARMS; ++a)
    {
        pipes[a] = fopen(argv[a + 2], "rb");
        if (!pipes[a]) return invalid("open failed", argv[a + 2]);
    }
    char unit[400] = { 0 };
    unsigned seen = 0, built = 0, refused = 0, changed[PAIRS] = { 0 };
    uint64_t bytes = 0;
    puts("unit\tbuilt\trefused\tbytes\tmerge_fix\tfix_resolved\tresolved_early\tmerge_resolved");
    for (;;)
    {
        char line[ARMS][512];
        unsigned end = 0;
        for (unsigned a = 0; a < ARMS; ++a)
        {
            if (!fgets(line[a], sizeof line[a], pipes[a]))
            {
                if (ferror(pipes[a])) return invalid("read error", unit);
                ++end;
            }
        }
        if (end == ARMS) break;
        if (end) return invalid("unequal lengths", unit);
        for (unsigned a = 1; a < ARMS; ++a)
        {
            if (strcmp(line[a], line[0]))
            {
                fprintf(stderr, "arm 0 %sarm %u %s", line[0], a, line[a]);
                return invalid("frame headers differ", unit);
            }
        }
        if (!strchr(line[0], '\n')) return invalid("short header", unit);
        unsigned id, count;
        size_t size;
        char trailing;
        if (line[0][0] == 'U')
        {
            if (seen) report(unit, built, refused, bytes, changed);
            if (sscanf(line[0], "U %399s %c", unit, &trailing) != 1) return invalid("bad unit name", unit);
            ++seen;
            built = refused = 0;
            bytes = 0;
            memset(changed, 0, sizeof changed);
            continue;
        }
        if (!seen) return invalid("missing unit", unit);
        if (line[0][0] == 'R')
        {
            if (sscanf(line[0], "R %u %u %c", &id, &count, &trailing) != 2) return invalid("bad refusal", unit);
            ++refused;
            continue;
        }
        if (sscanf(line[0], "B %u %u %zu %c", &id, &count, &size, &trailing) != 3 ||
            !size || size > (128u << 20)) return invalid("bad module header", unit);
        ++built;
        bytes += size;
        unsigned different[PAIRS] = { 0 };
        while (size > 0)
        {
            size_t part = size < CHUNK ? size : CHUNK;
            for (unsigned a = 0; a < ARMS; ++a)
                if (fread(buffer[a], 1, part, pipes[a]) != part) return invalid("truncated module", unit);
            for (unsigned k = 0; k < PAIRS; ++k)
                different[k] |= memcmp(buffer[pair[k][0]], buffer[pair[k][1]], part) != 0;
            size -= part;
        }
        for (unsigned k = 0; k < PAIRS; ++k)
        {
            if (different[k])
            {
                ++changed[k];
                fprintf(stderr, "%s\t%u\t%u\t%u\t%u\n", unit, id, count, pair[k][0], pair[k][1]);
                if (main_set || k == 2) return invalid("unexpected raw difference", unit);
            }
        }
    }
    if (seen) report(unit, built, refused, bytes, changed);
    if (seen != (main_set ? 1594u : 273u)) return invalid("unit count", unit);
    for (unsigned a = 0; a < ARMS; ++a)
        if (fclose(pipes[a]) != 0) return invalid("close error", unit);
    return ferror(stdout) ? 2 : 0;
}
