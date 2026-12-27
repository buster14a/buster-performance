// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// C2, #5715. Read a frozen recipe and a pristine file. Write just one changed file to stdout.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(bool ok, const char* msg)
{
    if (!ok)
    {
        fprintf(stderr, "seed: %s\n", msg);
        exit(1);
    }
}

static void insert_guard(const char* id, const char* unit, unsigned line)
{
    FILE* const file = fopen("guard.h", "r");
    check(file != NULL, "guard.h");
    printf("#define BUSTER_C2_ID \"%s\"\n#define BUSTER_C2_FILE \"%s.c\"\n", id, unit);
    char buf[4096];
    while (fgets(buf, sizeof(buf), file) != NULL)
    {
        fputs(buf, stdout);
    }
    check(!ferror(file) && fclose(file) == 0, "read guard");
    printf("#line %u\n", line + 1u);
}

int main(int argc, char** argv)
{
    check(argc == 4, "usage (in record directory): seed ID lower|encode SOURCE");
    FILE* const table = fopen("seeds.tsv", "r");
    check(table != NULL, "seeds.tsv");
    char recipe[2048], buf[16384];
    unsigned rows = 0u;
    while (fgets(recipe, sizeof(recipe), table) != NULL)
    {
        char* const id = strtok(recipe, "\t");
        if (id != NULL && strcmp(id, argv[1]) == 0)
        {
            rows += 1u;
            (void)strtok(NULL, "\t");
            const char* const unit = strtok(NULL, "\t");
            const char* const stage = strtok(NULL, "\t");
            const char* const number = strtok(NULL, "\t");
            const char* const before = strtok(NULL, "\t");
            const char* const when = strtok(NULL, "\t");
            const char* const after = strtok(NULL, "\t\n");
            check(after != NULL && strcmp(stage, argv[2]) == 0 && strtok(NULL, "\t\n") == NULL, "bad row");
            const unsigned site = (unsigned)strtoul(number, NULL, 10);
            FILE* const file = fopen(argv[3], "r");
            check(file != NULL, "open source");
            unsigned line = 0u, guards = 0u, edits = 0u;
            while (fgets(buf, sizeof(buf), file) != NULL)
            {
                line += 1u;
                check(strchr(buf, '\n') != NULL, "source line truncated");
                if (line == site)
                {
                    char* const at = strstr(buf, before);
                    check(guards == 1u && at != NULL && strstr(at + 1, before) == NULL, "absent or ambiguous site");
                    *at = '\0';
                    printf("%s(((%s) && c2_hit(eng)) ? (%s) : (%s))%s", buf, when, after, before, at + strlen(before));
                    edits += 1u;
                }
                else
                {
                    fputs(buf, stdout);
                }
                if (strcmp(buf, "#include <buster/compiler/c_wavefront_base.h>\n") == 0)
                {
                    insert_guard(id, unit, line);
                    guards += 1u;
                }
            }
            check(!ferror(file) && fclose(file) == 0 && edits == 1u && guards == 1u, "expected one edit");
        }
    }
    check(!ferror(table) && fclose(table) == 0 && rows == 1u, "expected one seed");
    check(fflush(stdout) == 0, "write");
    return 0;
}
