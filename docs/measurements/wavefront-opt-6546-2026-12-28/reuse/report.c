// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Run from the evidence root, supplying compare's two object directories.
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ID_KINDS = 4, METRICS = 5, EVENTS = 12, LENGTH = ID_KINDS * METRICS + EVENTS };

static const char* const kinds[] = { "typedef", "object", "prototype", "definition" };

static void require(bool ok, const char* name)
{
    if (!ok)
    {
        fprintf(stderr, "check failed for %s\n", name);
        exit(2);
    }
}

static void report(FILE* names, FILE* lists, const char* corpus, const char* arm, const uint64_t* sums)
{
    for (unsigned i = 0u; i < ID_KINDS; i += 1u)
    {
        fprintf(names, "%s\t%s\t%s", corpus, arm, kinds[i]);
        for (unsigned j = 0u; j < METRICS; j += 1u)
        {
            fprintf(names, "\t%" PRIu64, sums[i * METRICS + j]);
        }
        fputc('\n', names);
    }
    fprintf(lists, "%s\t%s", corpus, arm);
    for (unsigned j = ID_KINDS * METRICS; j < LENGTH; j += 1u)
    {
        fprintf(lists, "\t%" PRIu64, sums[j]);
    }
    fputc('\n', lists);
}

static void process(const char* directory, const char* arm, FILE* names, FILE* lists)
{
    FILE* const order = fopen("inputs.tsv", "r");
    require(order != NULL, "inputs.tsv");
    char unit[128];
    char corpus[128] = "";
    uint64_t sums[LENGTH] = { 0 };
    unsigned count = 0u;
    while (fscanf(order, "%127s %*s", unit) == 1)
    {
        char current[128];
        require(sscanf(unit, "%127[^-]", current) == 1, unit);
        if (strcmp(corpus, current) != 0)
        {
            if (*corpus != 0)
            {
                report(names, lists, corpus, arm, sums);
                memset(sums, 0, sizeof(sums));
            }
            strcpy(corpus, current);
        }
        char path[8192];
        require((size_t)snprintf(path, sizeof(path), "%s/%s.o.log", directory, unit) < sizeof(path), unit);
        FILE* const file = fopen(path, "r");
        require(file != NULL, path);
        char line[8192];
        unsigned found = 0u;
        printf("%s\t%s", unit, arm);
        while (fgets(line, sizeof(line), file) != NULL)
        {
            if (strncmp(line, "reach_", 6u) == 0)
            {
                const bool ids = found < ID_KINDS;
                char* field = strtok(line, " \t\n");
                require(found <= ID_KINDS && strcmp(field, ids ? "reach_id" : "reach_list") == 0, path);
                if (ids)
                {
                    field = strtok(NULL, " \t\n");
                    require(field != NULL && strcmp(field, kinds[found]) == 0, path);
                }
                const unsigned width = ids ? METRICS : EVENTS;
                for (unsigned i = 0u; i < width; i += 1u)
                {
                    field = strtok(NULL, " \t\n");
                    require(field != NULL && *field >= '0' && *field <= '9', path);
                    char* end = NULL;
                    const uint64_t n = strtoull(field, &end, 10);
                    require(*end == 0, path);
                    sums[found * METRICS + i] += n;
                    printf("\t%" PRIu64, n);
                }
                require(strtok(NULL, " \t\n") == NULL, path);
                found += 1u;
            }
        }
        require(found == ID_KINDS + 1u && !ferror(file) && fclose(file) == 0, path);
        putchar('\n');
        count += 1u;
    }
    require(count == 1594u && !ferror(order) && fclose(order) == 0, "input count");
    report(names, lists, corpus, arm, sums);
}

int main(int argc, char** argv)
{
    require(argc == 3, "usage: report BASE_OBJECTS HEAD_OBJECTS > reuse/units.tsv");
    FILE* const names = fopen("reuse/names.tsv", "w");
    FILE* const lists = fopen("reuse/lists.tsv", "w");
    require(names != NULL && lists != NULL, "output files");
    const char* const events = "stored\tread\tcalls\tearly\tpending\tpending_read\tlazy_records\tparsed_records\tfunctions\temitted\textra_full\textra_result";
    const char* const cols[] = { "bindings", "initial", "full", "result_only", "resolutions" };
    fputs("corpus\tarm\tkind\tbindings\tinitial\tfull\tresult_only\tresolutions\n", names);
    fprintf(lists, "corpus\tarm\t%s\n", events);
    printf("unit\tarm");
    for (unsigned i = 0u; i < ID_KINDS; i += 1u)
    {
        for (unsigned j = 0u; j < METRICS; j += 1u)
        {
            printf("\t%s_%s", kinds[i], cols[j]);
        }
    }
    printf("\t%s\n", events);
    process(argv[1], "base", names, lists);
    process(argv[2], "head", names, lists);
    require(fclose(names) == 0 && fclose(lists) == 0 && !ferror(stdout), "writing tables");
    return 0;
}
