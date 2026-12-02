// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Convert a Buster block map and absolute perf sample IPs to one profile row.
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv)
{
    FILE* map = argc == 5 ? fopen(argv[1], "r") : NULL;
    const uint64_t address = argc == 5 ? strtoull(argv[2], NULL, 16) : 0;
    const uint64_t minimum = argc == 5 ? strtoull(argv[4], NULL, 10) : 0;
    char* line = NULL;
    size_t capacity = 0;
    uint64_t* bounds = NULL;
    uint64_t* weights = NULL;
    uint32_t blocks = 0;
    char signature[17] = { 0 };
    bool valid = map != NULL && address != 0 && minimum != 0;

    // Diagnostics may precede the map. Accept exactly one map for this body.
    while (valid && getline(&line, &capacity, map) >= 0)
    {
        char name[256];
        char hash[17];
        uint32_t count;
        int offset = 0;
        if (sscanf(line, "tier1-layout-map-v1 %255s %16[0-9a-f] %" SCNu32 " %n", name, hash, &count, &offset) == 3 &&
            offset > 0 && strcmp(name, argv[3]) == 0)
        {
            valid = blocks == 0 && strlen(hash) == 16 && count >= 2 && count < 10000000;
            if (valid)
            {
                blocks = count;
                memcpy(signature, hash, sizeof(signature));
                bounds = calloc((size_t)blocks + 1, sizeof(*bounds));
                weights = calloc(blocks, sizeof(*weights));
                valid = bounds != NULL && weights != NULL;
            }
            const char* token = line + offset;
            for (uint32_t block = 0; valid && block <= blocks; block += 1)
            {
                char* end;
                bounds[block] = strtoull(token, &end, 10);
                valid = token != end && (block == 0 ? bounds[block] == 0 : bounds[block] >= bounds[block - 1]);
                token = end;
            }
        }
    }
    valid = valid && blocks != 0 && !ferror(map);
    uint64_t total = 0;
    while (valid && getline(&line, &capacity, stdin) >= 0)
    {
        char* end;
        const uint64_t sample = strtoull(line, &end, 16);
        const uint64_t offset = sample - address;
        if (end != line && sample >= address && offset < bounds[blocks])
        {
            uint32_t first = 0;
            uint32_t past = blocks;
            while (first + 1 < past)
            {
                const uint32_t middle = first + (past - first) / 2;
                if (offset >= bounds[middle])
                {
                    first = middle;
                }
                else
                {
                    past = middle;
                }
            }
            weights[first] += 1;
            total += 1;
        }
    }
    valid = valid && total != 0 && !ferror(stdin);
    if (valid)
    {
        printf("%s %s %" PRIu64 " %" PRIu32, argv[3], signature, minimum, blocks);
        uint32_t hot = 0;
        for (uint32_t block = 0; block < blocks; block += 1)
        {
            printf(" %" PRIu64, weights[block]);
            hot += weights[block] >= minimum;
        }
        putchar('\n');
        fprintf(stderr, "%s: %" PRIu64 " samples, %" PRIu32 "/%" PRIu32 " hot blocks at threshold %" PRIu64 "\n", argv[3], total, hot, blocks, minimum);
        valid = hot != 0 && hot != blocks;
    }
    else
    {
        fprintf(stderr, "usage: layout-samples MAP SYMBOL_ADDRESS_HEX C_NAME MINIMUM < PERF_IPS\n");
    }
    if (map != NULL)
    {
        fclose(map);
    }
    free(line);
    free(bounds);
    free(weights);
    return valid ? 0 : 1;
}
