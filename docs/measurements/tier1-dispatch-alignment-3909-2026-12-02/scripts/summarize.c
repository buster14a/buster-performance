// Summarize cycles and instructions by equally weighted link layout.
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { max_layouts = 33, max_rounds = 20, lua_scripts = 5, metrics = 2, variants = 3 };
typedef struct Count
{
    double values[metrics];
    bool present;
} Count;

static Count samples[2][max_layouts][max_rounds][variants][lua_scripts];
static const char* const scripts[] = { "calls", "tables", "strings", "arithmetic", "closures" };

static int compare(const void* lhs, const void* rhs)
{
    const double a = *(const double*)lhs;
    const double b = *(const double*)rhs;
    return (a > b) - (a < b);
}

static double median(double* values, size_t count)
{
    qsort(values, count, sizeof(*values), compare);
    return (values[count / 2] + values[(count - 1) / 2]) / 2.0;
}

static void report(unsigned program, const unsigned rounds, int script, unsigned metric, unsigned compared)
{
    const unsigned layouts = program == 0 ? 32 : 33;
    double log_rate[max_layouts];
    double totals[variants] = { 0 };
    unsigned slower = 0;
    for (unsigned l = 0; l < layouts; l += 1)
    {
        double absolute[variants] = { 0 };
        const unsigned first = script >= 0 ? (unsigned)script : 0;
        const unsigned end = script >= 0 ? first + 1 : lua_scripts;
        for (unsigned variant = 0; variant < variants; variant += 1)
        {
            if (variant != 0 && variant != compared)
            {
                continue;
            }
            for (unsigned s = first; s < end; s += 1)
            {
                double series[max_rounds];
                for (unsigned r = 0; r < rounds; r += 1)
                {
                    series[r] = samples[program][l][r][variant][s].values[metric];
                }
                absolute[variant] += median(series, rounds);
            }
            totals[variant] += absolute[variant];
        }
        log_rate[l] = 100.0 * log(absolute[compared] / absolute[0]);
        slower += log_rate[l] > 0;
    }

    double mean = 0;
    for (unsigned l = 0; l < layouts; l += 1)
    {
        mean += log_rate[l];
    }
    mean /= layouts;
    double squared = 0;
    for (unsigned l = 0; l < layouts; l += 1)
    {
        double difference = log_rate[l] - mean;
        squared += difference * difference;
    }
    double critical = layouts == 32 ? 2.03951 : 2.03693;
    double margin = critical * sqrt(squared / (layouts - 1) / layouts);
    const char* name = program == 0 ? "speedtest1" : script < 0 ? "Lua total" : scripts[script];
    printf("%-13s %-12s %-7s %10.3f %10.3f %+.3f%% [%+.3f, %+.3f] %u/%u\n",
           name, metric == 0 ? "cycles" : "instructions", compared == 1 ? "aligned" : "entry",
           totals[0] / layouts / 1000000.0, totals[compared] / layouts / 1000000.0,
           mean, mean - margin, mean + margin, slower, layouts);
}

int main(void)
{
    char line[256];
    char program_text[8];
    char variant_text[16];
    char script_text[16];
    unsigned layout;
    unsigned round;
    double cycles;
    double instructions;
    unsigned rounds[2] = { 0 };
    bool valid = fgets(line, sizeof(line), stdin) != NULL;
    while (valid && fgets(line, sizeof(line), stdin) != NULL)
    {
        valid = sscanf(line, "%7s %u %u %15s %15s %lf %lf", program_text, &layout, &round, variant_text, script_text,
                       &cycles, &instructions) == 7;
        if (!valid)
        {
            break;
        }
        unsigned program = strcmp(program_text, "st") == 0 ? 0 : strcmp(program_text, "lua") == 0 ? 1 : 2;
        unsigned variant = strcmp(variant_text, "base") == 0 ? 0 : strcmp(variant_text, "aligned") == 0 ? 1 :
                           strcmp(variant_text, "entry") == 0 ? 2 : variants;
        unsigned script = program == 0 ? (strcmp(script_text, "st") == 0 ? 0 : lua_scripts) : lua_scripts;
        for (unsigned s = 0; program == 1 && s < lua_scripts; s += 1)
        {
            script = strcmp(script_text, scripts[s]) == 0 ? s : script;
        }
        valid = valid && program < 2 && layout < (program == 0 ? 32u : 33u) && round != 0 && round <= max_rounds &&
                variant < (program == 0 ? variants : variants - 1) && script < lua_scripts && cycles > 0 && instructions > 0;
        if (valid)
        {
            Count* sample = &samples[program][layout][round - 1][variant][script];
            valid = !sample->present;
            *sample = (Count){ .values = { cycles, instructions }, .present = true };
            rounds[program] = rounds[program] < round ? round : rounds[program];
        }
    }

    valid = valid && !ferror(stdin) && (rounds[0] != 0 || rounds[1] != 0);
    for (unsigned p = 0; p < 2; p += 1)
    {
        for (unsigned l = 0; l < (p == 0 ? 32u : 33u); l += 1)
        {
            for (unsigned r = 0; r < rounds[p]; r += 1)
            {
                for (unsigned v = 0; v < (p == 0 ? variants : variants - 1); v += 1)
                {
                    for (unsigned s = 0; s < (p == 0 ? 1u : lua_scripts); s += 1)
                    {
                        valid &= samples[p][l][r][v][s].present;
                    }
                }
            }
        }
    }
    if (valid)
    {
        puts("Program       Metric       Variant    Base(M) Variant(M) Delta 95% interval Higher/layouts");
        for (unsigned metric = 0; metric < metrics; metric += 1)
        {
            if (rounds[0] != 0)
            {
                report(0, rounds[0], 0, metric, 1);
                report(0, rounds[0], 0, metric, 2);
            }
            if (rounds[1] != 0)
            {
                report(1, rounds[1], -1, metric, 1);
                for (int script = 0; script < lua_scripts; script += 1)
                {
                    report(1, rounds[1], script, metric, 1);
                }
            }
        }
    }
    else
    {
        fputs("Input is empty, invalid or missing a layout, variant, script or round.\n", stderr);
    }
    return valid ? EXIT_SUCCESS : EXIT_FAILURE;
}
