// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Extract unequal live modules in a second pass over the 13 known supplemental cases.
// Directories before/ and after/ must exist in this disposable working directory.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char buf[2][128u << 20];

int main(int argc, char** argv)
{
    if (argc != 4 || strspn(argv[1], "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") != strlen(argv[1]))
        return 2;
    FILE* f[2] = { fopen(argv[2], "rb"), fopen(argv[3], "rb") };
    if (!f[0] || !f[1]) return 2;
    char a[128], b[128], extra;
    unsigned changed = 0, round = 0;
    while (fgets(a, sizeof a, f[0]))
    {
        ++round;
        if (!fgets(b, sizeof b, f[1]) || strcmp(a, b)) return 3;
        unsigned fi, count;
        size_t len;
        if (sscanf(a, "R %u %u %c", &fi, &count, &extra) == 2) continue;
        if (sscanf(a, "B %u %u %zu %c", &fi, &count, &len, &extra) != 3 || !len || len > sizeof buf[0]) return 4;
        for (unsigned w = 0; w < 2; ++w)
            if (fread(buf[w], 1, len, f[w]) != len) return 5;
        if (memcmp(buf[0], buf[1], len))
        {
            char filename[512], path[640];
            if (snprintf(filename, sizeof filename, "%s-%05u.ir", argv[1], round) >= (int)sizeof filename) return 6;
            for (unsigned w = 0; w < 2; ++w)
            {
                snprintf(path, sizeof path, "%s/%s", w ? "after" : "before", filename);
                FILE* out = fopen(path, "wb");
                if (!out || fwrite(buf[w], 1, len, out) != len || fclose(out)) return 7;
            }
            printf("%s\t%u\t%u\t%zu\t%s\n", argv[1], fi, count, len, filename);
            ++changed;
        }
    }
    if (!changed || fgetc(f[1]) != EOF || ferror(f[0]) || ferror(f[1]) || ferror(stdout)) return 8;
    return fclose(f[0]) || fclose(f[1]);
}
