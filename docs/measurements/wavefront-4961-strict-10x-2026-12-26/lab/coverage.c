// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Denominators are opportunities in the measured run, never a cycle share.
#include "read.h"

enum Index {
    Headers, Hbytes, Mapped, Lex, PP, Tiles, Overlap, Packs, Elements, Body,
    Funcs, Biggest, Mops, Code, Object, Tokens, Names, Symbols, Relocs, Tile, Engine,
    Positions, Edges, Reductions, Assign, Binary, Lines, Queries, Effects, False, Closes,
    ClosedBytes, Specials, Raw, Empty, Distinct, RawEnd,
    FeedCalls = RawEnd, FeedNames, FeedTokens, FeedDirect, FeedEmpty, FeedBytes,
    RestTokens, Total, Last
};
enum { Bands = 6, Max = 64 };
static const char* const band[Bands] = { "0-63", "64-511", "512-4095", "4096-32767", "32768-262143", "262144+" };
static const char* const columns =
    "headers\theader_B\tmapped\tlex\tpp\ttiles\toverlap\tpacks\telements\tbody\tfunctions\tmax_body\tmops\ttext_B\telf_B\twith_replay\tnames\tsyms\trelocs\ttile_B\tengine_B\tpositions\tcontracted\treductions\tassign\tbinary\tif\tqueries\tquery_B\tfalse\tclosed\tclosed_B\tspecial\traw\tzero_len\tword_lines\tF_calls\tF_names\tF_events\tF_direct\tF_empty\tF_bytes\tF_rest\tunits";
typedef struct Hits Hits;
struct Hits
{
    uint64_t n[Last];
    uint64_t max_lines;
    uint64_t largest;
    uint64_t no_work[5];
};

static void add(Hits* h, uint64_t* r)
{
    for (int i = 0; i < Last; ++i)
    {
        if (i == Tile || i == Engine || i == Biggest)
        {
            h->n[i] = h->n[i] > r[i] ? h->n[i] : r[i];
        }
        else
        {
            h->n[i] += r[i];
        }
    }
    h->max_lines = h->max_lines > r[Distinct] ? h->max_lines : r[Distinct];
    h->largest = h->largest > r[PP] ? h->largest : r[PP];
    h->no_work[0] += r[Edges] == 0;
    h->no_work[1] += r[Binary] + r[Assign] == 0;
    h->no_work[2] += r[Queries] == 0;
    h->no_work[3] += r[Mops] == 0;
    h->no_work[4] += r[FeedTokens] == 0;
}

static double ratio(uint64_t a, uint64_t b)
{
    return b ? (double)a / (double)b : 0.;
}

static void write_data(FILE* dst, const char* mode, const char* label, Hits* info)
{
    uint64_t* r = info->n;
    if (r[Total])
    {
        fprintf(dst, "%s\t%s", mode, label);
        for (int i = 0; i < Last; ++i)
        {
            fprintf(dst, "\t%lu", r[i]);
        }
        fprintf(dst, "\t%lu\t%lu", info->largest, info->max_lines);
        for (int i = 0; i < 5; ++i)
        {
            fprintf(dst, "\t%lu", info->no_work[i]);
        }
        const double edge = ratio(r[Edges], r[Positions]);
        const double rules = ratio(r[Assign] + r[Binary], r[Reductions]);
        const double pred = ratio(r[Queries], r[Lines]);
        const double used = ratio(r[Closes], r[False]);
        const double f = ratio(r[FeedTokens], r[RestTokens] + r[FeedTokens]);
        const double full = ratio(r[FeedDirect], r[RestTokens] + r[FeedTokens]);
        const double table = ratio(64u * r[Distinct], r[Total]);
        fprintf(dst, "\t%.8g\t%.8g\t%.8g\t%.8g\t%.8g\t%.8g\t%.8g\n", edge, rules, pred, used, f, full, table);
        if (label[0] < '0' || label[0] > '9')
        {
            printf("%6s %-9s  D %.4f  L %.4f  G %.4f %.4f  E %6.0f B  F %.4f %.4f\n",
                   mode, label, edge, rules, pred, used, table, f, full);
        }
    }
}

static void gather(FILE* dst, const char* mode, bool fed)
{
    FILE* work = file_at("r", "data/%s.work", mode);
    FILE* paths = file_at("r", "data/%s.paths", mode);
    FILE* feed = fed ? file_at("r", "data/%s.feed", mode) : NULL;
    char a[8192], b[8192], c[8192];
    char* x[Max], *y[Max], *z[Max];
    Hits ranges[Bands] = {0};
    const bool native = !strcmp(mode, "batch");
    for (int p = native ? 0 : 2; p < (native ? Projects : 5); ++p)
    {
        Hits all = {0};
        for (int i = 0; i < units[p]; ++i)
        {
            uint64_t r[Last] = {0};
            insist(fields(work, a, x, Max) == Positions + 2, "work inventory");
            insist(fields(paths, b, y, Max) == RawEnd + 2, "combined coverage");
            insist(!strcmp(x[1], y[1]), "unit order");
            for (int k = 0; k < RawEnd; ++k)
            {
                r[k] = number(y[k + 2]);
                if (k < Positions && r[k] != number(x[k + 2]))
                {
                    fprintf(stderr, "%s %s key %d %lu vs %s\n", mode, y[1], k, r[k], x[k + 2]);
                    insist(k == Names || k == Lex || k == Headers || k == Hbytes || k == Mapped || k == Tokens, "work drift");
                }
            }
            if (feed)
            {
                insist(fields(feed, c, z, Max) == Positions + 8, "stream coverage");
                insist(!strcmp(x[1], z[1]), "stream order");
                for (int k = FeedCalls; k < RestTokens; ++k)
                {
                    r[k] = number(z[k - FeedCalls + Positions + 2]);
                }
                r[RestTokens] = number(z[Lex + 2]);
                insist(r[FeedDirect] <= r[FeedTokens] && r[FeedNames] <= r[FeedTokens], "stream fractions");
                insist(number(z[Object + 2]) == r[Object], "stream object size");
            }
            r[Total] = 1u;
            int k = 0;
            while (k < Bands - 1 && r[PP] >= (64u << (k * 3u)))
            {
                ++k;
            }
            add(&ranges[k], r);
            add(&all, r);
        }
        write_data(dst, mode, suite[p], &all);
    }
    for (int k = 0; k < Bands; ++k)
    {
        write_data(dst, mode, band[k], &ranges[k]);
    }
    insist(!fields(work, a, x, Max) && !fields(paths, b, y, Max) && (!feed || !fields(feed, c, z, Max)), "row count");
    fclose(paths);
    fclose(work);
    if (feed)
    {
        fclose(feed);
    }
}

int main(int argc, char** argv)
{
    const bool fed = argc == 1;
    insist(fed || (argc == 2 && !strcmp(argv[1], "initial")), "usage: coverage [initial]");
    FILE* dst = file_at("w", "tables/coverage.tsv");
    fprintf(dst, "mode\tproject_or_pp_range\t%s\tmax_pp\tmax_word_lines\tno_edge\tno_rule\tno_pred\tno_mops\tno_stream\tedge_rate\trule_rate\tpred_rate\tclose_rate\tfeed_rate\tfeed_direct_rate\tword_B_per_TU\n", columns);
    gather(dst, "batch", fed);
    gather(dst, "strict", fed);
    gather(dst, "cold", fed);
    insist(fclose(dst) == 0, "table");
    return 0;
}
