// From profile/, read events.tsv and windows.tsv and check each subtotal against the independent symbol counts.
// IPs below an end address belong to the window. All symbols outside the stage stay outside, including libc.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SUPPORT, SIZE, INDIRECT, INCOMING, BATCHES, FUNC, EXPAND, COPY, HELPERS, EMIT, MATCH, DRIVER, PARTS };
static const char* const names[] = {
    "support", "size", "indirect", "incoming", "batches", "other-func", "other-ops", "copies", "helpers", "K-Emit", "K-Match-symbol", "driver",
};
typedef struct
{
    unsigned lo, hi;
    int arm, part;
} Window;

static int arm(const char* label)
{
    if (strcmp(label, "base") && strcmp(label, "head"))
    {
        abort();
    }
    return strcmp(label, "head") == 0;
}

static FILE* source(const char* name, const char* suffix)
{
    char path[256];
    snprintf(path, sizeof(path), "%s.%s", name, suffix);
    FILE* const file = fopen(path, "r");
    if (file == NULL)
    {
        perror(path);
        exit(1);
    }
    return file;
}

static int piece(const char* sym)
{
    int p = -1;
    if (!strcmp(sym, "wf_opt_emit_func"))
    {
        p = FUNC;
    }
    else if (!strcmp(sym, "wf_ke_ops"))
    {
        p = EXPAND;
    }
    else if (!strcmp(sym, "wf_ke_copies"))
    {
        p = COPY;
    }
    else if (!strncmp(sym, "wf_ke_", 6))
    {
        p = HELPERS;
    }
    return p;
}

static int bucket(const Window* w, int n, int a, unsigned ip, const char* sym)
{
    int p = piece(sym);
    if (p < 0)
    {
        abort();
    }
    for (int i = 0; i < n; ++i)
    {
        if (a == w[i].arm && w[i].lo <= ip && ip < w[i].hi)
        {
            if (p != (w[i].part == BATCHES ? EXPAND : FUNC))
            {
                abort();
            }
            p = w[i].part;
        }
    }
    return p;
}

static void varied(const Window* w, int n)
{
    unsigned long long weighted[PARTS][2] = { { 0 } };
    unsigned observations[PARTS][2] = { { 0 } }, runs[2] = { 0 };
    unsigned period, ip, hits;
    char label[8], sym[1024];
    while (scanf("%u%7s%x%1023s%u", &period, label, &ip, sym, &hits) == 5)
    {
        const int a = arm(label);
        const int p = !strcmp(sym, "driver") ? DRIVER : !strcmp(sym, "match") ? MATCH : bucket(w, n, a, ip, sym);
        if (p == DRIVER)
        {
            runs[a] += 2;
        }
        observations[p][a] += hits;
        weighted[p][a] += (unsigned long long)period * hits;
        if (p < EMIT)
        {
            observations[EMIT][a] += hits;
            weighted[EMIT][a] += (unsigned long long)period * hits;
        }
    }
    if (!feof(stdin) || runs[0] != 192 || runs[1] != 192)
    {
        abort();
    }
    puts("part\tbase_samples\thead_samples\tbase_per_compile\thead_per_compile");
    for (int p = 0; p < PARTS; ++p)
    {
        printf("%s\t%u\t%u\t%.2f\t%.2f\n", names[p], observations[p][0], observations[p][1],
               (double)weighted[p][0] / runs[0], (double)weighted[p][1] / runs[1]);
    }
}

int main(int argc, char** argv)
{
    char key[128], label[8], sym[1024];
    Window w[32];
    FILE* const windows = source("windows", "tsv");
    int n = 0;
    while (n < 32 && fscanf(windows, "%127s%7s%x%x", key, label, &w[n].lo, &w[n].hi) == 4)
    {
        int p = 0;
        while (p < FUNC && strcmp(key, names[p]))
        {
            ++p;
        }
        if (p == FUNC || w[n].lo >= w[n].hi)
        {
            abort();
        }
        w[n].part = p;
        w[n].arm = arm(label);
        ++n;
    }
    if (!feof(windows))
    {
        abort();
    }
    fclose(windows);
    if (argc == 2 && !strcmp(argv[1], "--vary"))
    {
        varied(w, n);
        exit(0);
    }
    FILE* const events = source("events", "tsv");
    unsigned period, runs;
    puts("event\tpart\tbase_samples\thead_samples\tbase_per_compile\thead_per_compile");
    while (fscanf(events, "%127s%u%u", key, &period, &runs) == 3)
    {
        unsigned counts[PARTS][2] = { { 0 } };
        unsigned ip, hits;
        FILE* const samples = source(key, "tsv");
        while (fscanf(samples, "%7s%x%1023s%u%*s%*s", label, &ip, sym, &hits) == 4)
        {
            const int a = arm(label);
            counts[bucket(w, n, a, ip, sym)][a] += hits;
        }
        if (!feof(samples))
        {
            abort();
        }
        fclose(samples);
        FILE* const symbols = source(key, "syms");
        while (fscanf(symbols, "%7s%1023s%u", label, sym, &hits) == 3)
        {
            const int a = arm(label);
            counts[DRIVER][a] += hits;
            if (piece(sym) >= 0)
            {
                counts[EMIT][a] += hits;
            }
            if (!strcmp(sym, "wf_b2_soa_match"))
            {
                counts[MATCH][a] += hits;
            }
        }
        if (!feof(symbols))
        {
            abort();
        }
        fclose(symbols);
        for (int a = 0; a < 2; ++a)
        {
            unsigned total = 0;
            for (int p = 0; p < EMIT; ++p)
            {
                total += counts[p][a];
            }
            if (total != counts[EMIT][a] || total == 0)
            {
                abort();
            }
        }
        const double scale = (double)period / runs;
        for (int p = 0; p < PARTS; ++p)
        {
            printf("%s\t%s\t%u\t%u\t%.2f\t%.2f\n", key, names[p], counts[p][0], counts[p][1], counts[p][0] * scale, counts[p][1] * scale);
        }
    }
    const int result = !feof(events);
    fclose(events);
    return result;
}
