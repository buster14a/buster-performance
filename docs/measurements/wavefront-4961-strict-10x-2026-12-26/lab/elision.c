// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// What if a change could erase whole classes of host instructions?
// Accounting exercise only. Executable compilers do none of this.
#define main operand_census
#include "traffic.c"
#undef main

enum Erase { Stack, Transit, Memory, Control, Both, AllMoves, Alu, Cases };
static const char* const names[] = { "stack", "moves", "memory", "control", "memory_branch", "all_three", "scalar" };

static double charge(const char* m, const char* p)
{
    FILE* f = file_at("r", "tables/residual.tsv");
    char line[8192];
    char* v[30];
    double k = -1.;
    while (fields(f, line, v, 30))
    {
        if (!strcmp(v[0], m) && !strcmp(v[1], p) && !strcmp(v[2], "least_full"))
        {
            k = strtod(v[4], NULL) * 1e6;
        }
    }
    fclose(f);
    insist(k > 0., "kernel control");
    return k;
}

static void evaluate(FILE* out, const char* m, int p, double bytes, double tokens)
{
    const unsigned sites = read_counts("tr", m, p);
    FILE* f = file_at("r", "dyna/%s-0.map", !strcmp(m, "strict") ? "strict" : "base");
    uint64_t keep[Cases] = { 0 };
    uint64_t total = 0;
    uint64_t branch = 0;
    char line[8192];
    char* v[15];
    int n = 0;
    while ((n = fields(f, line, v, 15)))
    {
        insist(n == 14, "code map");
        const unsigned block = (unsigned)number(v[3]);
        insist(block < sites, "site");
        const uint64_t count = hits[block];
        if (count)
        {
            const char* ins = v[12];
            const bool stack = number(v[7]) || number(v[10]);
            const bool memory = stack || number(v[6]) || number(v[8]) || number(v[9]) || number(v[11]);
            const bool control = number(v[5]);
            const bool moves = strstr(ins, "mov") != NULL || !strcmp(ins, "lea") || !strcmp(ins, "push") ||
                               !strcmp(ins, "pop") || !strcmp(ins, "xchg");
            const bool vector = *ins == 'v' || *ins == 'k';
            const bool compare = !strcmp(ins, "cmp") || !strcmp(ins, "test");
            const bool remove[Cases] = { stack, moves, memory, control, memory || control,
                memory || control || moves, memory || control || moves || vector || compare };
            total += count;
            branch += count * control;
            for (int i = 0; i < Cases; ++i)
            {
                keep[i] += count * !remove[i];
            }
        }
    }
    fclose(f);
    const double cy = metric(m, p, "cy_all");
    const double ins = metric(m, p, "ins_u");
    const double op = metric(m, p, "ret_ops_u");
    const double br = metric(m, p, "br_u");
    const double miss = metric(m, p, "misp_u");
    const double k = charge(m, suite[p]);
    insist(fabs((double)total / ins - 1.) < .02 && fabs((double)branch / br - 1.) < .02, "mapping closure");
    for (int i = 0; i < Cases; ++i)
    {
        // Price exactly the mapped instructions. An uninstrumented residual
        // is deliberately free, as are all mispredictions in the peak case.
        const double left = keep[i];
        const double ops = left * (op / ins);
        const double peak = k + ops / 8.;
        const double simple = k + left / 8.;
        const double serial = k + left * .185;
        const double misses = i >= Control ? 0. : miss * .25;
        fprintf(out, "%s\t%s\t%s\t%lu\t%lu\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f"
                     "\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\n",
                m, suite[p], names[i], total, keep[i], left / total, left / bytes, left / tokens,
                op / ins, ops / tokens, k / tokens, peak / bytes, peak / tokens, cy / peak,
                cy / simple, cy / (ops / 8.), cy / serial, cy / (serial + 25.6 * misses),
                cy / (serial + 35. * misses), 10. * peak / cy);
    }
}

int main(void)
{
    FILE* out = file_at("w", "tables/elision.tsv");
    fputs("mode\tproject\terase\tmapped\tkeep\tretained\tins_B\tins_pp\tops_per_ins\tops_pp\tK_pp"
          "\tpeak_c_B\tpeak_c_pp\tpeak_x\tone_op_x\tzero_kernel_x\tat185_x\tm25_x\tm35_x\tpeak_to_goal\n", out);
    FILE* work = file_at("r", "tables/work.tsv");
    char line[8192];
    char* v[40];
    int n = 0;
    int rows = 0;
    while ((n = fields(work, line, v, 40)))
    {
        if (strcmp(v[0], "mode"))
        {
            insist(n == 30, "work columns");
            evaluate(out, v[0], project(v[1]), number(v[4]), number(v[9]));
            ++rows;
        }
    }
    fclose(work);
    insist(rows == 14 && !fclose(out), "write elision");
    return 0;
}
