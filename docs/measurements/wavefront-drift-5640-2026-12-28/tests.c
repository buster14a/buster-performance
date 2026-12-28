// Fixtures use the actual readers and decision functions in one translation unit.
#define main archived_wall
#include "cold.c"
#undef main
#define main archived_stages
#include "stages.c"
#undef main

#include <sys/wait.h>
#include <unistd.h>

typedef enum Fault
{
    NONE,
    SLOW_FILE,
    LONG_TAIL,
    LOST,
    DUPLICATE,
    ORDER,
    ARM,
    COPY,
    STATE,
    PREV,
    TIME,
    STALE,
    EXTRA,
    EVEN,
    SHORT,
    BOUND,
    TAMPER,
    STATIONARY,
    INPUT,
    TOKENS,
    STAGE,
    SUM
} Fault;

static Cell fixture(Fault fault, int rounds, int copies, bool old)
{
    const char* path = "build/fixture.log";
    const char* receipt = "complete sweep=test cell=p0-shell";
    const char* list[] = { "main", "head", "head-again", "main-again" };
    int arms = old ? 2 : 4;
    int units = copies * arms;
    FILE* f = open_file(path, "w");
    for (int i = 0; i < units; i += 1)
    {
        fprintf(f, "first label=%s wall_ns=9999999 faults=1 copy=%d\n", list[i % arms], i / arms);
    }
    int last = units - 1;
    for (int r = 0; r <= rounds; r += 1)
    {
        for (int s = 0; s < 2 * units; s += 1)
        {
            bool mutate = r == 2 && s == 3;
            int i = s / 2;
            if (mutate && fault == LOST)
            {
                continue;
            }
            int time = 1000;
            if (fault == SLOW_FILE && i == 0)
            {
                time += 200;
            }
            if (fault == LONG_TAIL && r > 12)
            {
                time += 10;
            }
            if (fault == BOUND && i == 1)
            {
                time += 100;
            }
            if (s % 2 == 0 || !r)
            {
                time = r ? 5000 + i : 9999999;
            }
            for (int k = 0; k <= (mutate && fault == DUPLICATE); k += 1)
            {
                fprintf(f, "%s round=%d slot=%d label=%s prev=%s state=%s wall_ns=%d faults=1 rss_kb=1 copy=%d prev_copy=%d%s\n",
                        r ? "sample" : "warmup", r, mutate && fault == ORDER ? 4 : s,
                        mutate && fault == ARM ? "main" : list[i % arms], list[last % arms],
                        i == last && !(mutate && fault == STATE) ? "self" : "other", mutate && fault == TIME ? 0 : time,
                        mutate && fault == COPY ? 1 : i / arms, mutate && fault == PREV ? 1 : last / arms,
                        mutate && fault == TAMPER ? " !" : "");
            }
            last = i;
        }
    }
    if (!old)
    {
        fprintf(f, "%s copies=%d rounds=%d\n", fault == STALE ? "complete sweep=wrong cell=p0-shell" : receipt, copies, rounds);
    }
    if (fault == EXTRA)
    {
        fputs("extra\n", f);
    }
    finish(f);
    return read_cell(path, old ? NULL : receipt, copies, old ? rounds : 0, "main");
}

// Exercise the structural checks under the independent file hash check.
static void edited_copy(Fault fault)
{
    bool warm = fault >= TOKENS;
    const char* original = warm ? "../wavefront-4961-ceiling-review-2026-12-17/stages/e1_sqlite.txt" :
                                  "../wf-bench-sweep-trial-2026-12-23/wide/manifest";
    const char* path = "build/edited.log";
    FILE* src = source(original);
    FILE* dst = open_file(path, "w");
    char buf[512];
    bool changed = false;
    while (line(src, buf))
    {
        char* at = NULL;
        if (fault == STATIONARY && (at = strstr(buf, "base/p528/")))
        {
            memcpy(at + 6, "000", 3);
        }
        else if (fault == INPUT && strstr(buf, "wavefront-inputs"))
        {
            at = buf;
            *at = '0';
        }
        else if (fault == TOKENS && (at = strstr(buf, "toks=671739")))
        {
            memcpy(at + 5, "000000", 6);
        }
        else if (fault == STAGE && (at = strstr(buf, "LEX ")))
        {
            *at = 'X';
        }
        else if (fault == SUM && (at = strstr(buf, "SUM_STAGES")))
        {
            strcpy(buf, "SUM_STAGES 0 0 0 0 0");
        }
        changed |= at != NULL;
        fprintf(dst, "%s\n", buf);
        if (fault == SUM && changed)
        {
            break;
        }
    }
    fclose(src);
    finish(dst);
    if (!changed)
    {
        _exit(3);
    }
    if (warm)
    {
        profile(path, 1, "sqlite3", 0);
    }
    else
    {
        Sweep s = { 0 };
        manifest(&s, path, false);
    }
}

static void expect_failure(Fault fault)
{
    pid_t pid = fork();
    BUSTER_CHECK(pid >= 0);
    if (!pid)
    {
        if (!freopen("build/rejection.log", "w", stderr))
        {
            _exit(2);
        }
        if (fault <= TAMPER)
        {
            int n = fault == EVEN ? 14 : fault == SHORT ? 11 : fault == BOUND ? 13 : 25;
            fixture(fault, n, 2, false);
        }
        else
        {
            edited_copy(fault);
        }
        _exit(0);
    }
    int status;
    BUSTER_CHECK(waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 1);
    FILE* rejection = source("build/rejection.log");
    char reason[512];
    const char* where = fault <= TAMPER ? "samples.h:" : fault >= TOKENS ? "stages.c:" : "cold.c:";
    BUSTER_CHECK(line(rejection, reason) && strstr(reason, where));
    fclose(rejection);
}

static void reader_cases(void)
{
    Cell c = fixture(NONE, 25, 2, false);
    BUSTER_CHECK(c.rounds == 25 && c.self[3][1] == 1000 && c.other[3][1] == 5007 && !c.spread && c.ratio == 1);
    c = fixture(NONE, 13, 2, false);
    BUSTER_CHECK(c.rounds == 13 && c.base13 == 1000 && c.self[3][0] == 1000);
    c = fixture(NONE, 25, 4, false);
    BUSTER_CHECK(c.self[3][3] == 1000 && c.other[3][3] == 5015);
    c = fixture(NONE, 31, 4, true);
    BUSTER_CHECK(c.rounds == 31 && c.self[1][3] == 1000 && c.other[1][3] == 5007);
    c = fixture(LONG_TAIL, 25, 2, false);
    BUSTER_CHECK(c.base13 == 1000 && c.self[0][1] == 1010);
    c = fixture(SLOW_FILE, 25, 2, false);
    BUSTER_CHECK(fabs(c.spread - 0.2) < 1e-12 && fabs(c.ratio - 4000.0 / 4200) < 1e-12);
    for (int p = 0; p < PADS; p += 1)
    {
        panel[0].cell[0][p] = c;
    }
    Estimate e = estimate(0, 1, 0);
    BUSTER_CHECK(fabs(exp(e.log_time[TRIM]) - 1000) < 1e-8 && fabs(exp(e.log_time[SELF]) - 1050) < 1e-8);
    for (int test = LOST; test <= SUM; test += 1)
    {
        expect_failure((Fault)test);
    }
}

static void decision_cases(void)
{
    double boundary = log(101) - log(100);
    double over = log(1.015);
    BUSTER_CHECK(!crossing(boundary, over) && !crossing(over, boundary));
    BUSTER_CHECK(!crossing(over, 0) && !crossing(0, over));
    // A +1.5% change in one of eight equal workloads is invisible in their sum.
    BUSTER_CHECK((7 + exp(over)) / 8 < 1.01 && crossing(over, over));
    int run = streak(0, true, true);
    BUSTER_CHECK(run == 1 && streak(run, false, true) == 0 && streak(run, true, false) == 1);
    BUSTER_CHECK(streak(run, true, true) == 2);
    run = 0;
    for (int t = 1; t <= 8; t += 1)
    {
        double fixed = t * log1p(0.0025);
        run = streak(run, crossing(fixed, fixed), true);
        BUSTER_CHECK(run == (t < 4 ? 0 : t - 3));
    }
}

// In the three-vector null only one signed anchor can trigger a false
// crossing. Conditional on it, one of six signed draws crosses (raddbg).
// Independent recurrence for the probability of a run of length k.
static double exact_null(int k, int horizon)
{
    double p[3] = { 1, 0, 0 };
    for (int i = 0; i < horizon; i += 1)
    {
        double zero = (p[0] + p[1] + p[2]) * 5 / 6;
        for (int j = k - 1; j > 0; j -= 1)
        {
            p[j] = p[j - 1] / 6;
        }
        p[0] = zero;
    }
    return (1 - p[0] - p[1] - p[2]) / 6;
}

static void calibration_cases(void)
{
    char buf[512], noise[16], target[16], median[8];
    FILE* f = source("build/calibration.tsv");
    int rows = 0;
    BUSTER_CHECK(line(f, buf));
    while (line(f, buf))
    {
        int n, trials, one, two, three;
        double jump, step, common;
        BUSTER_CHECK(sscanf(buf, "%15s %d %lf %lf %lf %15s %d %d %d %7s %d",
                            noise, &n, &jump, &step, &common, target, &trials, &one, &two, median, &three) == 11);
        BUSTER_CHECK(trials == 20000 && trials >= one && one >= two && two >= three && three >= 0);
        if (!strcmp(noise, "repeat") && !strcmp(target, "any") && !common)
        {
            int observed[] = { one, two, three };
            for (int j = 0; j < 3; j += 1)
            {
                BUSTER_CHECK(fabs((double)observed[j] / trials - exact_null(j + 1, n)) < 0.01);
            }
            rows += 1;
        }
        if (!strcmp(noise, "repeat") && !jump && !step && !common && strcmp(target, "any") && strcmp(target, "raddbg"))
        {
            BUSTER_CHECK(one == 0);
        }
    }
    BUSTER_CHECK(rows == 2);
    fclose(f);
}

int main(void)
{
    read_history();
    reader_cases();
    decision_cases();
    calibration_cases();
    puts("Synthetic receipts, rejection cases, threshold, persistence and null calibration passed.");
    return 0;
}
