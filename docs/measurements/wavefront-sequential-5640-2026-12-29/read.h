// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Strict offline reader for the frozen sweep and planted receipts. Slot j
// denotes one file. Only state=self enters a decision. Charge both states.
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUSTER_LIMIT 1.01
#define BUSTER_COUNT(a) (int)(sizeof(a) / sizeof((a)[0]))
static const char *names[] = { "sqlite3", "shell", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };
static const char *labels[] = { "main", "head", "head-again", "main-again" };
static const char *source;

static void require(int ok, const char *why)
{
    if (!ok)
    {
        fprintf(stderr, "%s: %s\n", source, why);
        exit(1);
    }
}

static FILE *open_file(const char *file, const char *mode)
{
    FILE *f = fopen(file, mode);
    if (!f)
    {
        perror(file);
        exit(1);
    }
    return f;
}

typedef struct Raw Raw;
struct Raw
{
    int n;
    int copies;
    uint64_t first[16];
    uint64_t warm[16];
    uint64_t wall[16][25][2];
};

static int inner(int j)
{
    return j % 4 == 1 || j % 4 == 2;
}

static int read_raw(FILE *f, Raw *r, const char *stamp, int copies)
{
    *r = (Raw){ .copies = copies };
    char line[512];
    int files = 4 * copies;
    int row = 0;
    int done = 0;
    int ok = 1;
    while (ok && fgets(line, sizeof(line), f))
    {
        int j = row < files ? row : (row - files) / 2 % files;
        int slot = (row - files) % (2 * files);
        int round = (row - files) / (2 * files);
        unsigned long long ns = 0;
        int copy = -1;
        int end = 0;
        char arm[48];
        ok = !done && strchr(line, '\n') != NULL && !strstr(line, "=-");
        if (row < files)
        {
            ok = ok && sscanf(line, "first label=%47s wall_ns=%llu faults=%*u copy=%d%n", arm, &ns, &copy, &end) == 3;
            r->first[j] = ns;
        }
        else if (strncmp(line, stamp, strlen(stamp)) == 0)
        {
            r->n = round - 1;
            char expected[256];
            snprintf(expected, sizeof(expected), "%s rounds=%d\n", stamp, r->n);
            done = slot == 0 && r->n >= 13 && r->n <= 25 && r->n % 2 && !strcmp(line, expected);
            ok = ok && done && (copies == 2 || r->n == 25);
        }
        else
        {
            char type[16], prev[48], state[16];
            int a, b, p;
            int k = (j + files - !(slot % 2)) % files;
            ok = ok && round <= 25 &&
                 sscanf(line, "%15s round=%d slot=%d label=%47s prev=%47s state=%15s wall_ns=%llu faults=%*u rss_kb=%*u copy=%d prev_copy=%d%n",
                        type, &a, &b, arm, prev, state, &ns, &copy, &p, &end) == 9 &&
                 !strcmp(type, round ? "sample" : "warmup") && a == round && b == slot &&
                 !strcmp(prev, labels[k % 4]) && p == k / 4 && !strcmp(state, slot % 2 ? "self" : "other");
            if (ok && round)
            {
                r->wall[j][round - 1][slot % 2] = ns;
            }
            else if (ok)
            {
                r->warm[j] += ns;
            }
        }
        if (!done)
        {
            ok = ok && ns > 0 && ns < 100000000000ULL && copy == j / 4 && !strcmp(arm, labels[j % 4]) && !strcmp(line + end, "\n");
        }
        ++row;
    }
    return ok && done && feof(f) && !ferror(f);
}

typedef struct Sum Sum;
struct Sum
{
    double low;
    double mid;
    double high;
    double sec;
};

typedef struct View View;
struct View
{
    Sum x[26][2];
};

typedef struct Cell Cell;
struct Cell
{
    View ab;
    View split[2];
    View quartet[2];
    double medians[8][14];
    double other;
    double control;
    double spread;
    uint64_t first;
    uint64_t warm;
    uint64_t samples;
    int n;
};

static void insert(uint64_t *a, int i, uint64_t value)
{
    while (i > 0 && a[i - 1] > value)
    {
        a[i] = a[i - 1];
        --i;
    }
    a[i] = value;
}

static void accumulate(Sum *s, int n, const uint64_t *a, uint64_t cost)
{
    s->sec += (double)cost * 1e-9;
    s->mid += (double)a[n / 2]; // Read only at odd looks.
    if (n >= 13)
    {
        s->low += (double)a[n - 13];
        s->high += (double)a[12];
    }
}

static void summarize(Cell *cell, const Raw *r)
{
    *cell = (Cell){ .n = r->n };
    double other[2] = { 0 };
    double med[4] = { 0 };
    double slow = 0;
    double fast = INFINITY;
    for (int j = 0; j < 4 * r->copies; ++j)
    {
        uint64_t self[25], prev[25];
        int build = inner(j);
        uint64_t cost = r->first[j] + r->warm[j];
        // The four files from one build, in time order, get A B B A.
        int middle = j % 8 >= 2 && j % 8 <= 5;
        cell->split[build].x[0][middle].sec += cost * 1e-9;
        cell->first += r->first[j];
        cell->warm += r->warm[j];
        for (int i = 0; i < r->n; ++i)
        {
            insert(self, i, r->wall[j][i][1]);
            if (i < 13 && j < 8)
            {
                cell->medians[j][i + 1] = self[i / 2];
            }
            insert(prev, i, r->wall[j][i][0]);
            uint64_t ns = r->wall[j][i][0] + r->wall[j][i][1];
            cell->samples += ns;
            cost += ns;
            accumulate(&cell->ab.x[i + 1][build], i + 1, self, cost);
            accumulate(&cell->quartet[j / 4 % 2].x[i + 1][build], i + 1, self, cost);
            accumulate(&cell->split[build].x[i + 1][middle], i + 1, self, cost);
        }
        double t = (double)self[r->n / 2];
        med[j % 4] += t;
        if (!build)
        {
            slow = fmax(slow, t);
            fast = fmin(fast, t);
        }
        other[build] += (double)prev[r->n / 2];
    }
    cell->other = other[1] / other[0];
    cell->control = med[3] / med[0];
    cell->spread = slow / fast - 1;
}

typedef struct Path Path;
struct Path
{
    const View *a;
    const View *b;
    int flip;
    int flip_b;
};

static Sum total(Path path, int n, int side)
{
    Sum s = path.a->x[n][side ^ path.flip];
    if (path.b)
    {
        const Sum t = path.b->x[n][side ^ path.flip_b];
        s.low += t.low;
        s.mid += t.mid;
        s.high += t.high;
        s.sec += t.sec;
    }
    return s;
}

typedef struct Decision Decision;
struct Decision
{
    int over;
    int today;
    int exact;
    int margin;
    int odd;
    double ratio;
    double lo;
    double hi;
    double today_s;
    double exact_s;
    double margin_s;
    double odd_s;
};

static int clear(double lo, double mid, double hi)
{
    return hi < BUSTER_LIMIT - .0025 && hi - mid <= .005 && mid - lo <= .005;
}

// Exact mode preserves the side of 1.01, including the decision to trigger a
// retest. Margin mode keeps today's guard but drops the precision constraint.
static Decision decide(Path path, double theta, int retry, int available)
{
    Decision d = { 0 };
    for (int n = 13; n <= available; ++n)
    {
        Sum a = total(path, n, 0);
        Sum b = total(path, n, 1);
        double lo = (theta * b.low) / a.high;
        double hi = (theta * b.high) / a.low;
        double mid = (theta * b.mid) / a.mid;
        double seconds = a.sec + theta * b.sec;
        int forced = hi <= BUSTER_LIMIT || lo > BUSTER_LIMIT;
        if (!d.exact && forced)
        {
            d.exact = n;
            d.exact_s = seconds;
            d.lo = lo;
            d.hi = hi;
            d.over = lo > BUSTER_LIMIT;
        }
        if (!d.odd && forced && n % 2)
        {
            d.odd = n;
            d.odd_s = seconds;
        }
        if (!d.margin && (n == 25 || (!retry && n % 2 && hi < BUSTER_LIMIT - .0025)))
        {
            d.margin = n;
            d.margin_s = seconds;
        }
        if (n == 25 || (!retry && n % 2 && clear(lo, mid, hi)))
        {
            d.today = n;
            d.today_s = seconds;
            d.ratio = mid;
            break;
        }
    }
    require(d.today && d.exact && d.margin && d.odd && d.over == (d.ratio > BUSTER_LIMIT), "unresolved or changed decision");
    return d;
}

static double ratio(const View *v, int n)
{
    return v->x[n][1].mid / v->x[n][0].mid;
}

static Cell load_cell(const char *file, const char *stamp, int copies)
{
    source = file;
    FILE *f = open_file(file, "r");
    Raw r;
    require(read_raw(f, &r, stamp, copies), "invalid identity, slot, predecessor, cost or length");
    fclose(f);
    Cell cell;
    summarize(&cell, &r);
    const Sum *s = cell.ab.x[cell.n];
    require(cell.n == 25 || clear(s[1].low / s[0].high, ratio(&cell.ab, cell.n), s[1].high / s[0].low), "unjustified short receipt");
    return cell;
}
