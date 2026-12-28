// Archived wall time only. read_panel reconstructs absolute base times,
// not a product of PR ratios. trajectory and calibrate share the alarm.
#include "samples.h"
#include <stdint.h>

enum
{
    CORPORA = 8,
    PADS = 8,
    SWEEPS = 30,
    PAIRS = 35,
    LOOKS = 24
};

static const char* const names[] = { "sqlite3", "shell", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };
static const char* const inputs = "ce1d858d12981bfd678ca4a05393fe2bfdbfc0e74be04d4ddd052db15481dc9c";
static const char* const pair_inputs = "0045ff81ffaf9471289d7b159b754e03118791e392e82b70d457cecbf8b6f320";

typedef struct Sweep Sweep;
struct Sweep
{
    char id[17];
    int rev;
    char bench[65];
    char head[41];
    char program[PADS][65];
    bool identical;
    Cell cell[CORPORA][PADS];
};

static Sweep panel[SWEEPS + PAIRS];
static double legacy_low[CORPORA];
static double legacy_high[CORPORA];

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

static void manifest(Sweep* sweep, const char* path, bool pair)
{
    char buf[512], base[41], head[41], file[128], digest[65], driver[32];
    FILE* f = source(path);
    BUSTER_CHECK(line(f, buf));
    BUSTER_CHECK(sscanf(buf, "%127s - %40s %40s", file, base, head) == 3);
    BUSTER_CHECK(!strcmp(file, pair ? "sqlite3,shell" : "sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk"));
    BUSTER_CHECK(hex_id(base, 40) && hex_id(head, 40));
    sweep->rev = revision(base);
    strcpy(sweep->head, head);
    BUSTER_CHECK(line(f, buf) && sscanf(buf, "%64s %127s", sweep->bench, file) == 2);
    BUSTER_CHECK(hex_id(sweep->bench, 64) && strcmp(file, "wf_bench") == 0);
    sweep->identical = true;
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
            else if (strcmp(sweep->program[pad / 528], digest) != 0)
            {
                sweep->identical = false;
            }
        }
    }
    BUSTER_CHECK(line(f, buf) && sscanf(buf, "%64s %127s", digest, file) == 2);
    BUSTER_CHECK(strcmp(digest, pair ? pair_inputs : inputs) == 0 && strcmp(file, "wavefront-inputs") == 0 && !line(f, buf));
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

static void read_panel(bool pair)
{
    int from = pair ? SWEEPS : 0;
    int count = pair ? PAIRS : SWEEPS;
    int units = pair ? 2 : CORPORA;
    FILE* rows = open_file(pair ? "build/pair_cells.tsv" : "build/cells.tsv", "w");
    FILE* index = open_file(pair ? "build/pair_panel.tsv" : "build/panel.tsv", "w");
    fputs("sweep\tbase\thead\tbench_sha256\tshort\ttriggered\tretries\tstatus\n", index);
    FILE* list = open_file(pair ? "pairs.tsv" : "sweeps.tsv", "r");
    fprintf(rows, "sweep\tbase\tcorpus\tpad\trounds\tmain0_ns\tmain1_ns\tagain0_ns\tagain1_ns\tother_ns\tspread_pct\thead_over_base\tretry_ratio\n");
    char path[512], name[384], id[17];
    int n = 0, short_runs = 0, retries = 0, gaps = 0;
    while (fscanf(list, "%16s %383s", id, name) == 2)
    {
        Sweep parsed = { 0 };
        BUSTER_CHECK(hex_id(id, 16));
        snprintf(path, sizeof(path), "../%s", name);
        manifest(&parsed, path, pair);
        fprintf(index, "%s\t%.9s\t%s\t%s\t", id, history[parsed.rev].id, parsed.head, parsed.bench);
        // This manifest survived, but its C samples did not.
        if (strcmp(id, "733a1fc9e981ec0e") == 0)
        {
            fputs("NA\tNA\tNA\treport_only\n", index);
            gaps += 1;
            continue;
        }
        int triggered = 0, before = retries, prior = short_runs;
        BUSTER_CHECK(n < count);
        Sweep* s = &panel[from + n];
        *s = parsed;
        strcpy(s->id, id);
        BUSTER_CHECK(!n || s->rev >= panel[from + n - 1].rev);
        for (int j = 0; j < from + n; j += 1)
        {
            BUSTER_CHECK(strcmp(panel[j].id, id) != 0);
        }
        for (int u = 0; u < units; u += 1)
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
                triggered += c->ratio > 1.01;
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
        fprintf(index, "%d\t%d\t%d\t%s\n", short_runs - prior, triggered, retries - before,
                triggered == retries - before ? "complete" : "stopped_retries");
        n += 1;
    }
    BUSTER_CHECK(feof(list) && n == count && gaps == !pair);
    fclose(list);
    finish(index);
    finish(rows);
    printf("%d sweeps, %d initial cells (%d short), %d retries, %d report only\n", n, n * PADS * units, short_runs, retries, gaps);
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
        legacy_low[u] = INFINITY;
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
                legacy_low[u] = fmin(legacy_low[u], base);
                legacy_high[u] = fmax(legacy_high[u], base);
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
    PREFIX,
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
            e.log_time[PREFIX] += log(cell->base13);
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
    // Leave room for roundoff in the difference between log means.
    double threshold = log1p(0.01) + 1e-12;
    return a > threshold && b > threshold;
}

static int streak(int prior, bool hit, bool distinct)
{
    int current = 0;
    if (hit)
    {
        current = prior && !distinct ? prior : prior + 1;
    }
    return current;
}

// Compare both arm positions against their own fixed reference. Another
// capture of the same binaries cannot supply the second observation.
static void trajectory(bool pair)
{
    // The pair panel opens with a deliberately slowed head. Hold out the entire run.
    int begin = pair ? SWEEPS + 1 : 0;
    int limit = pair ? SWEEPS + PAIRS : SWEEPS;
    int units = pair ? 2 : CORPORA;
    BUSTER_CHECK(panel[begin].rev == revision("010fbb96b") && panel[begin + 1].rev != panel[begin].rev);
    FILE* out = open_file(pair ? "build/pair_trajectory.tsv" : "build/trajectory.tsv", "w");
    FILE* spans = open_file(pair ? "build/pair_windows.tsv" : "build/windows.tsv", "w");
    fputs("corpus\tbase\tmerges_since_first\tsweeps\tms\tstep_pct\tfixed_pct\tmain_pct\tagain_pct\tother_pct\ttrim_pct\tfirst13_pct\tomit_min_pct\tomit_max_pct\tboth_over\tpersistent\tstreak\tlegacy_p0_min_pct\tlegacy_p0_max_pct\n", out);
    fputs("corpus\tfrom\tto\tmerges\tobserved_steps\tup_steps\tmax_step_pct\tmin_step_pct\tnet_pct\n", spans);
    for (int u = 0; u < units; u += 1)
    {
        Estimate anchor = estimate(begin, begin + 1, u);
        Estimate prev = anchor;
        int previous = begin;
        int run = 0;
        int start = begin, steps = 0, up = 0;
        double low = 0, high = 0, origin = anchor.log_time[SELF];
        for (int i = begin; i < limit;)
        {
            int end = i + 1;
            while (end < limit && panel[end].rev == panel[i].rev)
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
            run = streak(run, both, distinct);
            fprintf(out, "%s\t%.9s\t%d\t%d\t%.6f\t%+.5f", names[u], history[panel[i].rev].id,
                    panel[i].rev - panel[begin].rev, end - i, exp(here.log_time[SELF]) / 1e6, step);
            for (int j = 0; j < FIELDS; j += 1)
            {
                fprintf(out, "\t%+.5f", pct(delta[j]));
            }
            fprintf(out, "\t%+.5f\t%+.5f\t%d\t%d\t%d\t%+.5f\t%+.5f\n", lo, hi, both, run >= 2 && distinct, run,
                    pct(here.pad[0] - log(legacy_high[u])), pct(here.pad[0] - log(legacy_low[u])));

            // Maximal runs with every observed |step| < 1%. No resetting on
            // an improvement within that band, and no imputation in the gaps.
            if (i != begin && fabs(step) < 1)
            {
                low = steps ? fmin(low, step) : step;
                high = steps ? fmax(high, step) : step;
                steps += 1;
                up += step > 0;
            }
            if (fabs(step) >= 1 || end == limit)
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
            prev = here;
            previous = i;
            i = end;
        }
    }
    finish(out);
    finish(spans);
}


// A noise draw moves all eight corpora and both slots together. The
// fixed reference is one draw reused at every look in a trajectory.
typedef struct Noise Noise;
struct Noise
{
    double slot[CORPORA][2];
};

static Noise split[SWEEPS];
static Noise repeat[SWEEPS];

static int controls(bool pair)
{
    int from = pair ? SWEEPS : 0;
    int end = pair ? SWEEPS + PAIRS : SWEEPS;
    int units = pair ? 2 : CORPORA;
    FILE* out = open_file(pair ? "build/pair_controls.tsv" : "build/controls.tsv", "w");
    fputs("kind\tleft\tright\tcorpus\tcentral_pct\tmain_pct\tagain_pct\tused_for_noise\ttrim_pct\tsame_bench\n", out);
    int pairs = 0, checks = 0;
    for (int i = from; i < end; i += 1)
    {
        Sweep* s = &panel[i];
        bool plant = !strcmp(s->id, "cf970ba8dab242c6");
        for (int u = 0; u < units; u += 1)
        {
            double ratio = 0, first = 0, second = 0;
            for (int p = 0; p < PADS; p += 1)
            {
                Cell* c = &s->cell[u][p];
                ratio += log(c->ratio) / PADS;
                first += log(mean(c->self[1], 2) / mean(c->self[0], 2)) / PADS;
                second += log(mean(c->self[2], 2) / mean(c->self[3], 2)) / PADS;
                for (int k = 0; !pair && k < 2; k += 1)
                {
                    double* copies = c->self[3 * k];
                    // Equal-variance independent log noise: a difference
                    // divided by two has the variance of a two-copy mean.
                    split[i].slot[u][k] += log(copies[1] / copies[0]) / (2 * PADS);
                }
            }
            if (s->identical || plant)
            {
                checks += 1;
                fprintf(out, "%s\t%s\t%s\t%s\t%+.5f\t%+.5f\t%+.5f\tno\tNA\tyes\n",
                        plant ? "delay_ABBA" : "identical_ABBA", s->id, s->id, names[u], pct(ratio), pct(first), pct(second));
            }
        }
        // Only the first and last of each repeated binary set supply
        // calibration data. Keep every pair for audit, including rebuilds.
        for (int j = i + 1; j < end; j += 1)
        {
            bool equal = same_program(i, j);
            if (!equal && s->rev != panel[j].rev)
            {
                continue;
            }
            bool use = equal && !pair;
            for (int k = from; k < end; k += 1)
            {
                if ((k < i || k > j) && same_program(i, k))
                {
                    use = false;
                }
            }
            for (int u = 0; u < units; u += 1)
            {
                Estimate a = estimate(i, i + 1, u);
                Estimate b = estimate(j, j + 1, u);
                double x = b.log_time[MAIN] - a.log_time[MAIN];
                double y = b.log_time[AGAIN] - a.log_time[AGAIN];
                fprintf(out, "%s\t%s\t%s\t%s\t%+.5f\t%+.5f\t%+.5f\t%s\t%+.5f\t%s\n",
                        equal ? "identical_files" : "same_revision", s->id, panel[j].id, names[u],
                        pct(b.log_time[SELF] - a.log_time[SELF]), pct(x), pct(y), use ? "yes" : "no",
                        pct(b.log_time[TRIM] - a.log_time[TRIM]), !strcmp(s->bench, panel[j].bench) ? "yes" : "no");
                if (use)
                {
                    repeat[pairs].slot[u][0] = x / sqrt(2);
                    repeat[pairs].slot[u][1] = y / sqrt(2);
                }
            }
            pairs += use;
        }
    }
    finish(out);
    BUSTER_CHECK(pair ? checks >= 2 && !pairs : pairs == 3 && checks == CORPORA);
    return pairs;
}

static uint32_t random_state;

static uint32_t draw(void)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    return random_state;
}

typedef struct Results Results;
struct Results
{
    int single;
    int persistent;
    int third;
    int first[LOOKS + 1];
};

static void simulate(FILE* out, const char* model, Noise* pool, int size, int horizon, double jump, double step, double common)
{
    enum { TRIALS = 20000 };
    Results count[CORPORA] = { 0 };
    int any_once = 0, any_twice = 0, any_thrice = 0;
    random_state = 5640;
    // Each corpus in turn receives the sole injected change. The null
    // family count is the union over all eight and all looks.
    double effect[LOOKS + 1];
    for (int t = 0; t <= horizon; t += 1)
    {
        effect[t] = log1p(jump / 100) + (t < 8 ? t : 8) * log1p(step / 100);
    }
    double bias = log1p(common / 100);
    for (int trial = 0; trial < TRIALS; trial += 1)
    {
        const Noise* base = &pool[draw() % size];
        double sign = draw() & 1 ? 1 : -1;
        int run[CORPORA] = { 0 };
        int longest[CORPORA] = { 0 };
        int first[CORPORA] = { 0 };
        for (int t = 1; t <= horizon; t += 1)
        {
            const Noise* now = &pool[draw() % size];
            double direction = draw() & 1 ? 1 : -1;
            for (int u = 0; u < CORPORA; u += 1)
            {
                double a = direction * now->slot[u][0] - sign * base->slot[u][0] + effect[t] + bias;
                double b = direction * now->slot[u][1] - sign * base->slot[u][1] + effect[t] + bias;
                run[u] = streak(run[u], crossing(a, b), true);
                if (run[u] > longest[u])
                {
                    longest[u] = run[u];
                }
                if (run[u] == 2 && !first[u])
                {
                    first[u] = t;
                }
            }
        }
        bool one = false, two = false, three = false;
        for (int u = 0; u < CORPORA; u += 1)
        {
            count[u].single += longest[u] > 0;
            count[u].persistent += first[u] != 0;
            count[u].third += longest[u] >= 3;
            count[u].first[first[u]] += 1;
            one |= longest[u] > 0;
            two |= first[u] != 0;
            three |= longest[u] >= 3;
        }
        any_once += one;
        any_twice += two;
        any_thrice += three;
    }
    for (int u = 0; u < CORPORA; u += 1)
    {
        Results* r = &count[u];
        int median = 0, cumulative = 0;
        for (int t = 1; t <= horizon && !median; t += 1)
        {
            cumulative += r->first[t];
            if (2 * cumulative >= TRIALS)
            {
                median = t;
            }
        }
        fprintf(out, "%s\t%d\t%.2f\t%.2f\t%.2f\t%s\t%d\t%d\t%d\t%d\t%d\n", model, horizon, jump, step, common,
                names[u], TRIALS, r->single, r->persistent, median, r->third);
    }
    if (!step && !jump)
    {
        fprintf(out, "%s\t%d\t0.00\t0.00\t%.2f\tany\t%d\t%d\t%d\tNA\t%d\n", model, horizon, common, TRIALS, any_once, any_twice, any_thrice);
    }
}

static void calibrate(void)
{
    int pairs = controls(false);
    controls(true);
    FILE* out = open_file("build/calibration.tsv", "w");
    fputs("noise\tlooks\tjump_pct\tstep_pct\tcommon_pct\ttarget\ttrials\tone\ttwo\tmedian_look_or_0\tthree\n", out);
    for (int i = 0; i < 2; i += 1)
    {
        const char* model = i ? "repeat" : "split";
        Noise* pool = i ? repeat : split;
        int n = i ? pairs : SWEEPS;
        for (int t = 8; t <= LOOKS; t += 16)
        {
            for (int j = 0; j <= 4; j += 1)
            {
                simulate(out, model, pool, n, t, j * 0.5, 0, 0);
            }
            simulate(out, model, pool, n, t, 0, 0.10, 0);
            simulate(out, model, pool, n, t, 0, 0.20, 0);
            simulate(out, model, pool, n, t, 0, 0.25, 0);
            simulate(out, model, pool, n, t, 0, 0.50, 0);
            simulate(out, model, pool, n, t, 0, 0, 0.50);
            simulate(out, model, pool, n, t, 0, 0, 1.25);
        }
    }
    // Sensitivity of the null to each of the three between-session pairs.
    for (int omit = 0; omit < pairs; omit += 1)
    {
        const char* const labels[] = { "omit_1", "omit_2", "omit_3" };
        Noise keep[] = { repeat[(omit + 1) % pairs], repeat[(omit + 2) % pairs] };
        simulate(out, labels[omit], keep, 2, LOOKS, 0, 0, 0);
    }
    finish(out);
}

int main(void)
{
    read_history();
    read_panel(false);
    read_panel(true);
    historical();
    trajectory(false);
    trajectory(true);
    calibrate();
    return 0;
}
