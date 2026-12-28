// Archived wall time only. read_panel reconstructs absolute base times,
// not a product of PR ratios. trajectory and calibrate share the alarm.
#include "samples.h"

enum
{
    CORPORA = 8,
    PADS = 8,
    SWEEPS = 30,
    LOOKS = 8
};

static const char* const names[] = { "sqlite3", "shell", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };
static const char* const inputs = "ce1d858d12981bfd678ca4a05393fe2bfdbfc0e74be04d4ddd052db15481dc9c";

typedef struct Sweep Sweep;
struct Sweep
{
    char id[17];
    int rev;
    char bench[65];
    char program[PADS][65];
    Cell cell[CORPORA][PADS];
};

static Sweep panel[SWEEPS];

static double mean(const double* v, int n)
{
    double sum = 0;
    for (int i = 0; i < n; i += 1)
    {
        sum += v[i];
    }
    return sum / n;
}

static double pct(double delta)
{
    return 100 * expm1(delta);
}

static void manifest(Sweep* sweep, const char* path)
{
    char buf[512], base[41], head[41], file[128], digest[65], driver[32];
    FILE* f = source(path);
    BUSTER_CHECK(line(f, buf));
    BUSTER_CHECK(sscanf(buf, "sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk - %40s %40s", base, head) == 2);
    BUSTER_CHECK(hex_id(base, 40) && hex_id(head, 40));
    sweep->rev = revision(base);
    BUSTER_CHECK(line(f, buf) && sscanf(buf, "%64s %127s", sweep->bench, file) == 2);
    BUSTER_CHECK(hex_id(sweep->bench, 64) && strcmp(file, "wf_bench") == 0);
    for (int arm = 0; arm < 2; arm += 1)
    {
        bool seen[PADS] = { false };
        for (int i = 0; i < PADS; i += 1)
        {
            int pad = -1;
            BUSTER_CHECK(line(f, buf) && sscanf(buf, "%64s %15[^/]/p%4d/%31s", digest, file, &pad, driver) == 4);
            BUSTER_CHECK(hex_id(digest, 64) && strcmp(file, arm ? "head" : "base") == 0);
            BUSTER_CHECK(strcmp(driver, "buster-wf-cc") == 0 || strcmp(driver, "buster-cc") == 0);
            BUSTER_CHECK(pad >= 0 && pad % 528 == 0 && pad / 528 < PADS && !seen[pad / 528]);
            seen[pad / 528] = true;
            if (!arm)
            {
                strcpy(sweep->program[pad / 528], digest);
            }
        }
    }
    BUSTER_CHECK(line(f, buf) && sscanf(buf, "%64s %127s", digest, file) == 2);
    BUSTER_CHECK(strcmp(digest, inputs) == 0 && strcmp(file, "wavefront-inputs") == 0 && !line(f, buf));
    fclose(f);
}

static Cell sweep_cell(const Sweep* sweep, int u, int p, bool again)
{
    char path[256], receipt[192], name[64];
    snprintf(name, sizeof(name), "p%d-%s%s", p * 528, names[u], again ? "-again" : "");
    snprintf(path, sizeof(path), "build/%s/raw/%s.raw", sweep->id, name);
    snprintf(receipt, sizeof(receipt), "complete sweep=%s cell=%s", sweep->id, name);
    return read_cell(path, receipt, again ? 4 : 2, 0, "main");
}

static void read_panel(void)
{
    FILE* rows = open_file("build/cells.tsv", "w");
    FILE* list = open_file("sweeps.tsv", "r");
    fprintf(rows, "sweep\tbase\tcorpus\tpad\trounds\tmain0_ns\tmain1_ns\tagain0_ns\tagain1_ns\tother_ns\tspread_pct\thead_over_base\tretry_ratio\n");
    char path[512], name[384], id[17];
    int n = 0, short_runs = 0, retries = 0, gaps = 0;
    while (fscanf(list, "%16s %383s", id, name) == 2)
    {
        // This manifest survived, but its C samples did not.
        if (strcmp(id, "733a1fc9e981ec0e") == 0)
        {
            gaps += 1;
            continue;
        }
        BUSTER_CHECK(n < SWEEPS && hex_id(id, 16));
        Sweep* s = &panel[n];
        strcpy(s->id, id);
        snprintf(path, sizeof(path), "../%s", name);
        manifest(s, path);
        BUSTER_CHECK(!n || s->rev >= panel[n - 1].rev);
        for (int j = 0; j < n; j += 1)
        {
            BUSTER_CHECK(strcmp(panel[j].id, id) != 0);
        }
        for (int u = 0; u < CORPORA; u += 1)
        {
            for (int p = 0; p < PADS; p += 1)
            {
                Cell* c = &s->cell[u][p];
                *c = sweep_cell(s, u, p, false);
                short_runs += c->rounds < 25;
                double other = (mean(c->other[0], 2) + mean(c->other[3], 2)) / 2;
                fprintf(rows, "%s\t%.9s\t%s\t%d\t%d\t%.0f\t%.0f\t%.0f\t%.0f\t%.2f\t%.5f\t%.7f\t",
                        id, history[s->rev].id, names[u], p * 528, c->rounds, c->self[0][0], c->self[0][1],
                        c->self[3][0], c->self[3][1], other, 100 * c->spread, c->ratio);
                if (c->ratio > 1.01 && strcmp(id, "c92ee8efab4e951d") == 0)
                {
                    fputs("stopped", rows);
                }
                else if (c->ratio > 1.01)
                {
                    Cell retry = sweep_cell(s, u, p, true);
                    fprintf(rows, "%.7f", retry.ratio);
                    retries += 1;
                }
                else
                {
                    fputs("NA", rows);
                }
                fputc('\n', rows);
            }
        }
        n += 1;
    }
    BUSTER_CHECK(feof(list) && n == SWEEPS && gaps == 1);
    fclose(list);
    finish(rows);
    printf("%d sweeps, %d initial cells (%d short), %d retries, %d report only\n", n, n * PADS * CORPORA, short_runs, retries, gaps);
}

// Same binary across records, different arguments and coverage. Keep the
// enum and header-cache p0 baselines separate. No inferred shell replicate.
static void historical(void)
{
    const int rounds[] = { 31, 0, 15, 11, 15, 21, 21, 21 };
    const int pads[] = { 0, 48, 1040 };
    FILE* out = open_file("build/legacy.tsv", "w");
    fputs("corpus\tsource\tpad\trounds\tself_ms\tother_ms\tspread_pct\thead_over_base\tearly_p0_pct\tlate_p0_pct\n", out);
    char path[256];
    for (int u = 0; u < CORPORA; u += 1)
    {
        for (int k = 0; k < 5; k += 1)
        {
            bool old = k < 2;
            if (old ? !rounds[u] : (u >= 2 && u < 5))
            {
                continue;
            }
            int pad = old ? 0 : pads[k - 2];
            if (old)
            {
                snprintf(path, sizeof(path), "../wavefront-5825-remove-hdr-cache-2026-12-22/raw/%s-s%d.raw", names[u], k + 1);
            }
            else
            {
                snprintf(path, sizeof(path), "build/enum/out/%s-%d.raw", u ? names[u] : "sqlite", pad);
            }
            Cell c = read_cell(path, NULL, 4, old ? rounds[u] : 13, old ? "main" : "base");
            double base = mean(c.self[0], 4);
            fprintf(out, "%s\t%s\t%d\t%d\t%.6f\t%.6f\t%.4f\t%.6f", names[u], old ? (k ? "hdr2" : "hdr1") : "enum",
                    pad, c.rounds, base / 1e6, mean(c.other[0], 4) / 1e6, c.spread * 100, c.ratio);
            if (pad == 0)
            {
                for (int i = 0; i < SWEEPS; i += SWEEPS - 1)
                {
                    Cell* x = &panel[i].cell[u][0];
                    double observed = (mean(x->self[0], 2) + mean(x->self[3], 2)) / 2;
                    fprintf(out, "\t%+.4f", pct(log(observed / base)));
                }
            }
            else
            {
                fputs("\tNA\tNA", out);
            }
            fputc('\n', out);
        }
    }
    finish(out);
}


enum
{
    SELF,
    MAIN,
    AGAIN,
    OTHER,
    TRIM,
    FIELDS
};

typedef struct Estimate Estimate;
struct Estimate
{
    double log_time[FIELDS];
    double pad[PADS];
};

static Estimate estimate(int begin, int end, int u)
{
    Estimate e = { 0 };
    for (int i = begin; i < end; i += 1)
    {
        for (int p = 0; p < PADS; p += 1)
        {
            Cell* cell = &panel[i].cell[u][p];
            double a = mean(cell->self[0], 2);
            double b = mean(cell->self[3], 2);
            double slow = 0;
            for (int c = 0; c < 2; c += 1)
            {
                slow = fmax(slow, fmax(cell->self[0][c], cell->self[3][c]));
            }
            double central = log((a + b) / 2);
            e.pad[p] += central / (end - begin);
            e.log_time[SELF] += central;
            e.log_time[MAIN] += log(a);
            e.log_time[AGAIN] += log(b);
            e.log_time[OTHER] += log((mean(cell->other[0], 2) + mean(cell->other[3], 2)) / 2);
            e.log_time[TRIM] += log((2 * (a + b) - slow) / 3);
        }
    }
    for (int j = 0; j < FIELDS; j += 1)
    {
        e.log_time[j] /= (end - begin) * PADS;
    }
    return e;
}

static bool same_program(int i, int j)
{
    return memcmp(panel[i].program, panel[j].program, sizeof(panel[i].program)) == 0;
}

static bool crossing(double a, double b)
{
    return a > log1p(0.01) && b > log1p(0.01);
}

// Compare both arm positions against their own fixed reference. Another
// capture of the same binaries cannot supply the second observation.
static void trajectory(void)
{
    FILE* out = open_file("build/trajectory.tsv", "w");
    FILE* spans = open_file("build/windows.tsv", "w");
    fputs("corpus\tbase\tmerges_since_first\tsweeps\tms\tstep_pct\tfixed_pct\tmain_pct\tagain_pct\tother_pct\ttrim_pct\tomit_min_pct\tomit_max_pct\tboth_over\tpersistent\n", out);
    fputs("corpus\tfrom\tto\tmerges\tobserved_steps\tup_steps\tmax_step_pct\tmin_step_pct\tnet_pct\n", spans);
    for (int u = 0; u < CORPORA; u += 1)
    {
        Estimate anchor = estimate(0, 1, u);
        Estimate prev = anchor;
        int previous = 0;
        bool prior = false;
        int start = 0, steps = 0, up = 0;
        double low = 0, high = 0, origin = anchor.log_time[SELF];
        for (int i = 0; i < SWEEPS;)
        {
            int end = i + 1;
            while (end < SWEEPS && panel[end].rev == panel[i].rev)
            {
                end += 1;
            }
            Estimate here = estimate(i, end, u);
            double step = pct(here.log_time[SELF] - prev.log_time[SELF]);
            double delta[FIELDS];
            for (int j = 0; j < FIELDS; j += 1)
            {
                delta[j] = here.log_time[j] - anchor.log_time[j];
            }
            double lo = INFINITY;
            double hi = -INFINITY;
            for (int p = 0; p < PADS; p += 1)
            {
                double leave = pct((PADS * delta[SELF] - (here.pad[p] - anchor.pad[p])) / (PADS - 1));
                lo = fmin(lo, leave);
                hi = fmax(hi, leave);
            }
            bool distinct = !same_program(i, previous);
            bool both = crossing(delta[MAIN], delta[AGAIN]);
            fprintf(out, "%s\t%.9s\t%d\t%d\t%.6f\t%+.5f", names[u], history[panel[i].rev].id,
                    panel[i].rev - panel[0].rev, end - i, exp(here.log_time[SELF]) / 1e6, step);
            for (int j = 0; j < FIELDS; j += 1)
            {
                fprintf(out, "\t%+.5f", pct(delta[j]));
            }
            fprintf(out, "\t%+.5f\t%+.5f\t%d\t%d\n", lo, hi, both, both && prior && distinct);

            // Maximal runs with every observed |step| < 1%. No resetting on
            // an improvement within that band, and no imputation in the gaps.
            if (i && fabs(step) < 1)
            {
                low = steps ? fmin(low, step) : step;
                high = steps ? fmax(high, step) : step;
                steps += 1;
                up += step > 0;
            }
            if (fabs(step) >= 1 || end == SWEEPS)
            {
                int last = fabs(step) >= 1 ? previous : i;
                double final = fabs(step) >= 1 ? prev.log_time[SELF] : here.log_time[SELF];
                if (steps)
                {
                    fprintf(spans, "%s\t%.9s\t%.9s\t%d\t%d\t%d\t%+.5f\t%+.5f\t%+.5f\n", names[u],
                            history[panel[start].rev].id, history[panel[last].rev].id, panel[last].rev - panel[start].rev,
                            steps, up, high, low, pct(final - origin));
                }
                start = i;
                steps = 0;
                up = 0;
                origin = here.log_time[SELF];
            }
            prior = both;
            prev = here;
            previous = i;
            i = end;
        }
    }
    finish(out);
    finish(spans);
}

int main(void)
{
    read_history();
    read_panel();
    historical();
    trajectory();
    return 0;
}
