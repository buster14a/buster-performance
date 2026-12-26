// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Repeat the operand census with the precisely matched instruction maps.
// These are counts. Independent timing and the CPU counters decide speed.
#define main traffic_main
#include "traffic.c"
#undef main

enum { Modes = 3, MaxRows = 14 };
static const char* const names[] = { "batch", "strict", "cold" };
typedef struct Program Program;
struct Program
{
    const char* mode;
    int p;
    uint64_t input;
    uint64_t pp;
    uint64_t ops;
    uint64_t br;
    uint64_t read;
    uint64_t write;
    uint64_t span;
    uint64_t code;
    uint64_t top;
    uint64_t observations[Sites];
    uint64_t line[CodeLines];
    Count stat;
};
static Program programs[MaxRows];
static int nn;

static void read_base(void)
{
    FILE* f = file_at("r", "tables/traffic.tsv");
    char line[8192], *v[24];
    while (fields(f, line, v, 24))
    {
        if (!strcmp(v[0], "mode"))
        {
            continue;
        }
        int k = 0;
        while (k < Modes && strcmp(v[0], names[k]))
        {
            ++k;
        }
        insist(k < Modes && nn < MaxRows, "input row");
        Program* r = &programs[nn++];
        r->mode = names[k];
        r->p = project(v[1]);
        r->ops = number(v[2]);
        r->br = number(v[3]);
        r->read = number(v[4]);
        r->write = number(v[5]);
        r->code = number(v[10]);
        r->span = number(v[11]);
        r->top = number(v[17]);
        r->input = number(v[20]);
        r->pp = number(v[21]);
    }
    insist(nn == MaxRows && !fclose(f), "base count");
}

static void check_images(const char* variant)
{
    FILE* f = file_at("r", "data/trc.%s.hash", variant);
    char line[8192], *v[9];
    char expected[Projects][65] = {{0}};
    unsigned base[Projects] = {0};
    unsigned candidate[Projects] = {0};
    int fields_read;
    while ((fields_read = fields(f, line, v, 9)))
    {
        if (fields_read == 1 && !strncmp(v[0], "inputs of ", 10))
        {
            continue;
        }
        insist(fields_read == 8, "preflight row width");
        const int p = project(v[2]);
        insist(!strcmp(v[0], "files") && number(v[4]) == (unsigned)units[p] && strlen(v[7]) == 64, variant);
        if (!strcmp(v[3], "buster-wf-cc"))
        {
            ++base[p];
            if (expected[p][0])
            {
                insist(!strcmp(expected[p], v[7]), "process dependence");
            }
            strcpy(expected[p], v[7]);
        }
        else
        {
            ++candidate[p];
            insist(!strncmp(v[3], "dy", 2) && !strcmp(expected[p], v[7]), "changed compilation");
        }
    }
    for (int p = 0; p < Projects; ++p)
    {
        insist(base[p] == (units[p] == 1 ? 1u : 3u) && candidate[p] == base[p], "trace coverage");
    }
    fclose(f);
}

static bool selected(const Program* r, bool independent)
{
    return (strcmp(r->mode, "strict") == 0) == independent;
}

static void map_group(const char* design, bool independent)
{
    char prefix[128];
    const int z = snprintf(prefix, sizeof(prefix), "trc.%s", design);
    insist(z > 0 && z < (int)sizeof(prefix), "experiment identifier");
    unsigned sites = 0;
    for (int i = 0; i < nn; ++i)
    {
        Program* r = &programs[i];
        if (selected(r, independent))
        {
            const unsigned n = read_counts(prefix, r->mode, r->p);
            insist(!sites || sites == n, "map size");
            sites = n;
            memcpy(r->observations, hits, sizeof(hits));
            memset(r->line, 0, sizeof(r->line));
            memset(&r->stat, 0, sizeof(r->stat));
        }
    }
    FILE* f = file_at("r", "dyna/%s%s-0.map", independent ? "st" : "", design);
    char line[8192], *v[15];
    int n = 0;
    uint64_t last = 0;
    while ((n = fields(f, line, v, 15)))
    {
        insist(n == 14, "map row");
        const uint64_t b = number(v[3]);
        const uint64_t m = number(v[4]);
        const uint64_t id = number(v[1]) / 64;
        insist(b < sites && m < sites && id < CodeLines, "map bounds");
        last = last > m ? last : m;
        // Parse the instruction properties just once for all inputs.
        Count unit = {0};
        accumulate(&unit, v, 1, 1);
        for (int i = 0; i < nn; ++i)
        {
            Program* r = &programs[i];
            const uint64_t k = r->observations[b];
            if (selected(r, independent) && k)
            {
                const uint64_t lanes = r->observations[m];
                r->line[id] += k;
                Count* const a = &r->stat;
                a->ops += k;
                a->branches += k * unit.branches;
                a->active += unit.active;
                a->code += k * unit.code;
                a->vector += k * unit.vector;
                a->rep += lanes * unit.rep;
                for (int j = 0; j < 6; ++j)
                {
                    a->count[j] += lanes * unit.count[j];
                }
            }
        }
    }
    insist(last + 1 == sites && !fclose(f), "map size vs counters");
}

static void show(FILE* out, const char* design, const Program* r)
{
    const Count v = r->stat;
    memcpy(weight, r->line, sizeof(weight));
    qsort(weight, CodeLines, sizeof(*weight), highest);
    const int l50 = needed_lines(v.ops, .50);
    const int l90 = needed_lines(v.ops, .90);
    const int l99 = needed_lines(v.ops, .99);
    uint64_t fit = 0;
    for (int j = 0; j < 512; ++j)
    {
        fit += weight[j];
    }
    const double pp = r->pp;
    const uint64_t read = volume(v, Read), write = volume(v, Write);
    const double d_ins = (double)v.ops - r->ops;
    const double d_br = (double)v.branches - r->br;
    const double d_read = (double)read - r->read;
    const double d_write = (double)write - r->write;
    insist(v.ops && l90 && l90 < CodeLines, "nonempty");
    fprintf(out, "%s\t%s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu",
            design, r->mode, suite[r->p], r->input, r->pp, v.ops, v.branches, read, write, v.count[1],
            v.count[4], v.count[2], v.count[5], v.code, v.active, v.vector, v.rep);
    fprintf(out, "\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f",
            l50, l90, l99, (double)fit / v.ops, (double)v.ops / r->input, v.ops / pp, v.branches / pp,
            read / pp, write / pp, (read + write) / (double)r->input);
    fprintf(out, "\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n",
            d_ins / pp, d_br / pp, d_read / pp, d_write / pp, (double)v.ops / r->ops, (double)v.branches / r->br,
            (double)read / r->read, (double)write / r->write, (double)v.code / r->code, (double)v.active / r->span,
            l90 / (double)r->top);
}

int main(int argc, char** argv)
{
    insist(argc >= 2, "recount ARM ...");
    read_base();
    FILE* out = file_at("w", "tables/recount.tsv");
    fputs("design\tmode\tproject\tinput_B\tpp\tins\tbr\tread_B\twritten_B\trsp_load\trsp_store\trip_load\trip_store\tinsn_bytes"
          "\tactive_bytes\tV_ops\trep_steps\tlines50\tlines90\tlines99\tshare512\tins_B\tins_pp\tbr_pp\tread_pp\twritten_pp"
          "\toperand_B\td_ins_pp\td_br_pp\td_read_pp\td_write_pp\tins_ratio\tbr_ratio\tread_ratio\twrite_ratio\tcode_ratio"
          "\tactive_ratio\tlines90_ratio\n", out);
    for (int k = 1; k < argc; ++k)
    {
        check_images(argv[k]);
        map_group(argv[k], false);
        map_group(argv[k], true);
        for (int i = 0; i < nn; ++i)
        {
            show(out, argv[k], &programs[i]);
        }
    }
    insist(!fclose(out), "detail");
    return 0;
}
