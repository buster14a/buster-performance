// Within-compile shares. Rows grouped by repetition, in order, from scripts/read.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUSTER_LIMIT 2048

typedef struct Cost
{
    double all;
    double packing;
    double fold;
    double other;
    double file;
} Cost;

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

static void shares(const char* path)
{
    FILE* f = fopen(path, "r");
    if (f == NULL)
    {
        perror(path);
        exit(1);
    }
    Cost rows[BUSTER_LIMIT] = { 0 };
    char line[1024];
    unsigned count = 0;
    while (fgets(line, sizeof(line), f))
    {
        double cycles;
        char phase[32];
        unsigned rep;
        if (sscanf(line, "%u %31s %lf", &rep, phase, &cycles) == 3)
        {
            if (rep >= BUSTER_LIMIT || rep != count)
            {
                exit(1);
            }
            Cost* r = &rows[rep];
            if (strcmp(phase, "empty") != 0)
            {
                r->all += cycles;
            }
            if (strcmp(phase, "sym_str") == 0 || strncmp(phase, "rela_", 5) == 0)
            {
                r->packing += cycles;
            }
            else if (strcmp(phase, "fold") == 0)
            {
                r->fold = cycles;
            }
            else if (strcmp(phase, "unnamed") == 0 || strcmp(phase, "got") == 0 || strcmp(phase, "tls") == 0 || strcmp(phase, "null") == 0)
            {
                r->other += cycles;
            }
            else if (strcmp(phase, "file") == 0)
            {
                r->file = cycles;
                count += 1;
            }
        }
    }
    fclose(f);
    if (count < 1u)
    {
        exit(1);
    }
    printf("%s\t%u", path, count);
    for (unsigned field = 0u; field < 4u; field += 1u)
    {
        double samples[BUSTER_LIMIT];
        for (unsigned i = 0; i < count; i += 1)
        {
            const Cost r = rows[i];
            const double n = field == 3 ? r.file : r.packing + (field > 0 ? r.fold : 0) + (field == 2 ? r.other : 0);
            samples[i] = 100.0 * n / r.all;
        }
        qsort(samples, count, sizeof(double), compare);
        printf("\t%.2f\t%.2f\t%.2f", samples[count / 4], samples[count / 2], samples[3 * count / 4]);
    }
    putchar('\n');
}

int main(int argc, char** argv)
{
    puts("input\treps\tpack_q1\tpack_med\tpack_q3\twith_fold_q1\twith_fold_med\twith_fold_q3\tpipeline_q1\tpipeline_med\tpipeline_q3\tfile_q1\tfile_med\tfile_q3");
    for (int i = 1; i < argc; i += 1)
    {
        shares(argv[i]);
    }
    return 0;
}
