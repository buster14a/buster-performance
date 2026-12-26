// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Work-normalized view of paired runs. Run compare first. Include the
// identical singletons in each view, once. Keep the three lists separate.
#define main budget_main
#include "budget.c"
#undef main

enum { MaxPads = 16, Draws = 10000 };
typedef struct Pair Pair;
struct Pair
{
    unsigned label;
    double a;
    double b;
};
typedef struct Timing Timing;
struct Timing
{
    int n;
    int wins;
    double a, b;
    double first;
    double min, max;
    double aa, bb;
    double rss, faults;
    Pair pads[MaxPads];
};
static Timing history[Modes][Projects];
static char link_hash[65];

static double decimal(const char* x)
{
    char* end = NULL;
    const double result = strtod(x, &end);
    insist(*x && !*end && isfinite(result) && result >= 0., "invalid number");
    return result;
}

static void load_run(int m, const char* name)
{
    FILE* f = file_at("r", "tables/%s%s.%s.pads.tsv", m == Strict ? "st" : "", name, mode[m]);
    char b[8192], *v[24];
    while (fields(f, b, v, 24))
    {
        if (!strcmp(v[0], "run"))
        {
            continue;
        }
        const int p = project(v[2]);
        insist(use(m, p) && !strcmp(v[1], m == Cold ? "cold" : "batch"), "mode");
        if (p == 7 && !*link_hash)
        {
            strcpy(link_hash, v[16]);
        }
        insist(!strcmp(p == 7 ? link_hash : rows[m][p].sha, v[16]), "initial object check");
        Timing* t = &history[m][p];
        insist(t->n < MaxPads, "pad limit");
        Pair* q = t->pads + t->n;
        q->label = number(v[3]);
        q->a = decimal(v[6]);
        q->b = decimal(v[7]);
        insist(q->a > 0. && q->b > 0., "time");
        const double ratio = q->b / q->a;
        t->min = t->n == 0 ? ratio : fmin(t->min, ratio);
        t->max = fmax(t->max, ratio);
        t->a += q->a;
        t->b += q->b;
        t->aa = fmax(t->aa, fabs(1. - decimal(v[10])));
        t->bb = fmax(t->bb, fabs(1. - decimal(v[11])));
        t->wins += q->a > q->b;
        t->faults += decimal(v[13]) - decimal(v[12]);
        t->rss += decimal(v[15]) - decimal(v[14]);
        ++t->n;
    }
    fclose(f);
    f = file_at("r", "tables/%s%s.%s.tsv", m == Strict ? "st" : "", name, mode[m]);
    while (fields(f, b, v, 24))
    {
        if (strcmp(v[0], "run"))
        {
            Timing* t = &history[m][project(v[2])];
            insist(t->n == (int)number(v[3]) && t->wins == (int)number(v[4]), "placement count");
            insist(fabs(decimal(v[7]) - t->b / t->a) < 1e-6, "ratio mismatch");
            t->first = decimal(v[13]);
        }
    }
    fclose(f);
}

static void price(FILE* out, const char* name, int m, int p)
{
    const Row* r = &rows[m][p];
    const Row* fixed = &rows[units[p] > 1 ? Cold : Native][p];
    const Timing* t = &history[m][p];
    insist(t->n > 0 && t->first > 0., "project absent");
    const double ratio = t->b / t->a;
    const double c = r->group[Cost].mid[0] * ratio;
    const double ns = t->b * 1e6 / t->n;
    fprintf(out, "%s\t%s\t%s\t%d\t%d\t%.8f\t%.8f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\n",
            name, mode[m], suite[p], t->n, t->wins, t->a/t->n, t->b/t->n, ratio, 1./ratio,
            t->first, t->min, t->max, t->aa, t->bb, t->faults/t->n, t->rss/t->n,
            c/1e6, c/r->source, c/r->w[Lex], c/r->w[Pp], c/fixed->source, c/fixed->w[Pp], fixed->source/ns, r->w[Bytes]/ns);
}

static const Timing* element(int m, int p)
{
    return &history[use(m, p) ? m : Native][p];
}

static void totals(FILE* out, const char* name, int m, int multi)
{
    double a = 0., b = 0., log_geo = 0., min = 1e9, max = 0., bad = 0., control = 0.;
    const int first = multi ? 2 : 0;
    const int end = multi ? 5 : Projects;
    int weak = 0, wins = 0, clean = 0;
    for (int p = first; p < end; ++p)
    {
        const Timing* t = element(m, p);
        const double speed = t->a / t->b;
        a += t->a / t->n;
        b += t->b / t->n;
        wins += speed > 1.;
        clean += t->wins == t->n;
        log_geo += log(speed);
        if (min > speed)
        {
            weak = p;
            min = speed;
        }
        max = fmax(speed, max);
        bad = fmax(bad, t->max);
        control = fmax(control, fmax(t->aa, t->bb));
    }

    // Resample complete layouts, using only common offsets for sensitivity
    // when an arm has 8 native and 4 multi-project placements.
    Pair common[MaxPads] = {0};
    int count = 0;
    const Timing* ref = element(m, first);
    double ca = 0., cb = 0.;
    for (int i = 0; i < ref->n; ++i)
    {
        const unsigned label = ref->pads[i].label;
        int n = 0;
        Pair sum = {.label = label};
        for (int p = first; p < end; ++p)
        {
            const Timing* t = element(m, p);
            for (int j = 0; j < t->n; ++j)
            {
                if (t->pads[j].label == label)
                {
                    sum.a += t->pads[j].a;
                    sum.b += t->pads[j].b;
                    ++n;
                }
            }
        }
        if (n == end - first)
        {
            ca += sum.a;
            cb += sum.b;
            common[count++] = sum;
        }
    }
    insist(count > 0, "no common pads");
    double distribution[Draws];
    uint32_t seed = 41;
    for (int i = 0; i < Draws; ++i)
    {
        double base = 0., test = 0.;
        for (int j = 0; j < count; ++j)
        {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            const int k = (int)(((uint64_t)seed * (unsigned)count) >> 32);
            base += common[k].a;
            test += common[k].b;
        }
        distribution[i] = base / test;
    }
    const double lo = quantile(distribution, Draws, .025);
    const double hi = quantile(distribution, Draws, .975);
    fprintf(out, "%s\t%s\t%d\t%d\t%d\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%.7f\t%s\t%.7f\t%.7f\t%d\t%.7f\t%.7f\t%.7f\n",
            name, mode[m], end - first, wins, clean, a, b, a / b, exp(log_geo / (end - first)),
            min, max, suite[weak], bad, control, count, ca / cb, lo, hi);
}

int main(int argc, char** argv)
{
    insist(argc > 1, "contest NAME ...");
    for (int m = 0; m < Modes; ++m)
    {
        inventory(m);
        samples(m);
    }
    FILE* d = file_at("w", "tables/paired.tsv");
    FILE* f = file_at("w", "tables/summary.tsv");
    fprintf(d, "design\tmode\tproject\tpads\twins\tbase_ms\tcandidate_ms\tratio\tspeedup\tfirst_ratio\tbest_ratio\tworst_ratio\tAA_max\tBB_max\td_faults\td_rss_KiB\teq_Mcy\teq_c_B\teq_c_lex\teq_c_pp\teq_fixed_B\teq_fixed_pp\tfixed_GBs\tobject_GBs\n");
    fprintf(f, "design\tmode\tprojects\twins\tall_pads_win\tbase_ms\tcandidate_ms\tsum_x\tgeo_x\tminimum_x\tmaximum_x\tweakest\tworst_pad_ratio\tmax_control\tcommon_pads\tcommon_x\tcommon_p025\tcommon_p975\n");
    for (int i = 1; i < argc; ++i)
    {
        memset(history, 0, sizeof(history));
        for (int m = 0; m < Modes; ++m)
        {
            load_run(m, argv[i]);
            for (int p = 0; p < Projects; ++p)
            {
                if (use(m, p))
                {
                    price(d, argv[i], m, p);
                }
            }
            totals(f, argv[i], m, 0);
            totals(f, argv[i], m, 1);
        }
    }
    insist(!fclose(d) && !fclose(f), "write results");
    return 0;
}
