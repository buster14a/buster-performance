// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Combine raw single-compiler function counters for a series of fresh processes.
// The number and order of counters come from blocks.c's listing for this binary.
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: sum-functions FUNCTION_COUNT TOTALS_TSV LOG...\n");
        return 2;
    }
    const unsigned n = (unsigned)strtoul(argv[1], NULL, 10);
    if (!n || n > 100000u) return 2;
    uint64_t* totals = calloc(n, sizeof(*totals));
    uint64_t* file = calloc(n, sizeof(*file));
    FILE* const by_file = fopen(argv[2], "w");
    if (!by_file || !totals || !file) return 2;
    for (int i = 3; i < argc; ++i)
    {
        FILE* const input = fopen(argv[i], "rb");
        if (!input || fread(file, sizeof(*file), n, input) != n || fgetc(input) != EOF ||
            ferror(input) || fclose(input) != 0)
        {
            fprintf(stderr, "wrong counter file for %s\n", argv[i]);
            return 1;
        }
        uint64_t sum = 0;
        for (unsigned j = 0u; j < n; ++j)
        {
            totals[j] += file[j];
            sum += file[j];
        }
        if (!sum || fprintf(by_file, "%s\t%" PRIu64 "\n", argv[i], sum) < 0) return 1;
    }
    for (unsigned i = 0; i < n; ++i) printf("%" PRIu64 "\n", totals[i]);
    free(totals);
    free(file);
    return fclose(by_file) != 0 || fflush(stdout) != 0;
}
