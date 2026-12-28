// Read Pass 1 and its independent warm reference. Preserve measurement
// units and the residual. The separate RAD Pin ledger has no wall clock.
#include "common.h"

enum
{
    RESIDUAL = 9,
    TOTAL = 10,
    NROWS = 11,
    POINTS = 67
};

static const char* const stages[] = {
    "READ",
    "LEX",
    "INTERN",
    "PP",
    "STRUCT",
    "FILE_SCOPE",
    "FUNC_BODY",
    "ENCODE",
    "ELF_WRITE",
    "residual",
    "reference"
};

typedef struct Counters Counters;
struct Counters
{
    double cy;
    double ins;
    double miss;
};

typedef struct Profile Profile;
struct Profile
{
    char unit[16];
    int rev;
    int tokens;
    int bytes;
    int funcs;
    int mops;
    int reps;
    int index;
    Counters data[NROWS];
};

#include "counters.h"

static bool valid(double x)
{
    return isfinite(x) && x >= 0;
}

static Profile profile(const char* path, int block, const char* unit, int rev)
{
    Profile p = { .rev = rev };
    strcpy(p.unit, unit);
    FILE* f = source(path);
    char buf[512], file[320], tag[32];
    int seen = 0;
    while (seen < block && line(f, buf))
    {
        seen += strncmp(buf, "=== PERF-STAGES (", 17) == 0;
    }
    BUSTER_CHECK(block > 0 && seen == block);
    BUSTER_CHECK(sscanf(buf, "=== PERF-STAGES (%319[^,], %d reps, src=%d B, toks=%d, funcs=%d, mops=%d",
                        file, &p.reps, &p.bytes, &p.tokens, &p.funcs, &p.mops) == 6);
    BUSTER_CHECK(p.reps > 0 && p.bytes > 0 && p.tokens > 0 && p.funcs > 0 && p.mops > 0);
    const char* stem = strrchr(file, '/');
    snprintf(buf, sizeof(buf), "%s%s.c", unit, strncmp(unit, "rad", 3) == 0 ? "_main" : "");
    BUSTER_CHECK(strcmp(stem ? stem + 1 : file, buf) == 0);
    Counters* ref = &p.data[TOTAL];
    double running = 0;
    BUSTER_CHECK(line(f, buf));
    BUSTER_CHECK(sscanf(buf, "uninstrumented_ref: %*f ms/iter | cycles=%lfM insns=%lfM ipc=%*f branches=%*fM bmiss=%lfK (running=%lf",
                        &ref->cy, &ref->ins, &ref->miss, &running) == 4);
    BUSTER_CHECK(valid(ref->cy) && ref->cy && valid(ref->ins) && ref->ins && valid(ref->miss) && running >= 99.5 && running <= 100);
    BUSTER_CHECK(line(f, buf) && !*buf && line(f, buf) && strncmp(buf, "Pass 1 (HW core,", 16) == 0);
    const char* pct = strstr(buf, "min_running=");
    BUSTER_CHECK(pct && sscanf(pct, "min_running=%lf", &running) == 1 && running >= 99.5 && running <= 100);
    BUSTER_CHECK(line(f, buf) && strstr(buf, "CYCLES_M") && strstr(buf, "INSNS_M") && strstr(buf, "BMISS_K"));
    Counters sum = { 0 };
    for (int j = 0; j <= RESIDUAL; j += 1)
    {
        Counters c;
        BUSTER_CHECK(line(f, buf));
        BUSTER_CHECK(sscanf(buf, "%31s %lf %lf %*f %*f %lf", tag, &c.cy, &c.ins, &c.miss) == 4);
        BUSTER_CHECK(valid(c.cy) && valid(c.ins) && valid(c.miss));
        if (j < RESIDUAL)
        {
            BUSTER_CHECK(strcmp(tag, stages[j]) == 0);
            p.data[j] = c;
            sum.cy += c.cy;
            sum.ins += c.ins;
            sum.miss += c.miss;
        }
        else
        {
            // Nine rounded rows and one rounded total, half a last digit each.
            BUSTER_CHECK(strcmp(tag, "SUM_STAGES") == 0);
            BUSTER_CHECK(fabs(sum.cy - c.cy) <= 0.005001 && fabs(sum.ins - c.ins) <= 0.005001 && fabs(sum.miss - c.miss) <= 0.050001);
            p.data[j].cy = ref->cy - sum.cy;
            p.data[j].ins = ref->ins - sum.ins;
            p.data[j].miss = ref->miss - sum.miss;
        }
    }
    fclose(f);
    return p;
}

static void contrast(FILE* out, const Profile* a, const Profile* b)
{
    for (int j = 0; j < NROWS; j += 1)
    {
        Counters x = a->data[j];
        Counters y = b->data[j];
        fprintf(out, "%s\t%.9s\t%.9s\t%d\t%d\t%s\t%+.3f\t%+.3f\t%+.2f\t%+.5f\t%+.5f\t%d\t%d\n",
                a->unit, history[a->rev].id, history[b->rev].id, b->tokens - a->tokens, b->funcs - a->funcs,
                stages[j], y.cy - x.cy, y.ins - x.ins, y.miss - x.miss,
                100 * (y.cy - x.cy) / a->data[TOTAL].cy, 100 * (y.ins - x.ins) / a->data[TOTAL].ins, a->index, b->index);
    }
}

static void warm(void)
{
    FILE* cold = cold_counters();
    FILE* list = open_file("warm.tsv", "r");
    FILE* out = open_file("build/profiles.tsv", "w");
    FILE* changes = open_file("build/changes.tsv", "w");
    fputs("row\tunit\tbase\treps\tbytes\ttokens\tfuncs\tmops\tstage\tcycles_M\tinsns_M\tbmiss_K\tcy_T\tins_T\tbmiss_T\tIPC\n", out);
    fputs("unit\tfrom\tto\tdTokens\tdFuncs\tstage\tdCycles_M\tdInsns_M\tdBmiss_K\tcycles_pp\tinsns_pp\tfrom_row\tto_row\n", changes);
    Profile prev = { 0 }, start = { 0 };
    int count = 0, block;
    char id[41], unit[16], name[384], path[512];
    while (fscanf(list, "%40s %15s %d %383s", id, unit, &block, name) == 4)
    {
        snprintf(path, sizeof(path), "../%s", name);
        Profile now = profile(path, block, unit, revision(id));
        count += 1;
        now.index = count;
        if (now.rev == revision("c4a534a"))
        {
            cold_events(cold, unit, EARLY, &now);
        }
        if (now.rev == revision("dd18efe") || now.rev == revision("4498425"))
        {
            cold_events(cold, unit, now.rev == revision("dd18efe") ? SKIP : ELF, &now);
        }
        for (int j = 0; j < NROWS; j += 1)
        {
            Counters c = now.data[j];
            fprintf(out, "%d\t%s\t%.9s\t%d\t%d\t%d\t%d\t%d\t%s\t%.3f\t%.3f\t%.2f\t%.6f\t%.6f\t%.8f\t",
                    count, unit, history[now.rev].id, now.reps, now.bytes, now.tokens, now.funcs, now.mops,
                    stages[j], c.cy, c.ins, c.miss, c.cy * 1e6 / now.tokens, c.ins * 1e6 / now.tokens, c.miss * 1e3 / now.tokens);
            if (j == RESIDUAL || !c.cy)
            {
                fputs("NA\n", out);
            }
            else
            {
                fprintf(out, "%.4f\n", c.ins / c.cy);
            }
        }
        if (strcmp(unit, prev.unit) != 0 || strcmp(id, "dd18efe") == 0)
        {
            start = now;
        }
        else
        {
            BUSTER_CHECK(prev.rev <= now.rev);
            contrast(changes, &prev, &now);
            if (prev.rev != start.rev && now.rev != prev.rev)
            {
                contrast(changes, &start, &now);
            }
        }
        prev = now;
    }
    BUSTER_CHECK(feof(list) && count == 55);
    fclose(list);
    finish(out);
    finish(changes);
    finish(cold);
}


// The trace tool reports total instructions separately from its nine
// assigned buckets. Every step uses the previous total as its denominator.
typedef struct Trace Trace;
struct Trace
{
    int rev;
    double m[NROWS];
};

static void trace_window(FILE* out, const char* unit, Trace* t, int start, int end)
{
    if (end > start)
    {
        double largest = -INFINITY;
        int up = 0;
        for (int i = start + 1; i <= end; i += 1)
        {
            double ratio = t[i].m[TOTAL] / t[i - 1].m[TOTAL];
            largest = fmax(largest, 100 * (ratio - 1));
            up += ratio > 1;
        }
        double base = t[start].m[TOTAL];
        fprintf(out, "%s\t%.9s\t%.9s\t%d\t%d\t%d\t%+.5f", unit, history[t[start].rev].id, history[t[end].rev].id,
                t[end].rev - t[start].rev, end - start, up, largest);
        for (int j = 0; j < NROWS; j += 1)
        {
            fprintf(out, "\t%+.5f", 100 * (t[end].m[j] - t[start].m[j]) / base);
        }
        fputc('\n', out);
    }
}

static void ledger(void)
{
    const char* const units[] = { "raddbg", "radbin", "lnk" };
    int index[POINTS];
    FILE* f = source("../wavefront-file-scope-ledger-2026-12-22/tool/all.txt");
    char buf[512];
    for (int i = 0; i < POINTS; i += 1)
    {
        BUSTER_CHECK(line(f, buf));
        index[i] = revision(buf);
        BUSTER_CHECK(!i || index[i - 1] < index[i]);
    }
    BUSTER_CHECK(!line(f, buf));
    fclose(f);
    f = source("../wavefront-file-scope-ledger-2026-12-22/out/stages.tsv");
    BUSTER_CHECK(line(f, buf) && !strcmp(buf, "commit\tunit\tREAD\tLEX\tINTERN\tPP\tSTRUCT\tFILE_SCOPE\tFUNC_BODY\tENCODE\tELF\tTOTAL"));
    FILE* rows = open_file("build/trace.tsv", "w");
    FILE* spans = open_file("build/trace_windows.tsv", "w");
    fputs("unit\tfrom\tto\tmerges\tPR_at_to\tclass\tfrom_M\tto_M\tfixed_pct", rows);
    fputs("unit\tfrom\tto\tmerges\tobserved_steps\tup_steps\tmax_step_pct", spans);
    for (int j = 0; j < NROWS; j += 1)
    {
        const char* label = j == TOTAL ? "total" : stages[j];
        fprintf(rows, "\t%s_pp", label);
        fprintf(spans, "\t%s_pp", label);
    }
    fputc('\n', rows);
    fputc('\n', spans);
    for (size_t u = 0; u < BUSTER_COUNT(units); u += 1)
    {
        Trace t[POINTS] = { 0 };
        int start = 0;
        for (int i = 0; i < POINTS; i += 1)
        {
            BUSTER_CHECK(line(f, buf));
            const char* id = strtok(buf, "\t");
            const char* unit = strtok(NULL, "\t");
            BUSTER_CHECK(id && revision(id) == index[i] && unit && !strcmp(unit, units[u]));
            Trace* now = &t[i];
            now->rev = index[i];
            for (int j = 0; j <= RESIDUAL; j += 1)
            {
                char* token = strtok(NULL, "\t");
                char* end = NULL;
                BUSTER_CHECK(token && *token);
                double value = strtod(token, &end);
                BUSTER_CHECK(!*end && valid(value));
                now->m[j == RESIDUAL ? TOTAL : j] = value;
                now->m[RESIDUAL] += j == RESIDUAL ? value : -value;
            }
            BUSTER_CHECK(!strtok(NULL, "\t") && now->m[TOTAL] > 0);
            if (i)
            {
                Trace* prev = &t[i - 1];
                int pr = history[now->rev].pr;
                double before = prev->m[TOTAL];
                double after = now->m[TOTAL];
                const char* reason = "small";
                if (pr == 5745)
                {
                    reason = "input";
                }
                else if (pr == 5799)
                {
                    reason = "trace";
                }
                else if (fabs(after - before) >= before * 0.01)
                {
                    reason = "large";
                }
                if (strcmp(reason, "small") != 0)
                {
                    trace_window(spans, unit, t, start, i - 1);
                    start = i;
                }
                fprintf(rows, "%s\t%.9s\t%.9s\t%d\t%d\t%s\t%.4f\t%.4f\t%+.5f", unit, history[prev->rev].id, history[now->rev].id,
                        now->rev - prev->rev, pr, reason, before, after, 100 * (after / t[0].m[TOTAL] - 1));
                for (int j = 0; j < NROWS; j += 1)
                {
                    fprintf(rows, "\t%+.5f", 100 * (now->m[j] - prev->m[j]) / before);
                }
                fputc('\n', rows);
            }
        }
        trace_window(spans, units[u], t, start, POINTS - 1);
    }
    BUSTER_CHECK(!line(f, buf));
    fclose(f);
    finish(rows);
    finish(spans);
}

int main(void)
{
    read_history();
    warm();
    ledger();
    return 0;
}
