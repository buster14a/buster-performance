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

static void estimate(unsigned period, bool candidate, int residual, int margin)
{
    int qualification[BUSTER_LIMIT];
    int runner[BUSTER_LIMIT];
    int step[BUSTER_LIMIT];
    int simulation[BUSTER_LIMIT];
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
        const int model = quantile(simulation, n, 50);
        printf("%s\t%s\t%d\t%d\t%u\t%u\t%u\t%u\t%d\t%d\t%d\t%.2f\t%.2f\t%d\t%d\t%d\t%.2f\n",
               group, candidate ? "merge_group" : "pull_request", residual, margin, n, ready, critical, substantial,
               quantile(step, n, 50), median, quantile(qualification, n, 95),
               quantile(runner, n, 50) / 60.0, quantile(runner, n, 95) / 60.0,
               model, quantile(simulation, n, 95), median - model, (double)total / n);
    }
}

int main(void)
{
    read_samples();
    puts("window\tevent\tresidual_s\tmargin_s\tn\tready\tpositive_slack\tmodel_ge30\tstep_p50_s\tobserved_p50_s\tobserved_p95_s\trunner_p50_min\trunner_p95_min\tmodel_p50_s\tmodel_p95_s\tmodel_p50_gain_s\tmodel_mean_gain_s");
    for (unsigned period = 0; period < 3; period += 1)
    {
        for (unsigned group = 0; group < 2; group += 1)
        {
            estimate(period, group != 0, 65, 0);
            estimate(period, group != 0, 65, 5);
            estimate(period, group != 0, 65, 15);
            estimate(period, group != 0, 85, 15);
            estimate(period, group != 0, 40, 0);
        }
    }
    return 0;
}
