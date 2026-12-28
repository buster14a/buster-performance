// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Historical order and bounded waits, Dec 27 only. Input tables were regenerated
// by rebuild.sh. Conditional markers below never become observed owner intent.
#include "table.h"

#define BUSTER_WINDOW 133
#define BUSTER_TARGET "49de802e9c4b0725"

typedef struct Window Window;
struct Window
{
    char id[17];
    Tick start;
    Tick end;
    Tick inner;
    Tick first;
    Tick last;
    Tick first_receipt;
    Tick attempted;
    Tick wait[2];
    int receipts;
    bool sweep;
    bool known;
    bool whole;
};

static Window windows[BUSTER_WINDOW + 1];
static Tick recorded;

static Tick stamp(const char* s)
{
    char* end;
    const double n = strtod(s, &end);
    BUSTER_CHECK(!*end && isfinite(n) && n >= -1 && n <= 6120);
    return llround(n * BUSTER_S);
}

static void load(void)
{
    Table t;
    FILE* file = open_table(&t, "holds.tsv");
    BUSTER_CHECK(next_row(&t, file) && t.n == 30);
    int i = 0;
    while (next_row(&t, file))
    {
        char** f = t.f;
        i++;
        BUSTER_CHECK(t.n == 30 && count(f[0], BUSTER_WINDOW) == i && (same(f[2], "-") || hex_id(f[2], 16)));
        Window* w = &windows[i];
        strcpy(w->id, f[2]);
        w->sweep = !same(w->id, "-");
        w->start = stamp(f[4]);
        w->end = stamp(f[5]);
        recorded += w->sweep ? w->end - w->start : 0;
        w->whole = count(f[12], 1);
        w->known = same(f[14], "blocked") || same(f[14], "direct");
        w->attempted = stamp(f[18]);
        w->wait[0] = stamp(f[23]);
        w->wait[1] = stamp(f[24]);
        BUSTER_CHECK(w->start >= windows[i - 1].end && w->end > w->start);
        BUSTER_CHECK(!w->known || (w->wait[0] >= 0 && w->wait[1] >= w->wait[0]));
    }
    BUSTER_CHECK(i == BUSTER_WINDOW && windows[i].end == 6120 * BUSTER_S);
    file = open_table(&t, "events.tsv");
    BUSTER_CHECK(next_row(&t, file) && t.n == 7);
    int receipts = 0;
    while (next_row(&t, file))
    {
        BUSTER_CHECK(t.n == 7);
        Window* w = &windows[count(t.f[4], BUSTER_WINDOW)];
        BUSTER_CHECK(same(t.f[2], w->id));
        if (same(t.f[1], "r"))
        {
            w->last = stamp(t.f[0]);
            if (!w->receipts)
            {
                w->first_receipt = w->last;
            }
            w->receipts++;
            receipts++;
        }
        else if (!w->first)
        {
            w->first = stamp(t.f[0]);
        }
    }
    BUSTER_CHECK(receipts == 214);
    file = open_table(&t, "accounts.tsv");
    BUSTER_CHECK(next_row(&t, file) && t.n == 16);
    int last = 0;
    while (next_row(&t, file))
    {
        BUSTER_CHECK(t.n == 16);
        const int turn = count(t.f[0], BUSTER_WINDOW);
        Window* w = &windows[turn];
        BUSTER_CHECK(same(w->id, t.f[1]) && last < turn && w->receipts == count(t.f[8], 64));
        w->inner = stamp(t.f[10]);
        BUSTER_CHECK(w->inner >= 0 && w->inner <= w->end - w->start);
        last = turn;
    }
}

static int order(const void* a, const void* b)
{
    const Tick x = *(const Tick*)a;
    const Tick y = *(const Tick*)b;
    return (x > y) - (x < y);
}

static void replay(const char* scenario, Tick marker, bool stop, int endpoint)
{
    Tick waits[BUSTER_WINDOW];
    Tick gain = 0;
    Tick service = 0;
    Tick stale = 0;
    Tick saved = 0;
    Tick previous = 0;
    int n = 0;
    int served = 0;
    int over = 0;
    int receipts = 0;
    for (int i = 1; i <= BUSTER_WINDOW; i++)
    {
        const Window w = windows[i];
        const Tick length = w.end - w.start;
        Tick cut = 0;
        int kept = w.receipts;
        const bool marked = marker && same(w.id, BUSTER_TARGET) && w.end > marker;
        if (stop && marked)
        {
            if (i > 43)
            {
                // A later request would never have been submitted.
                cut = length;
                kept = 0;
            }
            else if (marker < w.start)
            {
                // Already queued. Retain all wrapper time, including settling.
                BUSTER_CHECK(i == 43 && marker > w.attempted);
                cut = w.inner;
                kept = 0;
            }
            else
            {
                // Keep through the first rename and retain the original release tail.
                BUSTER_CHECK(i == 43 && marker > w.first && marker < w.first_receipt && w.last <= w.end);
                cut = w.last - w.first_receipt;
                kept = 1;
            }
        }
        if (marked)
        {
            stale += w.end - larger(marker, w.start) - cut;
        }
        saved += cut;
        if (cut == length)
        {
            gain += cut;
            continue;
        }
        // Fixed attempts and gaps. Unknown joins stop propagation. Never
        // advance a served call more than its modeled machine wait.
        gain = w.known ? smaller(gain, w.wait[endpoint]) : 0;
        BUSTER_CHECK(previous <= w.start - gain && cut >= 0 && cut < length);
        previous = w.end - gain - cut;
        if (w.sweep)
        {
            served++;
            receipts += kept;
            service += length - cut;
            over += w.whole && length - cut > 120 * BUSTER_S;
            if (w.known)
            {
                waits[n++] = w.wait[endpoint] - gain;
            }
        }
        gain += cut;
    }
    qsort(waits, (size_t)n, sizeof(*waits), order);
    BUSTER_CHECK(n && stale >= 0 && service + saved == recorded);
    // Keep the observed window closed. Never backfill from later reports.
    Table t;
    FILE* file = open_table(&t, "evidence.tsv");
    BUSTER_CHECK(next_row(&t, file) && t.n == 37);
    int good = 0;
    int controls = 0;
    int total_turns = 0;
    while (next_row(&t, file))
    {
        char** f = t.f;
        BUSTER_CHECK(t.n == 37);
        if (same(f[4], "1") && !(marker && same(f[0], BUSTER_TARGET)))
        {
            BUSTER_CHECK(same(f[3], "0") && number(f[19]) == 64 + number(f[22]) && stamp(f[23]) > 0);
            good++;
            controls += count(f[2], 1);
            total_turns += count(f[11], 128);
        }
    }
    BUSTER_CHECK(good == 4 - !!marker && controls == 2);
    printf("%s\t%s\t%s\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\t%d\t%.6f\t%.6f\t%.6f\t%d\t%.6f\t%.6f\t%.6f\n",
           scenario, stop ? "retire" : "continue", endpoint ? "upper" : "lower", served, n, receipts,
           seconds(waits[(50 * n - 1) / 100]), seconds(waits[(95 * n - 1) / 100]), seconds(waits[n - 1]), over,
           seconds(service), seconds(stale), seconds(saved), good, good / 1.7, (good - controls) / 1.7, (double)total_turns / good);
}

int main(void)
{
    load();
    const Window w = windows[43];
    puts("scenario\tpolicy\twait_input\tsweep_calls\tknown\tpublished\tp50_s\tp95_s\toldest_s\tgt120\tsweep_s\tpost_marker_s\tavoided_s\twanted_with_controls\twith_controls_h\twithout_controls_h\tturns_per_wanted");
    for (int endpoint = 0; endpoint < 2; endpoint++)
    {
        replay("observed", 0, false, endpoint);
        for (int stop = 0; stop < 2; stop++)
        {
            replay("if_waiting", 1779120 * BUSTER_MS, stop, endpoint);
            replay("if_mid_cell", (w.first + w.first_receipt) / 2, stop, endpoint);
        }
    }
    BUSTER_CHECK(!fflush(stdout));
    return 0;
}
