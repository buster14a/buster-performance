// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Count and price syscall brackets in the instrumented build. No page
// faults on userspace accesses, libc, launcher or exit_mm inside them.
#define main budget_main
#include "budget.c"
#undef main

enum { InOpen, OutOpen, CloseFd, Reads, Writes, Stats, Dir, MapAnon, MapFile, Unmap,
       Populate, Hint, SizeFd, Range, Other, Kinds, Total = Kinds, Records };
static const char* const category[] = { "input_open", "output_open", "close", "read", "write", "stat", "dir", "anon_mmap",
                                       "file_mmap", "munmap", "populate", "madvise", "truncate", "process_madvise", "other", "all" };
enum { Calls, Failed, Vol, Ticks, Adjusted, Fields };
enum { Width = Kinds * 4 + 4, MaxRounds = 64 };

static void costs(FILE* table, FILE* sums, int m, bool fresh, bool sealed)
{
    FILE* logs = sealed ? file_at("r", "data/sealed.sys.raw") : file_at("r", "data/sys.%s%s.raw", fresh ? "new." : "", mode[m]);
    FILE* meta = sealed ? file_at("r", "data/sealed.sys") : file_at("r", "data/sys.%s%s", fresh ? "new." : "", mode[m]);
    int n = 0;
    char a[8192], b[8192];
    char* v[Width + 3];
    char* names[16];
    const char* dest = sealed ? "reset_dirs" : fresh ? "absent" : "overwrite";
    int count = 0;
    while ((n = fields(meta, a, names, 16)))
    {
        if (!strcmp(names[0], "files"))
        {
            const int p = project(names[2]);
            insist(number(names[6]) == rows[m][p].w[Bytes] && (p == 7 || !strcmp(names[7], rows[m][p].sha)), "object mismatch");
        }
        else if (!strcmp(names[0], "clock"))
        {
            const int p = project(names[2]);
            Row* row = &rows[m][p];
            const unsigned processes = (unsigned)number(names[4]);
            const int reps = (int)number(names[3]);
            insist(n == 7 && !strcmp(mode[m], names[1]) && reps >= 3 && reps <= MaxRounds, "syscall series");
            insist(processes == (unsigned)(m == Cold ? units[p] : 1), "number of processes");
            const double hz = (double)number(names[6]) / number(names[5]);
            insist(hz > 1. && hz < 8., "TSC frequency");
            const double ratio = row->group[Cost].mid[0] / row->group[Time].mid[0];
            const double ns = row->group[Time].mid[0];
            double x[Records][Fields][MaxRounds] = { 0 };
            double maps[MaxRounds] = { 0 }, mapped[MaxRounds] = { 0 }, over[MaxRounds] = { 0 };
            for (int r = -1; r < reps; ++r)
            {
                for (unsigned j = 0u; j < processes; ++j)
                {
                    insist(fields(logs, b, v, Width + 3) == Width + 1 && !strcmp(v[0], "io"), "raw syscall log");
                    if (r >= 0)
                    {
                        const double fixed = (double)number(v[Width - 1]);
                        over[r] += fixed / processes;
                        maps[r] += number(v[Width - 3]);
                        mapped[r] += number(v[Width - 2]);
                        for (int i = 0; i < Kinds; ++i)
                        {
                            const double attempts = (double)number(v[4*i + 1]);
                            for (int k = 0; k < Fields; ++k)
                            {
                                const double add = k == Adjusted
                                    ? fmax(0., number(v[4*i + 4]) - fixed * attempts)
                                    : (double)number(v[4*i + k + 1]);
                                x[i][k][r] += add;
                                x[Total][k][r] += add;
                            }
                        }
                    }
                }
                if (r >= 0 && mapped[r] + x[Writes][Vol][r] != row->w[Bytes])
                {
                    fprintf(stderr, "%s %s %s write %.0f + mmap %.0f vs %lu\n", mode[m], suite[p], dest,
                            x[Writes][Vol][r], mapped[r], row->w[Bytes]);
                }
            }
            double mean[Records][Fields];
            for (int i = 0; i < Records; ++i)
            {
                for (int k = 0; k < Fields; ++k)
                {
                    mean[i][k] = quantile(x[i][k], reps, .5);
                }
                const double calls = mean[i][Calls];
                const double data = mean[i][Vol];
                const double ticks = mean[i][Ticks];
                const double time = mean[i][Adjusted] / hz;
                const double cycles = time * ratio;
                fprintf(table, "%s\t%s\t%s\t%s\t%d\t%.0f\t%.0f\t%.0f\t%.2f\t%.2f\t%.2f\t%.2f\t%.5f\t%.5f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\n",
                        dest, mode[m], suite[p], category[i], reps, calls, mean[i][Failed], data, ticks / hz, time,
                        quantile(x[i][Adjusted], reps, .1) / hz, quantile(x[i][Adjusted], reps, .9) / hz,
                        calls > 0 ? time / calls : 0., time / ns, cycles / row->source, cycles / row->w[Lex],
                        cycles / row->w[Pp], data / row->source, data / row->w[Pp], calls / units[p]);
            }
            const double write_ns = mean[Writes][Adjusted] / hz;
            const double read_ns = mean[Reads][Adjusted] / hz;
            const double total_ns = mean[Total][Adjusted] / hz;
            const double added = quantile(mapped, reps, .5);
            fprintf(sums, "%s\t%s\t%s\t%.7f\t%.2f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\n",
                    dest, mode[m], suite[p], hz, quantile(over, reps, .5), mean[Total][Calls], mean[Total][Failed],
                    mean[Reads][Vol], mean[Writes][Vol], quantile(maps, reps, .5), added, mean[InOpen][Calls],
                    mean[OutOpen][Calls], read_ns / 1e6, write_ns / 1e6, total_ns / 1e6, total_ns / ns,
                    read_ns > 0 ? mean[Reads][Vol] / read_ns : 0., write_ns > 0 ? mean[Writes][Vol] / write_ns : 0.,
                    (added + mean[Writes][Vol]) / row->w[Bytes]);
            ++count;
        }
    }
    insist(count == (m == Native ? 8 : 3) && fields(logs, b, v, Width + 3) == 0, "syscall counts");
    fclose(logs);
    fclose(meta);
}

int main(int argc, char** argv)
{
    FILE* a = file_at("w", "tables/syscalls.tsv");
    FILE* b = file_at("w", "tables/syscost.tsv");
    fprintf(a, "dest\tmode\tproject\top\treps\tcalls\tfailed\tB\tgross_ns\tadjusted_ns\tp10_ns\tp90_ns\tns_call\tbaseline_share\tc_B\tc_lex\tc_pp\tB_B\tB_pp\tcalls_TU\n");
    fprintf(b, "dest\tmode\tproject\tTSC_GHz\toverhead_ticks\tcalls\tfailed\tread_B\twrite_B\tmaps\tmap_B\topens_in\topens_out\tread_ms\twrite_ms\tsys_ms\tbaseline_share\tread_GBs\twrite_GBs\toutput_check\n");
    for (int m = 0; m < Modes; ++m)
    {
        inventory(m);
        samples(m);
        costs(a, b, m, false, false);
        costs(a, b, m, true, false);
    }
    if (argc == 2 && !strcmp(argv[1], "sealed"))
    {
        costs(a, b, Strict, false, true);
    }
    else
    {
        insist(argc == 1, "iosummary [sealed]");
    }
    insist(!fclose(a) && !fclose(b), "syscall tables");
    return 0;
}
