// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Timing sensitivity on historical successful runs only. Never qualification.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUSTER_LIMIT 1024
typedef struct Sample Sample;
struct Sample
{
    bool candidate;
    bool later;
    unsigned hosts;
    unsigned allocated;
    char run[32];
    char job[32];
    int cpu;
    int overlap;
    int seconds;
    int runner;
    int step;
    int lead;
    int cap;
};

static Sample sample[BUSTER_LIMIT];
static unsigned used;

static void check(bool valid)
{
    if (!valid)
    {
        fputs("unexpected history row\n", stderr);
        exit(1);
    }
}

static int maximum(int a, int b)
{
    return a > b ? a : b;
}

static int minimum(int a, int b)
{
    return a < b ? a : b;
}

static int compare(const void* a, const void* b)
{
    const int left = *(const int*)a;
    const int right = *(const int*)b;
    return (left > right) - (left < right);
}

static int quantile(int* values, unsigned n, unsigned p)
{
    qsort(values, n, sizeof(*values), compare);
    return values[(n * p + 99) / 100 - 1];
}

static int number(const char* field)
{
    char* end;
    const long n = strtol(field, &end, 10);
    check(end != field && *end == 0 && n >= 0 && n < 10000000);
    return (int)n;
}

static void read_samples(void)
{
    char text[1024];
    check(fgets(text, sizeof(text), stdin) && !strncmp(text, "run\tevent\t", 10));
    while (fgets(text, sizeof(text), stdin))
    {
        char* fields[20];
        unsigned count = 0;
        for (char* f = strtok(text, "\t\n"); f; f = strtok(NULL, "\t\n"))
        {
            check(count < 20);
            fields[count++] = f;
        }
        check(count == 20 && used < BUSTER_LIMIT && number(fields[4]) == 1);
        const bool candidate = !strcmp(fields[1], "merge_group");
        check(candidate || !strcmp(fields[1], "pull_request"));
        if (strcmp(fields[11], "-"))
        {
            Sample* s = &sample[used++];
            check(strlen(fields[0]) < sizeof(s->run) && strlen(fields[11]) < sizeof(s->job));
            strcpy(s->run, fields[0]);
            strcpy(s->job, fields[11]);
            s->allocated = (unsigned)number(fields[6]);
            s->candidate = candidate;
            s->later = strcmp(fields[3], "2026-12-26T15:20:00Z") >= 0;
            s->hosts = (unsigned)number(fields[10]);
            s->seconds = maximum(number(fields[8]), number(fields[9]));
            s->runner = number(fields[7]);
            const int start = number(fields[13]);
            const int stop = number(fields[14]);
            s->step = stop - start;
            s->lead = start - number(fields[16]);
            const int peer = number(fields[15]) - number(fields[17]);
            const int verdict = number(fields[18]) - number(fields[19]);
            s->cap = maximum(0, minimum(peer, verdict));
            check(start > 0 && stop > start && s->seconds >= stop && s->hosts >= 2 && s->hosts <= 5);
        }
    }
    check(!ferror(stdin) && used);
}

static int centiseconds(const char* field)
{
    char* end;
    const long seconds = strtol(field, &end, 10);
    check(end != field && seconds >= 0 && seconds < 10000 && *end == '.' && strlen(end + 1) == 2 &&
          strspn(end + 1, "0123456789") == 2);
    return 100 * (int)seconds + number(end + 1);
}

// Join on both identifiers. Check individual slot sums in hundredths of
// a second. Only the separate table total has a rounding allowance.
static void read_costs(const char* path)
{
    FILE* file = fopen(path, "r");
    char text[1024];
    check(file && fgets(text, sizeof(text), file) && !strncmp(text, "run\tw1_job\t", 11));
    const unsigned slots[] = { 0, 1, 2, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26 };
    unsigned rows = 0;
    do
    {
        char* fields[30];
        unsigned count = 0;
        for (char* f = strtok(text, "\t\n"); f; f = strtok(NULL, "\t\n"))
        {
            check(count < 30);
            fields[count++] = f;
        }
        check(count == 30);
        Sample* found = NULL;
        if (rows)
        {
            for (unsigned i = 0; i < used; i += 1)
            {
                if (!strcmp(sample[i].run, fields[0]) && !strcmp(sample[i].job, fields[1]))
                {
                    check(!found && !sample[i].cpu);
                    found = &sample[i];
                }
            }
            check(found && (!strcmp(fields[29], "before") || !strcmp(fields[29], "moved")));
            found->cpu = centiseconds(fields[3]);
            found->overlap = centiseconds(fields[4]);
            check(found->cpu && found->overlap && centiseconds(fields[2]));
        }
        int total = 0;
        int overlap = 0;
        for (unsigned i = 0; i < sizeof(slots) / sizeof(slots[0]); i += 1)
        {
            const unsigned slot = slots[i];
            if (found)
            {
                const int cost = centiseconds(fields[5 + i]);
                total += cost;
                if (slot == 2 || (slot >= 7 && slot <= 16) || slot == 22)
                {
                    overlap += cost;
                }
            }
            else
            {
                char name[16];
                snprintf(name, sizeof(name), "slot_%u", slot);
                check(!strcmp(fields[5 + i], name));
            }
        }
        check(!found || (overlap == found->overlap && abs(total - found->cpu) <= 12));
        rows += 1;
    }
    while (fgets(text, sizeof(text), file));
    check(rows == used + 1 && !ferror(file) && !fclose(file));
}

static void estimate(unsigned period, bool candidate, int residual, int margin)
{
    int qualification[BUSTER_LIMIT];
    int runner[BUSTER_LIMIT];
    int step[BUSTER_LIMIT];
    int simulation[BUSTER_LIMIT];
    int cpu[BUSTER_LIMIT];
    int overlap[BUSTER_LIMIT];
    long sum = 0;
    unsigned allocated = 0;
    unsigned n = 0;
    unsigned ready = 0;
    unsigned critical = 0;
    unsigned substantial = 0;
    long total = 0;
    for (unsigned i = 0; i < used; i += 1)
    {
        const Sample* s = &sample[i];
        const bool include = period == 0 ? !s->later : period == 1 ? s->later : s->hosts == 5;
        if (include && s->candidate == candidate)
        {
            const bool available = s->lead > margin;
            const int saving = available ? minimum(s->cap, maximum(0, s->step - residual)) : 0;
            cpu[n] = s->cpu;
            overlap[n] = s->overlap;
            sum += s->overlap;
            allocated += s->allocated;
            qualification[n] = s->seconds;
            runner[n] = s->runner;
            step[n] = s->step;
            simulation[n] = s->seconds - saving;
            ready += available;
            critical += s->cap > 0;
            substantial += saving >= 30;
            total += saving;
            n += 1;
        }
    }
    if (n)
    {
        const char* group = period == 0 ? "initial" : period == 1 ? "later" : "five-host";
        const int median = quantile(qualification, n, 50);
        if (cpu[0])
        {
            printf("%s\t%s\t%u\t%u\t%d\t%d\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\n",
                   group, candidate ? "merge_group" : "pull_request", n, allocated,
                   median, quantile(qualification, n, 95),
                   quantile(runner, n, 50) / 60.0, quantile(runner, n, 95) / 60.0,
                   quantile(cpu, n, 50) / 100.0, quantile(cpu, n, 95) / 100.0,
                   quantile(overlap, n, 50) / 100.0, quantile(overlap, n, 95) / 100.0, sum / 100.0);
        }
        else
        {
            const int model = quantile(simulation, n, 50);
            printf("%s\t%s\t%d\t%d\t%u\t%u\t%u\t%u\t%d\t%d\t%d\t%.2f\t%.2f\t%d\t%d\t%d\t%.2f\n",
                   group, candidate ? "merge_group" : "pull_request", residual, margin, n, ready, critical, substantial,
                   quantile(step, n, 50), median, quantile(qualification, n, 95),
                   quantile(runner, n, 50) / 60.0, quantile(runner, n, 95) / 60.0,
                   model, quantile(simulation, n, 95), median - model, (double)total / n);
        }
    }
}

int main(int argc, char** argv)
{
    check(argc == 1 || argc == 2);
    read_samples();
    if (argc == 2)
    {
        read_costs(argv[1]);
        puts("window\tevent\tn\tallocated\tcheck_p50_s\tcheck_p95_s\trunner_p50_min\trunner_p95_min\tsecond_p50_cpu_s\tsecond_p95_cpu_s\toverlap_p50_cpu_s\toverlap_p95_cpu_s\toverlap_sum_cpu_s");
    }
    else
    {
        puts("window\tevent\tresidual_s\tmargin_s\tn\tready\tpositive_slack\tmodel_ge30\tstep_p50_s\tobserved_p50_s\tobserved_p95_s\trunner_p50_min\trunner_p95_min\tmodel_p50_s\tmodel_p95_s\tmodel_p50_gain_s\tmodel_mean_gain_s");
    }
    for (unsigned period = 0; period < 3; period += 1)
    {
        for (unsigned group = 0; group < 2; group += 1)
        {
            estimate(period, group != 0, 65, 0);
            if (argc == 1)
            {
                estimate(period, group != 0, 65, 5);
                estimate(period, group != 0, 65, 9);
                estimate(period, group != 0, 65, 10);
                estimate(period, group != 0, 65, 11);
                estimate(period, group != 0, 65, 12);
                estimate(period, group != 0, 65, 15);
                // Zero remaining time gives only an upper bound under the same cap.
                estimate(period, group != 0, 0, 10);
                estimate(period, group != 0, 0, 15);
                estimate(period, group != 0, 85, 15);
                estimate(period, group != 0, 40, 0);
            }
        }
    }
    return 0;
}
