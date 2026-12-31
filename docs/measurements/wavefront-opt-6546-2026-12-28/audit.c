// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Offline arithmetic and manifest cross-checks for this recording. Run from its root.
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint64_t U;
typedef struct Reader Reader;
struct Reader
{
    const char* path;
    FILE* file;
    unsigned count;
    char line[2048];
    char* fields[48];
};

static void check(bool ok, const Reader* rd)
{
    if (!ok)
    {
        fprintf(stderr, "mismatch at %s line %u\n", rd->path, rd->count);
        exit(1);
    }
}

static void row(Reader* rd, unsigned n)
{
    rd->count += 1u;
    check(fgets(rd->line, sizeof(rd->line), rd->file) && strchr(rd->line, '\n'), rd);
    unsigned i = 0u;
    for (char* p = strtok(rd->line, " \t\n"); p; p = strtok(NULL, " \t\n"))
    {
        check(i < n && i < 48u, rd);
        rd->fields[i++] = p;
    }
    check(i == n, rd);
}

static void open_table(Reader* rd, const char* path, unsigned header)
{
    rd->path = path;
    rd->file = fopen(path, "r");
    rd->count = 0u;
    check(rd->file != NULL, rd);
    if (header)
    {
        row(rd, header);
    }
}

static void finish(Reader* rd)
{
    check(fgetc(rd->file) == EOF && !ferror(rd->file) && fclose(rd->file) == 0, rd);
}

static U number(const Reader* rd, unsigned col)
{
    errno = 0;
    char* end = NULL;
    const U value = strtoull(rd->fields[col], &end, 10);
    check(!errno && !*end && *rd->fields[col] != '-', rd);
    return value;
}

static bool is(const Reader* rd, unsigned col, const char* s)
{
    return strcmp(rd->fields[col], s) == 0;
}

static const char* const group[] = { "sqlite3", "shell", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };
static const unsigned units[] = { 1u, 1u, 33u, 1336u, 220u, 1u, 1u, 1u };
static const char* const arm[] = { "base", "head" };
static U sum[8][2][29];
static U batch[8][2];
static U reached[8][2][34];
static U reached_merged[8][2][34];

static unsigned corpus(const Reader* rd)
{
    unsigned i = 0u;
    while (i < 8u && !is(rd, 0u, group[i]))
    {
        i += 1u;
    }
    check(i < 8u, rd);
    return i;
}

static void inputs(void)
{
    Reader names, data, totals, outliers;
    open_table(&outliers, "checks/outliers.tsv", 5u);
    open_table(&names, "inputs.tsv", 0u);
    open_table(&data, "units.tsv", 29u);
    open_table(&totals, "totals.tsv", 31u);
    U grand[2][29] = { 0 };
    unsigned higher = 0u;
    for (unsigned c = 0u; c < 8u; c += 1u)
    {
        for (unsigned u = 0u; u < units[c]; u += 1u)
        {
            char key[128];
            snprintf(key, sizeof(key), "%s-%04u", group[c], u);
            row(&names, 2u);
            check(is(&names, 0u, key), &names);
            U fresh = 0u;
            for (unsigned a = 0u; a < 2u; a += 1u)
            {
                row(&data, 29u);
                check(is(&data, 0u, key) && is(&data, 1u, arm[a]), &data);
                if (a && number(&data, 2u) > fresh)
                {
                    higher += 1u;
                    unsigned above = 0u;
                    for (unsigned pass = 0u; pass < 8u; ++pass)
                    {
                        row(&outliers, 5u);
                        check(is(&outliers, 0u, key) && is(&outliers, 1u, names.fields[1]) &&
                              number(&outliers, 2u) == pass, &outliers);
                        if (pass == 0u)
                        {
                            check(number(&outliers, 3u) == fresh && number(&outliers, 4u) == number(&data, 2u), &outliers);
                        }
                        else
                        {
                            above += number(&outliers, 4u) > number(&outliers, 3u);
                        }
                    }
                    printf("%-14s higher on %u of 7 repeats\n", key, above);
                }
                fresh = number(&data, 2u);
                for (unsigned j = 2u; j < 29u; j += 1u)
                {
                    const U value = number(&data, j);
                    sum[c][a][j] += value;
                    grand[a][j] += value;
                    check(!(a && j >= 3u && j <= 11u && value), &data);
                }
            }
        }
        for (unsigned a = 0u; a < 2u; a += 1u)
        {
            row(&totals, 31u);
            check(corpus(&totals) == c && is(&totals, 3u, arm[a]) && number(&totals, 1u) == units[c], &totals);
            batch[c][a] = number(&totals, 2u);
            for (unsigned j = 2u; j < 29u; j += 1u)
            {
                check(sum[c][a][j] == number(&totals, j + 2u), &totals);
            }
        }
        check(sum[c][0][19] == sum[c][1][19] && sum[c][0][21] == sum[c][1][21], &totals);
        printf("%-10s %4u units, fresh %+.3f%%, batch %+.3f%%\n", group[c], units[c],
               100.0 * ((double)sum[c][1][2] / sum[c][0][2] - 1.0), 100.0 * ((double)batch[c][1] / batch[c][0] - 1.0));
    }
    finish(&outliers);
    finish(&names);
    finish(&data);
    finish(&totals);
    printf("%u units, %u higher fresh counts\n", names.count, higher);
    printf("removed %" PRIu64 " file visits, %" PRIu64 " tokens in spans, %" PRIu64 " field visits\n",
           grand[0][3], grand[0][4], grand[0][5]);
    for (unsigned a = 0u; a < 2u; a += 1u)
    {
        const U* const g = grand[a];
        printf("%s %" PRIu64 " bodies, %" PRIu64 " tokens, %" PRIu64 " types, %" PRIu64 " signatures, %" PRIu64 " logical bytes\n",
               arm[a], g[19], g[21], g[23], g[24], g[28]);
    }
}

static void work(void)
{
    // Lowering logs are in sorted filename order. The request and body traces
    // follow the input manifest. Check both orders independently.
    static const unsigned order[] = { 4u, 7u, 2u, 3u, 6u, 5u, 1u, 0u };
    U fresh[8] = { 0 }, nt[8] = { 0 }, calls[8] = { 0 }, multi[8] = { 0 };
    U bytes_all = 0, lazy_all = 0, changes = 0, extra = 0, skipped = 0;
    U versions[2] = { 0 }, swaps[2] = { 0 };
    Reader f, b, both, differences;
    open_table(&f, "checks/lowered.tsv", 6u);
    open_table(&b, "checks/lowered-batch.tsv", 6u);
    open_table(&both, "checks/batch-by-unit.tsv", 6u);
    open_table(&differences, "checks/musl-tokens.tsv", 5u);
    for (unsigned i = 0u; i < 8u; ++i)
    {
        const unsigned c = order[i];
        U flags = 0u, carried = 0u, b_carried = 0u;
        for (unsigned u = 0u; u < units[c]; ++u)
        {
            char key[64];
            snprintf(key, sizeof(key), "%s-%04u", group[c], u);
            row(&f, 6u);
            const U n = number(&f, 1u), tokens = number(&f, 2u);
            check(is(&f, 0u, key) && n == number(&f, 5u) && n >= number(&f, 4u) &&
                  (n == 0u) == (tokens == 0u), &f);
            row(&both, 6u);
            check(is(&both, 0u, key) && number(&both, 1u) == n &&
                  number(&both, 4u) == number(&f, 4u) && number(&both, 5u) == n, &both);
            const U batch_tokens = number(&both, 2u);
            nt[c] += batch_tokens;
            b_carried += number(&both, 3u);
            if (tokens != batch_tokens)
            {
                row(&differences, 5u);
                check(c == 3u && number(&differences, 0u) == u + 1u && is(&differences, 1u, key) &&
                      number(&differences, 2u) == tokens && number(&differences, 3u) == batch_tokens &&
                      batch_tokens > tokens && number(&differences, 4u) == batch_tokens - tokens, &differences);
                extra += batch_tokens - tokens;
                changes += 1u;
            }
            skipped += !n;
            fresh[c] += tokens;
            calls[c] += n;
            flags += number(&f, 4u);
            carried += number(&f, 3u);
            multi[c] += number(&f, 4u) > 0u;
        }
        row(&b, 6u);
        check(nt[c] == number(&b, 2u) && b_carried == number(&b, 3u), &b);
        check(corpus(&b) == c && number(&b, 1u) == calls[c] && number(&b, 4u) == flags &&
              number(&b, 5u) == calls[c] && nt[c] > 0u, &b);
        if (c == 3u)
        {
            check(carried == number(&b, 3u) + 42u, &b);
        }
        else
        {
            check(carried == number(&b, 3u) && fresh[c] == nt[c], &b);
        }
    }
    finish(&f);
    finish(&b);
    finish(&both);
    check(extra == nt[3] - fresh[3], &differences);
    finish(&differences);

    Reader w, data, t;
    open_table(&w, "checks/work.tsv", 11u);
    open_table(&t, "checks/tokens.tsv", 15u);
    open_table(&data, "units.tsv", 29u);
    for (unsigned c = 0u; c < 8u; ++c)
    {
        U bytes = 0u, lazy = 0u;
        for (unsigned u = 0u; u < units[c]; ++u)
        {
            row(&t, 15u);
            check(number(&t, 1u) == number(&t, 2u) && number(&t, 3u) == number(&t, 4u) &&
                  number(&t, 5u) == number(&t, 6u) && number(&t, 13u) == number(&t, 14u), &t);
            bytes += number(&t, 1u);
            lazy += number(&t, 13u);
            for (unsigned a = 0u; a < 2u; ++a)
            {
                row(&data, 29u);
                check(is(&data, 0u, t.fields[0]) && is(&data, 1u, arm[a]) && number(&t, 3u+a) == number(&data, 21u) &&
                      number(&t, 11u+a) == number(&data, 22u), &data);
                versions[a] += number(&t, 7u+a);
                swaps[a] += number(&t, 9u+a);
            }
        }
        bytes_all += bytes;
        lazy_all += lazy;
        row(&w, 11u);
        check(corpus(&w) == c && number(&w, 1u) == fresh[c] && number(&w, 2u) == nt[c] &&
              number(&w, 7u) == calls[c] && number(&w, 8u) == multi[c] &&
              number(&w, 9u) == bytes && number(&w, 10u) == lazy, &w);
        for (unsigned a = 0u; a < 2u; ++a)
        {
            char x[64], y[64];
            snprintf(x, sizeof(x), "%.3f", (double)sum[c][a][2] / fresh[c]);
            snprintf(y, sizeof(y), "%.3f", (double)batch[c][a] / nt[c]);
            check(is(&w, 3u+a, x) && is(&w, 5u+a, y), &w);
        }
    }
    finish(&data);
    finish(&w);
    finish(&t);
    check(versions[0] == 40u && versions[1] == 41u && swaps[0] == 4466u && swaps[1] == 4842u, &t);
    printf("Per-file storage matches, %" PRIu64 " optimizer token bytes, %" PRIu64 " frontend lazy tokens\n", bytes_all, lazy_all);
    printf("Normalized counts match, %" PRIu64 " empty sources, %" PRIu64 " musl changes, %" PRIu64 " extra tokens\n",
           skipped, changes, extra);
    printf("Declaration history %" PRIu64 " to %" PRIu64 " versions, %" PRIu64 " to %" PRIu64 " swaps\n",
           versions[0], versions[1], swaps[0], swaps[1]);
}

static void demand(void)
{
    Reader data, ids, lists;
    open_table(&data, "reuse/units.tsv", 34u);
    open_table(&ids, "reuse/names.tsv", 8u);
    open_table(&lists, "reuse/lists.tsv", 14u);
    U names = 0u, ready = 0u, full = 0u, result = 0u, pending = 0u, later = 0u;
    for (unsigned a = 0u; a < 2u; a += 1u)
    {
        for (unsigned c = 0u; c < 8u; c += 1u)
        {
            U* const v = reached[c][a];
            for (unsigned u = 0u; u < units[c]; u += 1u)
            {
                char key[128];
                snprintf(key, sizeof(key), "%s-%04u", group[c], u);
                row(&data, 34u);
                check(is(&data, 0u, key) && is(&data, 1u, arm[a]), &data);
                for (unsigned j = 2u; j < 34u; j += 1u)
                {
                    v[j] += number(&data, j);
                }
            }
            U requests = 0u;
            for (unsigned g = 2u; g < 22u; g += 5u)
            {
                row(&ids, 8u);
                check(corpus(&ids) == c && is(&ids, 1u, arm[a]), &ids);
                for (unsigned j = 0u; j < 5u; j += 1u)
                {
                    check(number(&ids, j + 3u) == v[g + j], &ids);
                }
                check(v[g] >= v[g + 1u] && v[g] >= v[g + 2u] + v[g + 3u], &ids);
                if (a)
                {
                    check(v[g] == reached[c][0][g] && !v[g + 1u] && v[g + 4u] == v[g + 2u], &ids);
                    names += v[g];
                    full += v[g + 2u];
                    result += v[g + 3u];
                    requests += v[g + 4u];
                }
                else
                {
                    ready += v[g + 1u];
                }
            }
            row(&lists, 14u);
            check(corpus(&lists) == c && is(&lists, 1u, arm[a]), &lists);
            for (unsigned j = 2u; j < 14u; j += 1u)
            {
                check(number(&lists, j) == v[20u + j], &lists);
            }
            check(!v[32] && !v[33] && requests == sum[c][a][15] && v[30] == sum[c][a][19], &lists);
            if (a)
            {
                pending += v[26];
                later += v[27];
                check(v[23] == v[24] && v[24] == v[25] + v[27], &lists);
            }
        }
    }
    finish(&data);
    finish(&ids);
    finish(&lists);
    printf("%" PRIu64 " names, %" PRIu64 " initially typed on base, %" PRIu64 " full, %" PRIu64 " results only, %" PRIu64 " neither\n",
           names, ready, full, result, names - full - result);
    printf("%" PRIu64 " pending nonempty lists, %" PRIu64 " read later\n", pending, later);
}

static void headers_and_walk(void)
{
    Reader h;
    open_table(&h, "header-counts.tsv", 29u);
    for (unsigned i = 0u; i < 35u; i += 1u)
    {
        char key[256];
        row(&h, 29u);
        check(is(&h, 1u, "base"), &h);
        snprintf(key, sizeof(key), "%s", h.fields[0]);
        row(&h, 29u);
        check(is(&h, 0u, key) && is(&h, 1u, "head"), &h);
        check(number(&h, 16u) == 2u && number(&h, 23u) == 28u && number(&h, 24u) == 1u, &h);
    }
    finish(&h);
    puts("35 unused-header controls, each 28 types, 1 signature and 2 field requests");
    Reader m, slots;
    open_table(&m, "prefill/counts.tsv", 8u);
    open_table(&slots, "prefill/slots.tsv", 6u);
    unsigned seen = 0u;
    for (unsigned i = 0u; i < 8u; i += 1u)
    {
        row(&m, 8u);
        const unsigned c = corpus(&m);
        check(number(&m, 1u) == batch[c][1] && (seen & (1u << c)) == 0u, &m);
        seen |= 1u << c;
        U scanned = 0u, eligible = 0u, deferred = 0u;
        for (unsigned u = 0u; u < units[c]; u += 1u)
        {
            row(&slots, 6u);
            check(corpus(&slots) == c && number(&slots, 1u) == u, &slots);
            scanned += number(&slots, 2u);
            eligible += number(&slots, 3u);
            deferred += number(&slots, 4u);
        }
        U all = 0u;
        for (unsigned j = 2u; j < 22u; j += 5u)
        {
            all += reached[c][1][j];
        }
        check(scanned >= all && eligible + deferred == all, &slots);
        printf("%-10s %" PRIu64 " slots, %" PRIu64 " eligible, all minus no fill %+" PRId64 "\n",
               group[c], scanned, eligible, (int64_t)number(&m, 7u) - (int64_t)number(&m, 2u));
    }
    finish(&m);
    finish(&slots);
}

// Arguments are string literals so Readers own a stable path for diagnostics.
#define POST_MERGE(run, suffix) ((run) == 3 ? "frontend/" suffix : \
                                  (run) == 2 ? "merged/final/" suffix : "merged/" suffix)
#define RUN_FILE(run, suffix, first) ((run) ? POST_MERGE(run, suffix) : (first))
static void caches(unsigned run)
{
    Reader runs, changes;
    open_table(&runs, RUN_FILE(run, "cache/runs.tsv", "cache/runs.tsv"), 7u);
    open_table(&changes, RUN_FILE(run, "cache/changes.tsv", "cache/changes.tsv"), 5u);
    unsigned seen = 0u;
    for (unsigned i = 0u; i < 8u; i += 1u)
    {
        U totals[2][4] = { 0 };
        unsigned c = 0u;
        for (unsigned j = 0u; j < 6u; j += 1u)
        {
            row(&runs, 7u);
            c = j == 0u ? corpus(&runs) : c;
            check(corpus(&runs) == c && is(&runs, 1u, arm[j / 3u]) && number(&runs, 2u) == j % 3u + 1u, &runs);
            for (unsigned k = 0u; k < 4u; k += 1u)
            {
                totals[j / 3u][k] += number(&runs, 3u + k);
            }
        }
        check((seen & (1u << c)) == 0u, &runs);
        seen |= 1u << c;
        char path[128];
        snprintf(path, sizeof(path), RUN_FILE(run, "cache/%s.tsv", "cache/%s.tsv"), group[c]);
        Reader profile;
        open_table(&profile, path, 6u);
        U counted[2][4] = { 0 };
        int ch;
        while ((ch = fgetc(profile.file)) != EOF)
        {
            check(ungetc(ch, profile.file) != EOF, &profile);
            row(&profile, 6u);
            const unsigned a = is(&profile, 0u, "head");
            check(is(&profile, 0u, arm[a]), &profile);
            for (unsigned k = 0u; k < 4u; k += 1u)
            {
                counted[a][k] += number(&profile, 2u + k);
            }
        }
        check(memcmp(totals, counted, sizeof(totals)) == 0, &profile);
        finish(&profile);
        for (unsigned j = 0u; j < 4u; j += 1u)
        {
            row(&changes, 5u);
            const double base = totals[0][j];
            const double head = totals[1][j];
            char b[64], h[64], ratio[64];
            snprintf(b, sizeof(b), "%.2f", base / 3.0);
            snprintf(h, sizeof(h), "%.2f", head / 3.0);
            snprintf(ratio, sizeof(ratio), "%+.4f", 100.0 * (head / base - 1.0));
            check(corpus(&changes) == c && is(&changes, 2u, b) && is(&changes, 3u, h) && is(&changes, 4u, ratio), &changes);
        }
    }
    finish(&runs);
    finish(&changes);
    puts("48 cache runs reconcile with all eight per-routine tables and their means");
}

static unsigned differences(const char* lhs, const char* rhs, unsigned n, bool direct)
{
    Reader a, b;
    open_table(&a, lhs, 0u);
    open_table(&b, rhs, 0u);
    unsigned changed = 0u;
    char first[65];
    for (unsigned i = 0u; i < n; i += 1u)
    {
        row(&a, 2u);
        row(&b, 2u);
        check(strlen(a.fields[0]) == 64u && strlen(b.fields[0]) == 64u && is(&b, 1u, a.fields[1]), &a);
        if (direct && i % 8u == 0u)
        {
            memcpy(first, a.fields[0], sizeof(first));
        }
        check(!direct || is(&b, 0u, first), &b);
        changed += !is(&b, 0u, a.fields[0]);
    }
    finish(&a);
    finish(&b);
    return changed;
}

static void check_levels(void)
{
    Reader summary;
    open_table(&summary, "ir/strict.tsv", 9u);
    bool differs[2][265] = { 0 };
    for (unsigned i = 0u; i < 4u; ++i)
    {
        const unsigned alias = i % 2u;
        const unsigned level = i / 2u;
        const char* const setting = alias ? "on" : "off";
        const char* const extra[] = { "O1", "O1-strict-on", "O2-strict-off", "O2" };
        char left[128], right[128], instructions[128];
        snprintf(left, sizeof(left), "hashes/extra-base-%s.sha256", extra[i]);
        snprintf(right, sizeof(right), "hashes/extra-head-%s.sha256", extra[i]);
        snprintf(instructions, sizeof(instructions), "ir/extra-%s.txt", extra[i]);
        Reader a, b, d;
        open_table(&a, left, 0u);
        open_table(&b, right, 0u);
        open_table(&d, instructions, 0u);
        row(&summary, 9u);
        check(is(&summary, 0u, level ? "O2" : "O1") && is(&summary, 1u, setting) &&
              is(&summary, 2u, alias == level ? "default" : "forced") && number(&summary, 3u) == 265u, &summary);
        unsigned files = 0u, aliases = 0u, added = 0u, both = 0u;
        unsigned transitions[6] = { 0 }, atomics = 0u;
        const unsigned n = (unsigned)number(&summary, 5u);
        unsigned consumed = 0u;
        check(n > 0u && n <= 2650u, &summary);
        row(&d, 8u);
        for (unsigned j = 0u; j < 265u; ++j)
        {
            row(&a, 2u);
            row(&b, 2u);
            check(is(&b, 1u, a.fields[1]) && strlen(a.fields[0]) == 64u && strlen(b.fields[0]) == 64u, &b);
            const bool changed = !is(&b, 0u, a.fields[0]);
            if (level == 0u) differs[alias][j] = changed;
            check(differs[alias][j] == changed, &b);
            check(changed == (consumed < n && is(&d, 0u, a.fields[1])), &b);
            files += changed;
            while (consumed < n && is(&d, 0u, a.fields[1]))
            {
                unsigned old = 0u, now = 0u;
                int len = -1;
                check(sscanf(d.fields[6], "alias=%u:%u%n", &old, &now, &len) == 2 && len == (int)strlen(d.fields[6]), &d);
                const bool type = old != now;
                if (type)
                {
                    const bool aggregate = is(&d, 3u, "op=56") || is(&d, 3u, "op=57");
                    const bool atomic = is(&d, 3u, "op=58") || is(&d, 3u, "op=59") || is(&d, 3u, "op=60");
                    const bool arithmetic = (1u <= now && now <= 4u) || now == 7u || now == 8u;
                    check((now >= 16u) == aggregate && (!atomic || (old == 0u && arithmetic)), &d);
                    if (old == 0u && arithmetic) transitions[0]++;
                    else if (old == 0u && now == 13u) transitions[1]++;
                    else if (old == 3u && now == 13u) transitions[2]++;
                    else if (old == 3u && (now == 7u || now == 8u)) transitions[3]++;
                    else if (old == 3u && aggregate) transitions[4]++;
                    else if (old == 19u && now == 16u && is(&d, 1u, "ga_variadic")) transitions[5]++;
                    else check(false, &d);
                    atomics += atomic;
                }
                const bool vol = is(&d, 5u, "flags=0:16");
                check(vol || (sscanf(d.fields[5], "flags=%u:%u%n", &old, &now, &len) == 2 &&
                              len == (int)strlen(d.fields[5]) && old == now), &d);
                check((type || vol) && (alias || !type), &d);
                aliases += type;
                added += vol;
                both += type && vol;
                if (++consumed < n) row(&d, 8u);
            }
        }
        const unsigned expected[] = { level ? 78u : 74u, 15u, 3u, 3u, level ? 12u : 7u, 1u };
        for (unsigned k = 0u; k < 6u; ++k) check(transitions[k] == (alias ? expected[k] : 0u), &summary);
        check(atomics == (alias ? 44u : 0u), &summary);
        check(consumed == n && files == number(&summary, 4u) && aliases == number(&summary, 6u) &&
              added == number(&summary, 7u) && both == number(&summary, 8u) && added == 6u, &summary);
        finish(&d);
        finish(&b);
        finish(&a);
    }
    finish(&summary);
    puts("Four strict-aliasing comparisons reconcile with raw manifests and all instruction changes");
}

static void member_controls(bool merged);

static void member_flags(void)
{
    for (unsigned level = 1u; level <= 2u; ++level)
    {
        Reader a, b, d;
        const unsigned wanted_loads = level == 1u ? 217u : 105u;
        const unsigned wanted_stores = level == 1u ? 75u : 38u;
        const unsigned n = wanted_loads + wanted_stores;
        open_table(&a, level == 1u ? "hashes/b1.sha256" : "hashes/b1-o2.sha256", 0u);
        open_table(&b, level == 1u ? "members/ir-O1.sha256" : "members/ir-O2.sha256", 0u);
        open_table(&d, level == 1u ? "members/updates-O1.txt" : "members/updates-O2.txt", 0u);
        unsigned consumed = 0u, files = 0u, loads = 0u, stores = 0u;
        row(&d, 8u);
        for (unsigned j = 0u; j < 1594u; ++j)
        {
            row(&a, 2u);
            row(&b, 2u);
            check(is(&b, 1u, a.fields[1]) && strlen(a.fields[0]) == 64u && strlen(b.fields[0]) == 64u, &b);
            const bool changed = !is(&b, 0u, a.fields[0]);
            check(changed == (consumed < n && is(&d, 0u, a.fields[1])), &b);
            files += changed;
            while (consumed < n && is(&d, 0u, a.fields[1]))
            {
                unsigned old, now;
                int len = -1;
                check(sscanf(d.fields[6], "alias=%u:%u%n", &old, &now, &len) == 2 && len == (int)strlen(d.fields[6]) && old == now, &d);
                check(sscanf(d.fields[7], "meta=%u:%u%n", &old, &now, &len) == 2 && len == (int)strlen(d.fields[7]) && old == now, &d);
                check(is(&d, 5u, "flags=0:16") && (is(&d, 3u, "op=51") || is(&d, 3u, "op=52")), &d);
                loads += is(&d, 3u, "op=51");
                stores += is(&d, 3u, "op=52");
                if (++consumed < n) row(&d, 8u);
            }
        }
        check(consumed == n && files == (level == 1u ? 86u : 22u) && loads == wanted_loads && stores == wanted_stores, &d);
        finish(&a);
        finish(&b);
        finish(&d);
    }
    const char* const names[] = { "obj-O1", "objects", "obj-O3", "extra-O1", "extra-objects", "extra-O3" };
    for (unsigned i = 0u; i < 6u; ++i)
    {
        char a[128], b[128];
        snprintf(a, sizeof(a), "hashes/%s.sha256", names[i]);
        snprintf(b, sizeof(b), "members/%s.sha256", names[i]);
        const unsigned changed = differences(a, b, i < 3u ? 1594u : 268u, false);
        Reader file = { .path = b };
        check(changed == (i == 0u ? 4u : 0u), &file);
    }
    member_controls(false);
    puts("separate member fix: 435 new volatile flags, four O1 objects, 64 access counts and 24 IR checks verified");
}

static void member_controls(bool merged)
{
    Reader records;
    open_table(&records, merged ? "merged/members/changed-functions.tsv" : "members/changed-functions.tsv", 6u);
    for (unsigned i = 0u; i < 8u; ++i)
    {
        row(&records, 6u);
        check(number(&records, 2u) > 0u && number(&records, 4u) > 0u && number(&records, 5u) > number(&records, 4u), &records);
    }
    finish(&records);

    const char* const arms[] = { "gcc", "clang", "parent", "demand", "follow" };
    for (unsigned ir = 0u; ir < 2u; ++ir)
    {
        const unsigned width = ir ? 11u : 12u;
        const char* path = merged ? (ir ? "merged/members/flags.tsv" : "merged/members/objects.tsv")
                                  : (ir ? "members/flags.tsv" : "members/objects.tsv");
        open_table(&records, path, width);
        for (unsigned a = ir ? 2u : 0u; a < 5u; ++a)
        {
            for (unsigned trial = 0u; trial < 8u; ++trial)
            {
                const unsigned level = trial / 4u + 1u;
                const unsigned fill = (trial / 2u) % 2u;
                const bool off = trial % 2u != 0u;
                const bool control = a < 2u || a == 4u;
                const unsigned top = control || fill || (level == 2u && !off);
                const unsigned copies = !ir && a >= 2u ? 2u : 1u;
                for (unsigned j = 0u; j < copies; ++j)
                {
                    row(&records, width);
                    check(is(&records, 0u, arms[a]) && number(&records, 1u) == level && number(&records, 2u) == fill &&
                          is(&records, 3u, off ? "off" : "default"), &records);
                    if (!ir) check(is(&records, 4u, a < 2u ? "na" : (j ? "64" : "0")), &records);
                    const unsigned col = ir ? 4u : 5u;
                    const unsigned pair = ir && !control ? 0u : 2u;
                    const unsigned expected[] = { top, control, control, 0u, pair, pair };
                    for (unsigned k = 0u; k < 6u; ++k) check(number(&records, col + k) == expected[k], &records);
                    check(strlen(records.fields[width - 1u]) == 64u, &records);
                }
            }
        }
        finish(&records);
    }
}

static void layout(void)
{
    Reader footprint;
    open_table(&footprint, "checks/footprint.txt", 0u);
    const char* const path[] = { "checks/layout-before.tsv", "checks/layout-head.tsv" };
    U sizes[2] = { 0 };
    for (unsigned i = 0; i < 2; ++i)
    {
        Reader table;
        open_table(&table, path[i], 5u);
        U used = 0u;
        for (unsigned j = 0u; j < 24u; ++j)
        {
            row(&table, 5u);
            U bytes = number(&table, 1u) * number(&table, 2u);
            bytes = ((bytes + 4095u) / 4096u) * 4096u;
            used += bytes;
            check(bytes == number(&table, 3u) && used == number(&table, 4u), &table);
        }
        finish(&table);
        row(&footprint, 1u);
        check(is(&footprint, 0u, i ? "head" : "before"), &footprint);
        row(&footprint, 3u);
        check(is(&footprint, 0u, ".text"), &footprint);
        sizes[i] = used;
        for (unsigned j = 0; j < 2u; ++j)
        {
            char value[32];
            snprintf(value, sizeof(value), "$%" PRIu64 ",", used - j * 2097152u);
            row(&footprint, 7u);
            check(is(&footprint, 1u, value), &footprint);
        }
    }
    finish(&footprint);
    printf("Initial mapping %" PRIu64 " to %" PRIu64 " bytes, change %+.2f MiB\n",
           sizes[0], sizes[1], ((double)sizes[1] - sizes[0]) / 1048576.0);
}

static void digests(void)
{
    const unsigned low = differences("hashes/extra-base-O1.sha256", "hashes/extra-head-O1.sha256", 265u, false);
    const unsigned high = differences("hashes/extra-base-O2.sha256", "hashes/extra-head-O2.sha256", 265u, false);
    const unsigned prod = differences("hashes/production-extra-base.sha256", "hashes/production-extra-head.sha256", 268u, false);
    printf("Supplemental parent differences O1 %u/265, O2 %u/265, production %u/268\n", low, high, prod);
    const char* const kind[] = { "O1", "0", "O3", "ir" };
    for (unsigned g = 1u; g <= 3u; g += 1u)
    {
        const unsigned n = g == 3u ? 512u : 1536u;
        for (unsigned k = 0u; k < 4u; k += 1u)
        {
            char a[128], b[128];
            snprintf(a, sizeof(a), "generated/d%u-base%s-%s.sha256", g, k == 3u ? "2" : "", kind[k]);
            snprintf(b, sizeof(b), "generated/d%u-head%s-%s.sha256", g, k == 3u ? "o2" : "", kind[k]);
            const unsigned different = differences(a, b, n, g != 3u);
            if (different != (g == 1u ? 1344u : 0u))
            {
                fprintf(stderr, "unexpected generated differences in %s\n", b);
                exit(1);
            }
        }
    }
    puts("All generated O1/O2/O3 objects and O2 IR agree with their direct-spelling or redeclaration controls");
}

static void check_origins(bool merged)
{
    Reader partitions, counts;
    open_table(&partitions, merged ? "merged/origin/units.tsv" : "origin/units.tsv", 7u);
    open_table(&counts, merged ? "merged/origin/counts.tsv" : "origin/counts.tsv", 5u);
    char expected[2][2][65] = { 0 };
    for (unsigned ir = 0u; ir < 2u; ir += 1u)
    {
        Reader hashes;
        const char* path = merged ? (ir ? "merged/hashes/b1-O2.sha256" : "merged/hashes/objects.sha256")
                                  : (ir ? "hashes/b1-o2.sha256" : "hashes/objects.sha256");
        open_table(&hashes, path, 0u);
        for (unsigned i = 0u; i < 1594u; i += 1u)
        {
            row(&hashes, 2u);
            for (unsigned c = 0u; c < 2u; c += 1u)
            {
                char name[64];
                snprintf(name, sizeof(name), "%s-0000.%s", group[c], ir ? "ir" : "o");
                if (is(&hashes, 1u, name))
                {
                    check(strlen(hashes.fields[0]) == 64u && !*expected[c][ir], &hashes);
                    memcpy(expected[c][ir], hashes.fields[0], 65u);
                }
            }
        }
        finish(&hashes);
    }
    for (unsigned i = 0u; i < 2u; i += 1u)
    {
        const unsigned c = 1u - i;
        const U* const v = merged ? reached_merged[c][1] : reached[c][1];
        U names = 0u, full = 0u, result = 0u, pending = 0u, read = 0u;
        U by_file[3] = { 0 }, needed[3] = { 0 };
        for (unsigned bit = 1u; bit <= 16u; bit *= 2u)
        {
            row(&partitions, 7u);
            check(corpus(&partitions) == c && number(&partitions, 1u) == bit, &partitions);
            const U n = number(&partitions, 2u);
            const U f = number(&partitions, 4u);
            const U r = number(&partitions, 5u);
            const U l = number(&partitions, 6u);
            check(n >= f + r && n >= number(&partitions, 3u) && l <= n, &partitions);
            const unsigned file = bit == 16u ? 2u : (bit == 2u || bit == 8u);
            by_file[file] += n;
            needed[file] += f + r;
            names += n;
            full += f;
            result += r;
            pending += bit == 4u || bit == 8u ? n : 0u;
            read += l;
        }
        check(names == v[2] + v[7] + v[12] + v[17] && by_file[2] == 4u &&
              full == v[4] + v[9] + v[14] + v[19] && result == v[5] + v[10] + v[15] + v[20] &&
              pending == v[26] && read == v[27], &partitions);
        const unsigned masks[] = { 0, 1, 2, 3, 4, 5, 8, 10, 15 };
        U work[16] = { 0 };
        for (unsigned j = 0u; j < sizeof(masks) / sizeof(masks[0]); j += 1u)
        {
            const unsigned m = masks[j];
            row(&counts, 5u);
            check(corpus(&counts) == c && number(&counts, 1u) == m &&
                  is(&counts, 3u, expected[c][0]) && is(&counts, 4u, expected[c][1]), &counts);
            work[m] = number(&counts, 2u);
            check(work[m] > 0u, &counts);
        }
        printf("%-10s uses %" PRIu64 "/%" PRIu64 " in main and %" PRIu64 "/%" PRIu64
               " in includes, ready main minus demand %+" PRId64 ", all main minus demand %+" PRId64 "\n",
               group[c], needed[0], by_file[0], needed[1], by_file[1], (int64_t)work[1] - (int64_t)work[0],
               (int64_t)work[5] - (int64_t)work[0]);
    }
    finish(&partitions);
    finish(&counts);
}

static void complete_steps(void)
{
    Reader steps;
    const unsigned index[] = { 1u, 4u };
    open_table(&steps, "checks/steps-corpora.tsv", 6u);
    for (unsigned i = 0u; i < 2u; ++i)
    {
        const unsigned c = index[i];
        U n[2];
        for (unsigned a = 0u; a < 2u; ++a)
        {
            row(&steps, 6u);
            n[a] = number(&steps, 3u);
            check(corpus(&steps) == c && is(&steps, 1u, arm[a]) && number(&steps, 2u) == units[c] &&
                  number(&steps, 4u) >= n[a] && n[a] && number(&steps, 5u) == batch[c][a], &steps);
        }
        printf("%-10s complete %" PRIu64 " to %" PRIu64 ", steps %+.4f%%, assembly %+.4f%%\n",
               group[c], n[0], n[1], 100.0 * ((double)n[1]/n[0] - 1.0),
               100.0 * ((double)batch[c][1]/batch[c][0] - 1.0));
    }
    finish(&steps);
}

static void samples(unsigned run)
{
    Reader steps;
    const char* const keys[] = { "ctest0", "ctest1", "musl" };
    const unsigned size[] = { 13, 12, 14 };
    U observed[2][2] = { 0 }, estimate[2][2] = { 0 };
    open_table(&steps, RUN_FILE(run, "checks/steps.tsv", "checks/steps.tsv"), 6u);
    for (unsigned g = 0u; g < 3u; g += 1u)
    {
        for (unsigned a = 0u; a < 2u; a += 1u)
        {
            row(&steps, 6u);
            check(is(&steps, 0u, keys[g]) && is(&steps, 1u, arm[a]) && number(&steps, 2u) == size[g] &&
                  number(&steps, 4u) >= number(&steps, 3u) && number(&steps, 3u) > 0 && number(&steps, 5u) > 0, &steps);
            observed[g == 2u][a] += number(&steps, 3u);
            estimate[g == 2u][a] += number(&steps, 5u);
        }
    }
    finish(&steps);
    for (unsigned i = 0u; i < 2u; i += 1u)
    {
        printf("%-10s sample %" PRIu64 " to %" PRIu64 ", steps %+.3f%%, assembly %+.3f%%\n",
               group[4u - i], observed[i][0], observed[i][1],
               100.0 * ((double)observed[i][1] / observed[i][0] - 1.0),
               100.0 * ((double)estimate[i][1] / estimate[i][0] - 1.0));
    }
}

static void repeated_drivers(void)
{
    Reader obj, bat, rebuilt;
    char sha[4][65];
    open_table(&rebuilt, "checks/rebuild.sha256", 0u);
    for (unsigned j = 0u; j < 8u; ++j)
    {
        row(&rebuilt, 2u);
        check(strlen(rebuilt.fields[0]) == 64u, &rebuilt);
        if (j < 4u)
        {
            memcpy(sha[j], rebuilt.fields[0], 65u);
        }
        else
        {
            check(is(&rebuilt, 0u, sha[j-4u]), &rebuilt);
        }
    }
    finish(&rebuilt);
    open_table(&obj, "checks/matched-obj.tsv", 5u);
    open_table(&bat, "checks/matched-batch.tsv", 5u);
    open_table(&rebuilt, "checks/rebuild.tsv", 5u);
    double max_fresh = 0.0, max_batch = 0.0;
    for (unsigned c = 0u; c < 8u; ++c)
    {
        row(&rebuilt, 5u);
        check(corpus(&rebuilt) == c && number(&rebuilt, 2u) == batch[c][1] &&
              number(&rebuilt, 4u) == sum[c][1][2], &rebuilt);
        const double f = 100.0 * ((double)number(&rebuilt, 4u) / number(&rebuilt, 3u) - 1.0);
        const double b = 100.0 * ((double)number(&rebuilt, 2u) / number(&rebuilt, 1u) - 1.0);
        if (f > max_fresh || -f > max_fresh)
        {
            max_fresh = f < 0.0 ? -f : f;
        }
        if (b > max_batch || -b > max_batch)
        {
            max_batch = b < 0.0 ? -b : b;
        }
        U fresh[4] = { 0u };
        unsigned higher = 0u;
        for (unsigned u = 0u; u < units[c]; ++u)
        {
            row(&obj, 5u);
            char name[64];
            snprintf(name, sizeof(name), "%s-%04u", group[c], u);
            check(is(&obj, 0u, name), &obj);
            for (unsigned j = 0u; j < 4u; ++j)
            {
                check(number(&obj, j+1u) != 0u, &obj);
                fresh[j] += number(&obj, j+1u);
            }
            check(number(&obj, 1u) == number(&obj, 4u) && number(&obj, 2u) == number(&obj, 3u), &obj);
            check((number(&obj, 2u) > number(&obj, 1u)) == (c == 4u && (u == 44u || u == 127u)), &obj);
            higher += number(&obj, 2u) + number(&obj, 3u) > number(&obj, 1u) + number(&obj, 4u);
        }
        row(&bat, 5u);
        check(corpus(&bat) == c, &bat);
        check(number(&bat, 1u) == number(&bat, 4u) && number(&bat, 2u) == number(&bat, 3u) &&
              number(&bat, 2u) < number(&bat, 1u), &bat);
        const U bf = fresh[0] + fresh[3], hf = fresh[1] + fresh[2];
        const U bb = number(&bat, 1u) + number(&bat, 4u), hb = number(&bat, 2u) + number(&bat, 3u);
        check(bf > 0u && hf > 0u && bb > 0u && hb > 0u, &bat);
        printf("%-10s fixed paths fresh %+.4f%%, batch %+.4f%%, %u higher fresh pairs\n",
               group[c], 100.0 * ((double)hf / bf - 1.0), 100.0 * ((double)hb / bb - 1.0), higher);
    }
    finish(&obj);
    finish(&bat);
    finish(&rebuilt);
    printf("Largest change on rebuild, fresh %.6f%%, batch %.6f%%\n", max_fresh, max_batch);
}

static void contexts(bool merged)
{
    const char* const cases[] = { "object", "assert", "callback", "incomplete", "bitfield", "bound",
                                  "pack", "element", "transitive", "nested", "prior", "enum" };
    const char* const order[] = { "good", "bad", "good_bad", "bad_good" };
    Reader r;
    open_table(&r, merged ? "merged/checks/contexts.tsv" : "checks/contexts.tsv", 9u);
    unsigned rejected = 0u;
    for (unsigned i = 0u; i < 12u; ++i)
    {
        for (unsigned level = 1u; level <= 2u; ++level)
        {
            for (unsigned tile = 0u; tile < 2u; ++tile)
            {
                for (unsigned seq = 0u; seq < 4u; ++seq)
                {
                    row(&r, 9u);
                    check(is(&r, 0u, cases[i]) && number(&r, 1u) == level && number(&r, 2u) == tile*64u &&
                          is(&r, 3u, order[seq]), &r);
                    const bool bad = seq && (merged ? (i != 3u && i != 4u) : (i == 1u || i == 6u || i == 7u || i == 8u));
                    rejected += bad;
                    check(number(&r, 4u) == bad && number(&r, 5u) == bad && number(&r, 8u) == 1u, &r);
                    check(number(&r, 6u) == (seq != 1u && !(seq == 3u && bad)), &r);
                    check(number(&r, 7u) == (seq && !bad), &r);
                }
            }
        }
    }
    finish(&r);
    printf("Shared unused headers, 192 context comparisons, %u rejections per compiler\n", rejected);
}

static void declaration_windows(bool merged)
{
    const char* const mode[] = { "together", "apart" };
    const char* const program[] = { "base", "head", "ehead" };
    const unsigned size[] = { 1u, 64u, 256u, 1024u, 4096u };
    Reader r, w;
    open_table(&w, merged ? "merged/checks/versions-work.tsv" : "checks/versions-work.tsv", 5u);
    open_table(&r, merged ? "merged/checks/versions.tsv" : "checks/versions.tsv", 13u);
    for (unsigned j = 0u; j < 5u; ++j)
    {
        const U n = size[j];
        for (unsigned order = 0u; order < 2u; ++order)
        {
            for (unsigned level = 1u; level < 3u; ++level)
            {
                char obj[65] = {0}, ir[65] = {0};
                for (unsigned a = 0u; a < 3u; ++a)
                {
                    for (unsigned tile = 0u; tile < 2u; ++tile)
                    {
                        row(&r, 13u);
                        check(is(&r, 0u, mode[order]) && number(&r, 1u) == n && number(&r, 2u) == level &&
                              number(&r, 3u) == 64u*tile && is(&r, 4u, program[a]), &r);
                        check(number(&r, 5u) == n+1u && number(&r, 6u) == n && number(&r, 7u) == n, &r);
                        check(strlen(r.fields[11]) == 64u && strlen(r.fields[12]) == 64u, &r);
                        if (!obj[0])
                        {
                            strcpy(obj, r.fields[11]);
                            strcpy(ir, r.fields[12]);
                        }
                        check(is(&r, 11u, obj) && is(&r, 12u, ir), &r);
                    }
                }
                if (level == 2u)
                {
                    row(&w, 5u);
                    check(is(&w, 0u, mode[order]) && number(&w, 1u) == n && number(&w, 2u) &&
                          number(&w, 3u) && is(&w, 4u, obj), &w);
                }
            }
        }
    }
    finish(&w);
    finish(&r);
    puts("Array completion orders, 120 matching objects and 60 matching IR dumps within their groups");
}

static void diagnostics(bool merged)
{
    Reader pairs;
    open_table(&pairs, merged ? "merged/checks/diagnostics.tsv" : "checks/diagnostics.tsv", 10u);
    const unsigned pairs_expected = merged ? 88u : 53u;
    for (unsigned i = 0u; i < pairs_expected; ++i)
    {
        char name[128], clause[32];
        for (unsigned j = 0u; j < 4u; ++j)
        {
            row(&pairs, 10u);
            if (j == 0u)
            {
                check(strlen(pairs.fields[0]) < sizeof(clause) && strlen(pairs.fields[1]) < sizeof(name), &pairs);
                strcpy(clause, pairs.fields[0]);
                strcpy(name, pairs.fields[1]);
            }
            check(!strncmp(clause, "6.7", 3) && is(&pairs, 0u, clause) && is(&pairs, 1u, name) &&
                  is(&pairs, 2u, j < 2u ? "-O1" : "-O2") && number(&pairs, 3u) == (j%2u ? 64u : 0u), &pairs);
            for (unsigned k = 4u; k < 10u; ++k)
            {
                check(number(&pairs, k) == (k != 7u && k != 8u), &pairs);
            }
        }
    }
    finish(&pairs);
    printf("C17 declaration pairs, %u identical refusals and %u identical valid objects\n", pairs_expected*4u, pairs_expected*4u);
}

static void history(void)
{
    Reader r, example;
    const char* const version[] = { "614ae0361", "a0c43442d", "advance-all", "d65ca5dab" };
    const char* const unit[] = { "lnk-0000", "radbin-0000", "raddbg-0000", "total" };
    U results[4][3];
    char digest[65] = { 0 };
    open_table(&r, "history/runs.tsv", 6u);
    open_table(&example, "history/reduced.tsv", 5u);
    for (unsigned i = 0u; i < 4u; ++i)
    {
        for (unsigned j = 0u; j < 4u; ++j)
        {
            row(&r, 6u);
            check(is(&r, 0u, version[i]) && is(&r, 1u, unit[j]) && number(&r, 2u) == (j == 3u ? 1594u : 1u), &r);
            if (j == 3u)
            {
                for (unsigned k = 0u; k < 3u; ++k)
                {
                    results[i][k] = number(&r, 3u+k);
                }
            }
        }
        for (unsigned tile = 0u; tile < 2u; ++tile)
        {
            row(&example, 5u);
            check(is(&example, 0u, version[i]) && number(&example, 1u) == tile*64u &&
                  number(&example, 2u) == (i == 1u ? 9u : 1u) && number(&example, 3u) == 4u &&
                  strlen(example.fields[4]) == 64u, &example);
            if (!*digest)
            {
                strcpy(digest, example.fields[4]);
            }
            check(is(&example, 4u, digest), &example);
        }
    }
    finish(&example);
    check(results[1][0] - results[3][0] == 4938u && results[1][2] - results[3][2] == 4938u*40u &&
          !memcmp(results[2], results[3], sizeof(results[2])), &r);
    for (unsigned a = 0u; a < 2u; ++a)
    {
        U both = 0u;
        for (unsigned c = 0u; c < 8u; ++c)
        {
            both += sum[c][a][28];
        }
        check(results[3u*a][2] == both, &r);
    }
    finish(&r);
    printf("Lexer snapshot removed %" PRIu64 " excess versions and %" PRIu64 " logical bytes\n",
           results[1][0]-results[3][0], results[1][2]-results[3][2]);
}

static void record_order(void)
{
    const char* const suffix[] = { "8efc4811c", "b13dc89b5", "a0c43442d", "d65ca5dab" };
    const unsigned expected[] = { 26u, 56u, 64u, 64u, 64u };
    unsigned matches[5] = { 0 };
    for (unsigned i = 0u; i < 5u; ++i)
    {
        char name[64];
        if (i == 4u) strcpy(name, "merged/checks/order.tsv");
        else snprintf(name, sizeof(name), "checks/records-%s.tsv", suffix[i]);
        Reader data;
        open_table(&data, name, 9u);
        for (unsigned j = 0u; j < 64u; ++j)
        {
            row(&data, 9u);
            const unsigned k = j % 8u;
            const char tag[2] = { (char)('A' + k), 0 };
            const unsigned aligned[] = { 16, 0, 32, 0, 0, 8, 0, 0 };
            check(is(&data, 0u, j < 32u ? "file" : "nested") && number(&data, 1u) == ((j & 16u) ? 64u : 0u) &&
                  is(&data, 2u, j & 8u ? "layout" : "pointer") && is(&data, 3u, tag) &&
                  number(&data, 4u) == (j < 32u && k != 6u), &data);
            const bool correct = number(&data, 5u) == (k == 0u || k == 1u || k == 6u) &&
                                 number(&data, 6u) == aligned[k] && number(&data, 7u) == (k == 3u || k == 4u);
            check(number(&data, 8u) == correct, &data);
            matches[i] += correct;
        }
        check(matches[i] == expected[i], &data);
        finish(&data);
    }
    printf("Record order controls %u, %u, %u, %u and %u matches out of 64\n", matches[0], matches[1], matches[2], matches[3], matches[4]);
}

static void placements(unsigned run)
{
    Reader revisions, patch, manifest, pads;
    char id[2][41], tree[2][41], hash[2][8][65], object[65] = { 0 };
    open_table(&revisions, RUN_FILE(run, "placements/revisions.txt", "9700x/revisions.txt"), 0u);
    open_table(&patch, run == 3 ? "frontend/checks/frontend-patch.txt" :
                       run == 2 ? "merged/final/checks/final-patch.txt" : run == 1 ? "merged/checks/merged-patch.txt" : "checks/patch.txt", 0u);
    for (unsigned a = 0u; a < 2u; ++a)
    {
        row(&revisions, 2u);
        row(&patch, 2u);
        check(strlen(revisions.fields[0]) == 40u && strlen(revisions.fields[1]) == 40u, &revisions);
        memcpy(id[a], revisions.fields[0], 41u);
        memcpy(tree[a], revisions.fields[1], 41u);
        check(is(&patch, 0u, arm[a]) && is(&patch, 1u, id[a]), &patch);
    }
    finish(&revisions);
    open_table(&revisions, RUN_FILE(run, "revisions.txt", "revisions.txt"), 0u);
    row(&revisions, 2u);
    check(is(&revisions, 0u, id[0]) && is(&revisions, 1u, tree[0]), &revisions);
    if (run)
    {
        row(&revisions, 2);
        check(!strncmp(revisions.fields[0], "7b0e12388", 9) && strlen(revisions.fields[1]) == 40u, &revisions);
        if (run >= 2)
        {
            row(&revisions, 2);
            check(!strncmp(revisions.fields[0], "891dbdcff", 9) && strlen(revisions.fields[1]) == 40u, &revisions);
        }
        if (run == 3)
        {
            row(&revisions, 2);
            check(!strncmp(revisions.fields[0], "86a243a03", 9) && strlen(revisions.fields[1]) == 40u, &revisions);
        }
        row(&revisions, 2);
        check(is(&revisions, 0, id[1]) && is(&revisions, 1, tree[1]), &revisions);
    }
    else
    {
        static const char* const commits[] = { "8efc4811c", "598be28d8", "b13dc89b5", "a0c43442d", "d65ca5dab" };
        for (unsigned i = 0u; i < sizeof(commits)/sizeof(commits[0]); ++i)
        {
            row(&revisions, 1u);
            check(strlen(revisions.fields[0]) == 40u && !strncmp(revisions.fields[0], commits[i], 9u), &revisions);
        }
        check(is(&revisions, 0u, id[1]), &revisions);
    }
    finish(&revisions);
    for (unsigned i = 0u; i < 2u; ++i)
    {
        row(&patch, 3u);
        check(is(&patch, 2u, tree[1]), &patch);
    }
    row(&patch, 2u);
    check(is(&patch, 1u, run == 3 ? "6546-frontend.patch" : run == 2 ? "6546-final.patch" : run == 1 ? "6546-merged.patch" : "6546.patch") && strlen(patch.fields[0]) == 64u, &patch);
    finish(&patch);
    open_table(&manifest, RUN_FILE(run, "placements/manifest.txt", "9700x/manifest.txt"), 4u);
    check(is(&manifest, 1u, "-O2") && is(&manifest, 2u, id[0]) && is(&manifest, 3u, id[1]), &manifest);
    row(&manifest, 2u);
    check(is(&manifest, 1u, "wf_bench"), &manifest);
    const unsigned order[] = { 0, 2, 3, 4, 5, 6, 7, 1 };
    for (unsigned a = 0u; a < 2u; ++a)
    {
        for (unsigned i = 0u; i < 8u; ++i)
        {
            row(&manifest, 2u);
            char name[64];
            snprintf(name, sizeof(name), "%s/p%u/buster-cc", arm[a], 528u * order[i]);
            check(is(&manifest, 1u, name) && strlen(manifest.fields[0]) == 64u, &manifest);
            memcpy(hash[a][order[i]], manifest.fields[0], 65u);
        }
    }
    row(&manifest, 2u);
    check(is(&manifest, 1u, "wavefront-inputs"), &manifest);
    finish(&manifest);
    open_table(&pads, RUN_FILE(run, "placements/placements.tsv", "9700x/placements.tsv"), 5u);
    U total = 0u;
    for (unsigned i = 0u; i < 8u; ++i)
    {
        for (unsigned a = 0u; a < 2u; ++a)
        {
            row(&pads, 5u);
            check(is(&pads, 0u, arm[a]) && number(&pads, 1u) == i * 528u && number(&pads, 2u) == 1594u &&
                  is(&pads, 3u, hash[a][i]) && strlen(pads.fields[4]) == 64u, &pads);
            if (!object[0]) memcpy(object, pads.fields[4], 65u);
            check(is(&pads, 4u, object), &pads);
            total += number(&pads, 2u);
        }
    }
    finish(&pads);
    printf("Placement drivers agree with sweep and patch revisions, %" PRIu64 " object checks\n", total);
}

#include "merged/audit.inc"
#include "merged/final/audit.inc"
#include "frontend/audit.inc"

int main(void)
{
    inputs();
    work();
    repeated_drivers();
    demand();
    headers_and_walk();
    caches(0);
    check_levels();
    member_flags();
    layout();
    digests();
    record_order();
    diagnostics(false);
    declaration_windows(false);
    contexts(false);
    history();
    check_origins(false);
    samples(0);
    complete_steps();
    placements(0);
    merged_work(1);
    merged_matched(1);
    merged_use();
    check_origins(true);
    merged_ir();
    contexts(true);
    diagnostics(true);
    declaration_windows(true);
    caches(1);
    merged_member_fix();
    merged_list_reads();
    placements(1);
    merged_generated(1u);
    merged_generated(2u);
    merged_trials();
    merged_type_paths();
    merged_profile(1);
    samples(1);
    merged_complete_steps();
    merged_prefill(false);
    merged_headers(1);
    merged_production();
    merged_work(2);
    merged_matched(2);
    final_capture();
    final_aliases();
    final_isolation(2);
    final_auto();
    final_memory(2);
    placements(2);
    merged_headers(2);
    caches(2);
    samples(2);
    merged_profile(2);
    final_duplicates();
    projection_replay(false);
    merged_work(3);
    merged_matched(3);
    merged_profile(3);
    samples(3);
    frontend_layers();
    frontend_executions();
    frontend_lengths();
    final_memory(3);
    projection_replay(true);
    placements(3);
    merged_headers(3);
    merged_prefill(true);
    final_isolation(3);
    handoff_main();
    increased_cases();
    puts("PASS");
    return ferror(stdout) ? 1 : 0;
}
