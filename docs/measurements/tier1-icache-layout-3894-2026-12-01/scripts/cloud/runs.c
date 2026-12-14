// runs.c: rounds.sh's runs.txt ("st PAD ROUND NAME status=RC event=count ...") on standard input. For each variant and
// event: the mean over paddings of each padding's median run; against REFERENCE (argv[1], default the first variant):
// 100 ln(variant / reference) per padding, its mean, 95% t interval, and at how many paddings it is higher.
//   cc -O2 -o runs runs.c -lm && ./runs [REFERENCE] < runs.txt
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_V 16
#define MAX_P 64
#define MAX_E 12
#define MAX_R 64

static char variants[MAX_V][64];
static int variant_count;
static long pads[MAX_P];
static int pad_count;
static char events[MAX_E][96];
static int event_count;
static double values[MAX_V][MAX_P][MAX_E][MAX_R];
static int counts[MAX_V][MAX_P][MAX_E];
static int failed;

static int index_of(char (*names)[64], int* n, const char* s, int max)
{
    for (int i = 0; i < *n; i++) if (strcmp(names[i], s) == 0) return i;
    if (*n == max) return -1;
    snprintf(names[*n], 64, "%s", s);
    return (*n)++;
}

static int event_index(const char* s)
{
    for (int i = 0; i < event_count; i++) if (strcmp(events[i], s) == 0) return i;
    if (event_count == MAX_E) return -1;
    snprintf(events[event_count], 96, "%s", s);
    return event_count++;
}

static int pad_index(long p)
{
    for (int i = 0; i < pad_count; i++) if (pads[i] == p) return i;
    if (pad_count == MAX_P) return -1;
    pads[pad_count] = p;
    return pad_count++;
}

static int compare(const void* a, const void* b)
{
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}

static double median(const double* v, int n)
{
    double s[MAX_R];
    memcpy(s, v, sizeof(double) * (size_t)n);
    qsort(s, (size_t)n, sizeof(double), compare);
    return n % 2 ? s[n / 2] : (s[n / 2 - 1] + s[n / 2]) / 2;
}

static double t975(int df)
{
    static const double t[] = { 0, 12.706, 4.303, 3.182, 2.776, 2.571, 2.447, 2.365, 2.306, 2.262, 2.228, 2.201, 2.179, 2.160, 2.145, 2.131, 2.120, 2.110, 2.101, 2.093, 2.086, 2.080, 2.074, 2.069, 2.064, 2.060, 2.056, 2.052, 2.048, 2.045, 2.042, 2.040 };
    return df < 32 ? t[df] : 1.96 + 2.4 / df;
}

int main(int argc, char** argv)
{
    char line[4096];
    while (fgets(line, sizeof line, stdin))
    {
        char prog[16], name[64];
        long pad;
        int round, n = 0;
        if (sscanf(line, "%15s %ld %d %63s%n", prog, &pad, &round, name, &n) != 4) continue;
        char* p = line + n;
        if (strstr(p, "status=0 ") == NULL) { failed++; continue; }
        int v = index_of(variants, &variant_count, name, MAX_V), pi = pad_index(pad);
        if (v < 0 || pi < 0) continue;
        char* tok = strtok(p, " \n");
        while (tok)
        {
            char* eq = strchr(tok, '=');
            if (eq && strncmp(tok, "status", 6) != 0)
            {
                *eq = 0;
                char* end;
                double x = strtod(eq + 1, &end);
                int e = event_index(tok);
                if (e >= 0 && end != eq + 1 && counts[v][pi][e] < MAX_R) values[v][pi][e][counts[v][pi][e]++] = x;
            }
            tok = strtok(NULL, " \n");
        }
    }
    int ref = 0;
    for (int v = 0; argc > 1 && v < variant_count; v++) if (strcmp(variants[v], argv[1]) == 0) ref = v;
    printf("failed runs: %d; paddings: %d; reference: %s\n", failed, pad_count, variants[ref]);
    // With a second argument EVENT: each padding's medians, the reference's absolute and the others' 100 ln(v/ref).
    for (int e = 0; argc > 2 && e < event_count; e++)
    {
        if (strcmp(events[e], argv[2]) != 0) continue;
        printf("%8s %14s", "padding", variants[ref]);
        for (int v = 0; v < variant_count; v++) if (v != ref) printf(" %10s", variants[v]);
        printf("\n");
        for (int pi = 0; pi < pad_count; pi++)
        {
            double r = median(values[ref][pi][e], counts[ref][pi][e]);
            printf("%8ld %14.0f", pads[pi], r);
            for (int v = 0; v < variant_count; v++) if (v != ref) printf(" %+10.3f", 100 * log(median(values[v][pi][e], counts[v][pi][e]) / r));
            printf("\n");
        }
        return 0;
    }
    for (int e = 0; e < event_count; e++)
    {
        printf("\n%s\n  %-14s %16s %10s %18s %8s %6s\n", events[e], "variant", "mean of medians", "runs", "100 ln(v/ref)", "95% +-", "higher");
        for (int v = 0; v < variant_count; v++)
        {
            double sum = 0, d[MAX_P];
            int np = 0, higher = 0, runs = 0;
            for (int pi = 0; pi < pad_count; pi++)
            {
                if (counts[v][pi][e] == 0 || counts[ref][pi][e] == 0) continue;
                double m = median(values[v][pi][e], counts[v][pi][e]), r = median(values[ref][pi][e], counts[ref][pi][e]);
                sum += m;
                runs += counts[v][pi][e];
                d[np] = 100 * log(m / r);
                higher += m > r;
                np++;
            }
            double mean = 0, var = 0;
            for (int i = 0; i < np; i++) mean += d[i] / np;
            for (int i = 0; i < np; i++) var += (d[i] - mean) * (d[i] - mean) / (np > 1 ? np - 1 : 1);
            double half = np > 1 ? t975(np - 1) * sqrt(var / np) : 0;
            printf("  %-14s %16.0f %10d %+18.3f %8.3f %3d/%d\n", variants[v], np ? sum / np : 0, runs, mean, half, higher, np);
        }
    }
    return 0;
}
