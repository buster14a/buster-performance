// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// One invocation per pinned manifest, after comparing all three production readers.
// Only whole reports can supply templates. Clocks or a zero exit never authorize one.
#include "table.h"

typedef struct Cell Cell;
struct Cell
{
    char name[64];
    int index;
    Tick process;
    Tick begin;
    Tick end;
    double estimate;
};

typedef struct Hold Hold;
struct Hold
{
    int first;
    int limit;
    Tick verify;
    Tick held;
};

static Cell cells[BUSTER_CELLS];
static Hold holds[BUSTER_TURNS];
static int ncell;
static int nturn;
static int corpora;
static int repeats;
static int shortened;
static int result = -1;
static const char* driver;
static const char* id;
static Tick admitted = -1;
static Tick to_entry;
static Tick queued;
static Tick marked;

static void read_index(void)
{
    Table t;
    FILE* file = open_table(&t, "base.tsv");
    while (next_row(&t, file))
    {
        char** f = t.f;
        BUSTER_CHECK(result < 0 && t.n >= 2 && same(f[1], id));
        if (same(f[0], "cell"))
        {
            BUSTER_CHECK(t.n == 11 && ncell < BUSTER_CELLS);
            Cell* c = &cells[ncell];
            c->index = count(f[2], BUSTER_CELLS - 1);
            BUSTER_CHECK(!ncell || c->index > cells[ncell - 1].index);
            BUSTER_CHECK(strlen(f[3]) < sizeof(c->name));
            strcpy(c->name, f[3]);
            const int rounds = count(f[4], 25);
            const bool again = strstr(c->name, "-again") != NULL;
            BUSTER_CHECK(rounds >= 13 && rounds % 2 == 1 && (!again || rounds == 25));
            BUSTER_CHECK(count(f[5], 4) == (again ? 4 : 2));
            repeats += again;
            shortened += rounds < 25;
            c->process = number(f[6]) + number(f[7]) + number(f[8]);
            char* end;
            c->estimate = strtod(f[9], &end);
            BUSTER_CHECK(!*end && isfinite(c->estimate) && c->estimate >= 0 && c->process > 0);
            ncell++;
        }
        else
        {
            BUSTER_CHECK(same(f[0], "manifest") && t.n == 14 && hex_id(f[2], 40) && hex_id(f[3], 40));
            BUSTER_CHECK(same(f[4], "buster-opt") || same(f[4], "buster-cc"));
            driver = same(f[4], "buster-opt") ? "opt" : "cc";
            corpora = count(f[5], 8);
            result = count(f[6], 3);
            BUSTER_CHECK(corpora && result != 2 && ncell == count(f[7], BUSTER_CELLS));
            BUSTER_CHECK(shortened == count(f[8], 64) && repeats == count(f[9], 64));
        }
    }
    BUSTER_CHECK(result >= 0);
    if (result != 3)
    {
        BUSTER_CHECK(ncell == 8 * corpora + repeats);
        for (int i = 0; i < ncell; i++)
        {
            BUSTER_CHECK(i < 8 * corpora ? cells[i].index == i : cells[i].index >= 8 * corpora && cells[i].index < 16 * corpora);
        }
    }
}

// Use the reported held time as the total. Centisecond components round
// independently. Spread the residual (including reading) across this turn,
// leaving every measured first run, warm-up and sample in its original cell.
static void logged(void)
{
    Table t;
    FILE* file = open_table(&t, "log.tsv");
    int first = 0;
    int next = 0;
    bool done = false;
    Tick process = 0;
    while (next_row(&t, file))
    {
        char** f = t.f;
        BUSTER_CHECK(!done);
        if (same(f[0], "admit"))
        {
            BUSTER_CHECK(t.row == 1 && t.n == 2);
            admitted = count(f[1], 60480000) * 10 * BUSTER_MS;
        }
        else if (same(f[0], "cell"))
        {
            BUSTER_CHECK(t.n == 2 && next < ncell && same(cells[next].name, f[1]));
            process += cells[next++].process;
        }
        else if (same(f[0], "hold"))
        {
            BUSTER_CHECK(t.n == 6 && nturn < BUSTER_TURNS && next > first && count(f[3], BUSTER_CELLS) == next - first);
            Hold* h = &holds[nturn++];
            h->first = first;
            h->limit = next;
            h->held = count(f[1], 60480000) * 10 * BUSTER_MS;
            h->verify = count(f[4], 60480000) * 10 * BUSTER_MS;
            Tick residual = h->held - h->verify - process;
            Tick cursor = h->verify;
            BUSTER_CHECK(residual >= 0);
            for (int i = first; i < next; i++)
            {
                const Tick share = residual / (next - i);
                cells[i].begin = cursor;
                cursor += cells[i].process + share;
                cells[i].end = cursor;
                residual -= share;
            }
            BUSTER_CHECK(cursor == h->held);
            process = 0;
            first = next;
        }
        else
        {
            done = same(f[0], "done");
            BUSTER_CHECK(t.n == 1 && (done || same(f[0], "wait")));
        }
    }
    BUSTER_CHECK(admitted >= 0 && done && first == ncell && next == ncell);
}

// turns.c has validated the full event grammar independently for each stream.
// Bind the exact cell indices back to the reader. A partial admission-only
// observation stays censored and contributes neither service nor a verdict.
static void clocked(void)
{
    Table t;
    FILE* file = open_table(&t, "clocks.tsv");
    int next = 0;
    int first = 0;
    Tick request = 0;
    Tick entry = 0;
    Tick verified = 0;
    char run[17] = { 0 };
    while (next_row(&t, file))
    {
        char** f = t.f;
        BUSTER_CHECK(t.n == 8 && same(f[0], "sweep-clock-v1") && same(f[1], id) && strlen(f[2]) == 25);
        if (t.row == 1)
        {
            BUSTER_CHECK(same(f[3], "start"));
            memcpy(run, f[2], 16);
        }
        BUSTER_CHECK(!strncmp(f[2], run, 16) && same(f[7], "0"));
        const Tick a = number(f[4]);
        const Tick b = number(f[5]);
        const char* event = f[3];
        if (same(event, "queue"))
        {
            queued = a;
        }
        else if (same(event, "admit"))
        {
            admitted = b - a;
        }
        else if (same(event, "request"))
        {
            request = a;
        }
        else if (same(event, "entry"))
        {
            entry = a;
            to_entry += entry - request;
        }
        else if (same(event, "verify"))
        {
            verified = b - a;
        }
        else if (same(event, "cell"))
        {
            BUSTER_CHECK(next < ncell && count(f[6], 127) == cells[next].index);
            cells[next].begin = a - entry;
            cells[next].end = b - entry;
            BUSTER_CHECK(b - a >= cells[next].process);
            next++;
        }
        else if (same(event, "held"))
        {
            BUSTER_CHECK(nturn < BUSTER_TURNS && first < next && count(f[6], BUSTER_CELLS) == next - first);
            holds[nturn++] = (Hold){
                .first = first,
                .limit = next,
                .verify = verified,
                .held = b - a,
            };
            first = next;
        }
        else if (same(event, "superseded"))
        {
            marked = a;
        }
    }
    BUSTER_CHECK(next == ncell && first == next && queued);
    BUSTER_CHECK(result == 3 ? t.row == 3 && marked > queued && admitted == -1 && !nturn : !marked && admitted >= 0);
}

// Audit only. A candidate never repacks, even if a rounded boundary is ambiguous.
static void emit(const char* group, bool clock)
{
    Tick total = 0;
    Tick maximum = 0;
    int different = 0;
    int long_turns = 0;
    for (int i = 0; i < nturn; i++)
    {
        const Hold h = holds[i];
        total += h.held;
        maximum = larger(maximum, h.held);
        long_turns += h.held > 120 * BUSTER_S;
        Tick longest = 0;
        for (int j = h.first; j < h.limit; j++)
        {
            const Cell c = cells[j];
            longest = larger(longest, c.end - c.begin);
            if (j + 1 < ncell)
            {
                const bool last = j + 1 == h.limit;
                const Tick spent = last ? h.held : cells[j + 1].begin;
                const double estimate = cells[j + 1].estimate;
                const bool release = (double)spent + (estimate > 0 ? estimate : (double)longest) >= 100 * BUSTER_S;
                different += release != last;
            }
        }
        printf("%s\t%s\t%s\t%d\t%d\t%d\t%" PRId64 "\t%" PRId64 "\t%d", id, group, driver, corpora, result, i + 1, h.verify, h.held, h.limit - h.first);
        for (int j = h.first; j < h.limit; j++)
        {
            printf("\t%d\t%" PRId64 "\t%" PRId64, cells[j].index, cells[j].begin, cells[j].end);
        }
        puts("");
    }
    const double wait = clock && nturn ? seconds(to_entry) : -1;
    const double marker = marked ? seconds(marked - queued) : -1;
    fprintf(stderr, "%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%.9f\t%.9f\t%d\t%d\t%.9f\t%.9f\t%.9f\n",
            id, group, driver, corpora, result, ncell, shortened, repeats, nturn, seconds(total), seconds(maximum), long_turns, different,
            admitted < 0 ? -1 : seconds(admitted), wait, marker);
}

int main(int argc, char** argv)
{
    BUSTER_CHECK(argc == 3 && hex_id(argv[1], 16));
    id = argv[1];
    read_index();
    const bool clock = same(argv[2], "late") || same(argv[2], "controls");
    if (clock)
    {
        clocked();
    }
    else if (result != 3)
    {
        logged();
    }
    emit(argv[2], clock);
    BUSTER_CHECK(fflush(stdout) == 0 && fflush(stderr) == 0);
    return 0;
}
