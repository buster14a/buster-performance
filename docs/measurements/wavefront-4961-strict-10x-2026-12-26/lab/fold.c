// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Aggregate the per-process observations, preserving the complete vector.
#include "read.h"

int main(int argc, char** argv)
{
    insist(argc == 4, "fold input nsites nprocesses");
    const unsigned long n = number(argv[2]);
    const unsigned long processes = number(argv[3]);
    insist(n > 0 && n < 1000000 && processes > 0 && processes <= 2048, "bounds");
    FILE* in = file_at("rb", "%s", argv[1]);
    uint64_t* s = calloc(n, sizeof(*s));
    uint64_t* x = calloc(n, sizeof(*x));
    insist(x && s, "count space");
    for (unsigned i = 0; i < processes; ++i)
    {
        insist(fread(x, sizeof(*x), n, in) == n, "short run");
        for (unsigned j = 0; j < n; ++j)
        {
            s[j] += x[j];
            insist(x[j] <= UINT64_C(10000000000) && s[j] >= x[j], "count overflow");
        }
    }
    insist(fgetc(in) == EOF && feof(in), "extra or corrupt records");
    fclose(in);
    printf("sites\t%lu\t%lu\n", n, processes);
    for (unsigned j = 0; j < n; ++j)
    {
        if (s[j])
        {
            printf("%u\t%lu\n", j, (unsigned long)s[j]);
        }
    }
    free(x);
    free(s);
    return ferror(stdout) != 0;
}
