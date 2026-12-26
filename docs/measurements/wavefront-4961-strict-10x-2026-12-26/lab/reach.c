// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Measure semantic reach including fallback, across size classes and projects.
#define main coverage_main
#include "coverage.c"
#undef main

enum Candidate { Ledger, Packet, Stripe, One, Deferred, Plane, Frames, Descent, Quotient, Catalog, Pending, Count };
static const char* const stem[Count] = { "rate", "seal", "column", "single", "bill", "dispatch", "tally", "stairs", "spelling", "directory", "pending" };
static const char* const names[Count] = {
    "streaks\tdefines\ttries\trows\twide\trows_per_try\trows_per_define\twide_per_row\trows_per_pp",
    "ready\tgroups\tclosed\tready_per_mop\tready_per_padded\tclosed_per_group\tready_per_pp",
    "probes\tnonempty\tmatched\taccepted\tapplied\tseats\tlong_run\tmember\toutput\trows_per_commit\twide_per_row\tmop_share\tbody_share",
    "probes\tnonempty\tmatched\taccepted\tapplied\tseats\tlong_run\tmember\toutput\trows_per_commit\twide_per_row\tmop_share\tbody_share",
    "writes\tpacked\tlazy\tinteger\tinflated\tinflated_lazy\tpacked_fraction\texpanded_fraction\tomitted_48B\tomitted_B_per_pp",
    "groups\tqueries\tdirect\toperators\tno_row\tchanged\tdirect_fraction\tqueries_per_pp\trow_B\trow_B_per_direct",
    "expressions\tinfix\tprefix\tshort\tpopped\texports\tvisible\texported\tmax_vsp\texports_per_expression\tpops_per_expression\texported_per_infix\texported_per_visible",
    "active\tcalls\troots\tprefix\tshort\tlevels\texports\tvolatile\tmax_depth\tcalls_per_root\tavg_depth\tvolatile_per_export\test_max_recursive_B",
    "epochs\tshort\trounded\teligible\tmatched\tfull\tnonident\tinstalls\tconflicts\thit_rate\twhole_rate\tfill_B_per_short\tconflicts_per_install",
    "considered\tpossible\toccupied\taccepted\tnarrow\tmiss_probes\tlookup_hits\tobserved\ttested\tissued_ratio\tuntouched_ratio\tprobes_per_issue\tkey_B_per_pp",
    "considered\tpossible\toccupied\taccepted\tnarrow\tmiss_probes\tlookup_hits\tobserved\ttested\tissued_ratio\tuntouched_ratio\tprobes_per_issue\tkey_B_per_pp"
};
static const int tail[Count] = {5, 3, 9, 9, 6, 6, 9, 9, 9, 9, 9};
enum { NR, NUnused, NPP, NBody, NMop, K, Limit = K + 9 };
typedef struct Mix Mix;
struct Mix
{
    uint64_t n[Limit];
};

static void print_mix(FILE* dst, const char* mode, const char* label, int option, Mix m)
{
    const uint64_t* r = m.n;
    if (r[NR])
    {
        const uint64_t* v = r + K;
        double a, b, c, d;
        if (option == Ledger)
        {
            a = ratio(v[3], v[2]);
            b = ratio(v[3], v[1]);
            c = ratio(v[4], v[3]);
            d = ratio(v[3], r[NPP]);
        }
        else if (option == Catalog || option == Pending)
        {
            a = ratio(v[3], v[0]);
            b = ratio(v[3] - v[7], v[3]);
            c = ratio(v[5], v[3]);
            d = ratio(16u * v[4] + 32u * (v[3] - v[4]), r[NPP]);
        }
        else if (option == Packet)
        {
            a = ratio(v[0], r[NMop]);
            b = ratio(v[0], 16 * v[1]);
            c = ratio(v[2], v[1]);
            d = ratio(v[0], r[NPP]);
        }
        else if (option == Deferred)
        {
            a = ratio(v[1], v[0]);
            b = ratio(v[4], v[1]);
            c = 48.0 * (v[1] - v[4]);
            d = ratio(48u * (v[1] - v[4]), r[NPP]);
        }
        else if (option == Descent)
        {
            a = ratio(v[1], v[2]);
            b = ratio(v[5], v[1]);
            c = ratio(v[7], v[6]);
            d = 192.0 * v[8];
        }
        else if (option == Frames)
        {
            a = ratio(v[5], v[0]);
            b = ratio(v[4], v[0]);
            c = ratio(v[7], v[1]);
            d = ratio(v[7], v[6]);
        }
        else if (option == Quotient)
        {
            a = ratio(v[4], v[1]);
            b = ratio(8u * v[5], v[2]);
            c = ratio(8192u * v[0], v[1]);
            d = ratio(v[8], v[7]);
        }
        else if (option == Plane)
        {
            a = ratio(v[2], v[1]);
            b = ratio(v[1], r[NPP]);
            c = 256.0 * v[0];
            d = ratio(256u * v[0], v[2]);
        }
        else
        {
            a = ratio(v[4], v[3]);
            b = ratio(v[6], v[4]);
            c = ratio(v[8], r[NMop]);
            d = ratio(v[5], r[NBody]);
        }
        fprintf(dst, "%s\t%s", mode, label);
        for (int j = 0; j < K + tail[option]; ++j)
        {
            fprintf(dst, "\t%lu", r[j]);
        }
        fprintf(dst, "\t%.9g\t%.9g\t%.9g\t%.9g\n", a, b, c, d);
        if (label[0] < '0' || label[0] > '9')
        {
            printf("%-6s %-6s %-9s %.4f %.4f %.4f %.4f\n", stem[option], mode, label, a, b, c, d);
        }
    }
}

static void accumulate(FILE* dst, int option, const char* mode)
{
    FILE* work = file_at("r", "data/%s.work", mode);
    FILE* extra = file_at("r", "data/%s.%s", mode, stem[option]);
    char a[8192], b[8192];
    char* x[Max], *y[Max];
    Mix ranges[Bands] = {0};
    const bool native = !strcmp(mode, "batch");
    for (int p = native ? 0 : 2; p < (native ? Projects : 5); ++p)
    {
        Mix all = {0};
        for (int i = 0; i < units[p]; ++i)
        {
            insist(fields(work, a, x, Max) == Positions + 2, "work inventory");
            insist(fields(extra, b, y, Max) == Positions + 2 + tail[option], "reach inventory");
            insist(!strcmp(x[1], y[1]), "unit order");
            for (int j = 0; j < Positions; ++j)
            {
                if (j != Engine && number(x[j + 2]) != number(y[j + 2]))
                {
                    fprintf(stderr, "%s %s key %d %s vs %s\n", mode, y[1], j, y[j + 2], x[j + 2]);
                    insist(j == Names || j == Tokens || j == Engine, "work drift");
                }
            }
            uint64_t r[Limit] = {1, 0, number(x[PP + 2]), number(x[Body + 2]), number(x[Mops + 2])};
            for (int j = 0; j < tail[option]; ++j)
            {
                r[K + j] = number(y[Positions + 2 + j]);
            }
            const uint64_t* v = r + K;
            if (option == Ledger)
            {
                r[NUnused] = v[3] == 0;
                insist(v[3] <= v[1] && v[4] <= v[3], "definition accounting");
            }
            else if (option == Catalog || option == Pending)
            {
                r[NUnused] = v[3] == 0;
                insist(v[0] >= v[1] && v[1] >= v[2] + v[3] && v[3] >= v[4] && v[3] >= v[7] &&
                       v[5] >= v[8] && v[8] >= v[6] && v[6] >= v[7], "name directory accounting");
            }
            else if (option == Packet)
            {
                r[NUnused] = v[0] == 0;
                insist(v[2] <= v[1] && 16u * v[2] <= v[0] && v[0] <= r[NMop], "packet accounting");
            }
            else if (option == Deferred)
            {
                r[NUnused] = v[1] == 0;
                insist(v[1] <= v[0] && v[1] >= v[2] + v[3] && v[4] <= v[1] && v[5] <= v[4], "lazy accounting");
            }
            else if (option == Descent)
            {
                r[NUnused] = v[1] == v[2];
                insist(v[0] == 0 && v[1] >= v[2] + v[3] + v[4] && v[5] >= v[1] && v[6] >= v[7], "descent accounting");
            }
            else if (option == Frames)
            {
                r[NUnused] = v[1] == 0;
                insist(v[1] + v[2] + v[3] == v[4] && v[5] <= v[6] && v[7] <= v[6] && v[8] <= 63, "frame accounting");
            }
            else if (option == Quotient)
            {
                r[NUnused] = v[4] == 0;
                insist(v[1] >= v[2] && v[2] >= v[3] && v[3] >= v[4] &&
                       v[4] >= 8u * v[5] && v[4] >= v[6] &&
                       v[7] <= v[3] - v[4] && v[8] <= v[7], "short identifier accounting");
            }
            else if (option == Plane)
            {
                r[NUnused] = v[2] == 0;
                insist(v[1] == v[2] + v[4] + v[5] && v[3] <= v[1], "action accounting");
            }
            else
            {
                r[NUnused] = v[4] == 0;
                insist(v[3] <= v[1] && v[4] <= v[2] && v[6] <= v[4] && v[5] <= r[NBody], "assignment accounting");
            }
            int threshold = 0;
            while (threshold < Bands - 1 && r[NPP] >= (64u << (threshold * 3u)))
            {
                ++threshold;
            }
            for (int j = 0; j < Limit; ++j)
            {
                if ((option == Frames || option == Descent) && j == K + 8)
                {
                    if (r[j] > all.n[j])
                    {
                        all.n[j] = r[j];
                    }
                    if (r[j] > ranges[threshold].n[j])
                    {
                        ranges[threshold].n[j] = r[j];
                    }
                }
                else
                {
                    all.n[j] += r[j];
                    ranges[threshold].n[j] += r[j];
                }
            }
        }
        print_mix(dst, mode, suite[p], option, all);
    }
    for (int k = 0; k < Bands; ++k)
    {
        print_mix(dst, mode, band[k], option, ranges[k]);
    }
    insist(!fields(work, a, x, Max) && !fields(extra, b, y, Max), "row count");
    fclose(extra);
    fclose(work);
}

int main(int argc, char** argv)
{
    int started = 0;
    for (int i = 0; i < Count; ++i)
    {
        if ((argc == 1 && i != One) || (argc == 2 && !strcmp(argv[1], stem[i])))
        {
            FILE* dst = file_at("w", "tables/%s.tsv", stem[i]);
            fprintf(dst, "mode\tproject_or_pp_range\tunits\tunused\tpp\tbody\tmops\t%s\n", names[i]);
            accumulate(dst, i, "batch");
            accumulate(dst, i, "strict");
            accumulate(dst, i, "cold");
            insist(fclose(dst) == 0, "table");
            ++started;
        }
    }
    insist(started > 0, "usage: reach [rate|seal|column|single|bill|dispatch|tally|stairs|spelling|directory|pending]");
    return 0;
}
