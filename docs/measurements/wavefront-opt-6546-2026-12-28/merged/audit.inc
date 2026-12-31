// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Additional checks for the two comparisons with the merged declaration reader.
// The column constants refer to the totals table. Per-unit columns start two earlier.
enum
{
    M_BATCH = 2, M_INS = 4, M_RECORD, M_TOKENS, M_FIELDS, M_DTOR, M_SPEC, M_SLOW, M_FLAT, M_ATTRS, M_MATCH,
    M_INTERN, M_MAKE, M_CAPTURE, M_IDENT, M_FIELD, M_PARAM, M_PROJECT, M_PARSE, M_FLUSH, M_READ_TOKENS,
    M_QUEUED, M_QUEUED_TOKENS, M_REPLAYED, M_REPLAYED_TOKENS, M_EMPTY,
    M_LOG, M_SWAPS, M_BYTES, M_FNS, M_DEFERRED, M_BODY, M_PARAMS, M_TYPES, M_SIGS, M_ATTRIBUTES,
    M_FALLBACK, M_REFS, M_TOTAL, M_COLS
};

static void merged_unit(Reader* r, const char* key, unsigned a, U pair[2][M_COLS])
{
    row(r, M_COLS - 2u);
    check(is(r, 0u, key) && is(r, 1u, arm[a]), r);
    U* const v = pair[a];
    for (unsigned i = M_INS; i < M_COLS; ++i)
    {
        v[i] = number(r, i - 2u);
    }
    check(v[M_INS] > 0 && v[M_RECORD] >= v[M_EMPTY] + v[M_QUEUED] &&
          v[M_REPLAYED] <= v[M_QUEUED] && v[M_REPLAYED_TOKENS] <= v[M_QUEUED_TOKENS] &&
          v[M_RECORD] - v[M_EMPTY] - v[M_QUEUED] + v[M_REPLAYED] == v[M_PARSE] &&
          v[M_TOKENS] - v[M_QUEUED_TOKENS] + v[M_REPLAYED_TOKENS] == v[M_READ_TOKENS], r);
    if (a)
    {
        for (unsigned i = M_RECORD; i <= M_MATCH; ++i)
        {
            check(v[i] == 0, r);
        }
        for (unsigned i = M_PARSE; i <= M_EMPTY; ++i)
        {
            check(v[i] == 0, r);
        }
        const unsigned equal[] = { M_CAPTURE, M_BYTES, M_FNS, M_DEFERRED, M_BODY, M_FALLBACK, M_REFS };
        for (unsigned j = 0; j < sizeof(equal) / sizeof(*equal); ++j)
        {
            check(v[equal[j]] == pair[0][equal[j]], r);
        }
    }
    else
    {
        check(v[M_IDENT] + v[M_FIELD] + v[M_PARAM] + v[M_PROJECT] == 0u, r);
    }
}

static void merged_work(unsigned run)
{
    Reader data[2], totals[2];
    U all[2][M_COLS] = { 0 };
    open_table(&data[0], POST_MERGE(run, "units.tsv"), M_COLS - 2u);
    open_table(&data[1], POST_MERGE(run, "prerequisite/units.tsv"), M_COLS - 2u);
    open_table(&totals[0], POST_MERGE(run, "totals.tsv"), M_COLS);
    open_table(&totals[1], POST_MERGE(run, "prerequisite/totals.tsv"), M_COLS);
    for (unsigned j = 0; j < 2u; ++j)
    {
        check(is(totals + j, M_PARSE, "wf_opt_parse_file_decl_tokens_cold") &&
              is(totals + j, M_EMPTY, "empty_records") && is(totals + j, M_TOTAL, "total_bytes"), totals + j);
    }
    printf("%s compared with 96f196fa2\n", run == 3 ? "e1ac7d45c" : run == 2 ? "86a243a03" : "891dbdcff");
    for (unsigned c = 0u; c < 8u; ++c)
    {
        U total[2][2][M_COLS] = { 0 };
        for (unsigned u = 0; u < units[c]; ++u)
        {
            char key[80];
            snprintf(key, sizeof(key), "%s-%04u", group[c], u);
            U pair[2][2][M_COLS] = { 0 };
            for (unsigned a = 0; a < 2u; ++a)
            {
                for (unsigned k = 0; k < 2u; ++k)
                {
                    merged_unit(data + k, key, a, pair[k]);
                    for (unsigned i = M_INS; i < M_COLS; ++i)
                    {
                        total[k][a][i] += pair[k][a][i];
                        if (k && (a || i != M_INS))
                        {
                            check(pair[k][a][i] == pair[0][a][i], data + k);
                        }
                    }
                }
            }
        }
        for (unsigned k = 0; k < 2u; ++k)
        {
            Reader* const t = totals + k;
            for (unsigned a = 0; a < 2u; ++a)
            {
                row(t, M_COLS);
                check(is(t, 0, group[c]) && number(t, 1) == units[c] && is(t, 3, arm[a]), t);
                for (unsigned i = M_INS; i < M_COLS; ++i)
                {
                    check(number(t, i) == total[k][a][i], t);
                    if (!k) all[a][i] += total[k][a][i];
                }
                total[k][a][M_BATCH] = number(t, M_BATCH);
                if (!k) all[a][M_BATCH] += total[k][a][M_BATCH];
            }
            check(total[k][1][M_BATCH] == total[0][1][M_BATCH], t);
        }
        const U* const old = total[0][0];
        const U* const now = total[0][1];
        printf("  %-9s reread %" PRIu64 " spans, %" PRIu64 " tokens, %" PRIu64 " record calls, fresh %+.3f%%, batch %+.3f%%\n",
               group[c], old[M_PARSE], old[M_READ_TOKENS], old[M_FIELDS],
               100.0 * ((double)now[M_INS] / old[M_INS] - 1.0), 100.0 * ((double)now[M_BATCH] / old[M_BATCH] - 1.0));
    }
    for (unsigned j = 0u; j < 2u; ++j)
    {
        finish(data + j);
        finish(totals + j);
    }
    const U* const v = all[0];
    check(v[M_RECORD] - v[M_EMPTY] == 340686 && v[M_QUEUED] == 290508 && v[M_REPLAYED] == 27352 &&
          v[M_PARSE] == 77530 && v[M_READ_TOKENS] == 2116600 && v[M_FIELDS] == 6206, data);
    printf("Nonempty %" PRIu64 ", queued %" PRIu64 ", replayed %" PRIu64 ", parsed %" PRIu64 ", parsed tokens %" PRIu64 "\n",
           v[M_RECORD] - v[M_EMPTY], v[M_QUEUED], v[M_REPLAYED], v[M_PARSE], v[M_READ_TOKENS]);
    printf("Types %" PRIu64 " to %" PRIu64 ", signatures %" PRIu64 " to %" PRIu64 ", logical bytes %" PRIu64 " to %" PRIu64 "\n",
           v[M_TYPES], all[1][M_TYPES], v[M_SIGS], all[1][M_SIGS], v[M_TOTAL], all[1][M_TOTAL]);
}

// The same binary path, output directory, input order, and environment were used
// for a forward and a reverse run of all three compilers. Check every pair.
static U matched_data[2][8][2];
enum { N_HIGHER = 78 };
static char higher_key[N_HIGHER][48];
static U higher_count[N_HIGHER][2];

static void merged_matched(unsigned run)
{
    Reader files, batches;
    open_table(&files, POST_MERGE(run, "checks/matched-obj.tsv"), 7u);
    open_table(&batches, POST_MERGE(run, "checks/matched-batch.tsv"), 7u);
    unsigned higher = 0u, equal = 0u;
    U penalties[2] = { 0 }, maxima[2] = { 0 };
    U total[3][3] = { 0 };
    U single[3] = { 0 };
    puts(run == 3 ? "Matched paths, merge / prerequisite / frontend, fresh and batch" :
         run == 2 ? "Matched paths, merge / prerequisite / single-layer, fresh and batch" :
                  "Matched paths, merge / prerequisite / resolved, fresh and batch");
    for (unsigned c = 0u; c < 8u; ++c)
    {
        U fresh[3] = { 0 };
        for (unsigned i = 0u; i < units[c]; ++i)
        {
            char key[80];
            snprintf(key, sizeof(key), "%s-%04u", group[c], i);
            row(&files, 7u);
            check(is(&files, 0u, key), &files);
            for (unsigned a = 0u; a < 3u; ++a)
            {
                const U v = number(&files, a + 1u);
                check(v > 0u && v == number(&files, 6u - a), &files);
                fresh[a] += v;
            }
            const U before = number(&files, 1u);
            const U after = number(&files, 3u);
            const bool empty = i == 800u || i == 801u || i == 834u || i == 1207u || i == 1213u;
            if (after == before)
            {
                check(run == 3 && c == 4 && (i == 136 || i == 137), &files);
                ++equal;
            }
            if (after > before)
            {
                if (run == 3)
                {
                    U diff = after - before;
                    check(c == 4 || (c == 3 && ((empty && diff == 448) || (i == 1219 && diff == 99) ||
                                               (i == 1223 && diff == 433))), &files);
                    if (diff > maxima[c - 3]) maxima[c - 3] = diff;
                    penalties[c - 3] += diff;
                }
                else check(c == 3u && ((empty && after == before + 156u) ||
                              (i == 1223u && after == before + (run == 2 ? 154u : 140u))), &files);
                check(higher < N_HIGHER && strlen(key) < sizeof higher_key[0], &files);
                strcpy(higher_key[higher], key);
                higher_count[higher][0] = before;
                higher_count[higher][1] = after;
                higher++;
            }
        }
        row(&batches, 7u);
        check(is(&batches, 0u, group[c]), &batches);
        U listed[3];
        for (unsigned a = 0u; a < 3u; ++a)
        {
            listed[a] = number(&batches, a + 1u);
            if (a != 1)
            {
                matched_data[0][c][a / 2] = fresh[a];
                matched_data[1][c][a / 2] = listed[a];
            }
            check(listed[a] > 0u && listed[a] == number(&batches, 6u - a), &batches);
            total[0][a] += listed[a];
            if (units[c] == 1u) total[1][a] += listed[a];
            if (c == 3u || c == 4u)
            {
                total[2][a] += listed[a];
                single[a] += fresh[a];
            }
        }
        check(fresh[2] < fresh[0] && listed[2] < listed[0] && fresh[2] < fresh[1] && listed[2] < listed[1], &batches);
        printf("  %-9s  %" PRIu64 " / %" PRIu64 " / %" PRIu64 " (%+.3f%%), %" PRIu64 " / %" PRIu64 " / %" PRIu64 " (%+.3f%%)\n",
               group[c], fresh[0], fresh[1], fresh[2], 100.0 * ((double)fresh[2] / fresh[0] - 1.0),
               listed[0], listed[1], listed[2], 100.0 * ((double)listed[2] / listed[0] - 1.0));
    }
    check(higher == (run == 3 ? 78u : 6u) && equal == (run == 3 ? 2u : 0u), &files);
    if (run == 3)
    {
        check(maxima[0] == 448 && maxima[1] == 67 && penalties[0] == 2772 && penalties[1] == 1648, &files);
        puts("  1514 lower, two equal, 78 higher by 4420 instructions total");
    }
    finish(&files);
    finish(&batches);
    const char* const classes[] = { "all", "unity", "small" };
    for (unsigned i = 0u; i < 3u; ++i)
    {
        printf("  %s batches %" PRIu64 " / %" PRIu64 " / %" PRIu64 " (%+.3f%%)\n",
               classes[i], total[i][0], total[i][1], total[i][2], 100.0 * ((double)total[i][2] / total[i][0] - 1.0));
    }
    printf("  small fresh %" PRIu64 " / %" PRIu64 " / %" PRIu64 ", %u higher counts\n", single[0], single[1], single[2], higher);
}

// Validate the independent snapshots, including definitions whose own list need not
// be the list at the currently visible name. All queries count once per stored index.
static void merged_use(void)
{
    Reader details, names, lists, totals;
    open_table(&details, "merged/reuse/units.tsv", 34u);
    open_table(&names, "merged/reuse/names.tsv", 8u);
    open_table(&lists, "merged/reuse/lists.tsv", 14u);
    open_table(&totals, "merged/totals.tsv", M_COLS);
    const char* const kinds[] = { "typedef", "object", "prototype", "definition" };
    U requests[2][8], functions[2][8], base[8][34] = { 0 };
    for (unsigned c = 0u; c < 8u; ++c)
    {
        for (unsigned a = 0u; a < 2u; ++a)
        {
            row(&totals, M_COLS);
            requests[a][c] = number(&totals, M_IDENT);
            functions[a][c] = number(&totals, M_FNS);
        }
    }
    finish(&totals);
    U active = 0u, initial = 0u, full = 0u, result = 0u, lazy = 0u, late = 0u, own = 0u;
    for (unsigned a = 0u; a < 2u; ++a)
    {
        for (unsigned c = 0u; c < 8u; ++c)
        {
            U values[34] = { 0 };
            for (unsigned u = 0u; u < units[c]; ++u)
            {
                char key[80];
                snprintf(key, sizeof(key), "%s-%04u", group[c], u);
                row(&details, 34u);
                check(is(&details, 0, key) && is(&details, 1, arm[a]), &details);
                for (unsigned j = 2u; j < 34u; ++j) values[j] += number(&details, j);
                check(number(&details, 23) == number(&details, 24) &&
                      number(&details, 24) >= number(&details, 25) + number(&details, 27) &&
                      number(&details, 26) >= number(&details, 27), &details);
            }
            if (!a) memcpy(base[c], values, sizeof(values));
            memcpy(reached_merged[c][a], values, sizeof(values));
            U resolved = 0u;
            for (unsigned k = 0u; k < 4u; ++k)
            {
                const unsigned g = 2u + 5u * k;
                row(&names, 8u);
                check(is(&names, 0, group[c]) && is(&names, 1, arm[a]) && is(&names, 2, kinds[k]), &names);
                for (unsigned j = 0u; j < 5u; ++j) check(number(&names, 3u + j) == values[g + j], &names);
                check(values[g] == base[c][g] && values[g + 1] <= values[g] &&
                      values[g + 2] + values[g + 3] <= values[g] && values[g + 2] == values[g + 4], &names);
                resolved += values[g + 4];
                if (a)
                {
                    check(!values[g + 1], &names);
                    active += values[g];
                    initial += base[c][g + 1];
                    full += values[g + 2];
                    result += values[g + 3];
                }
            }
            row(&lists, 14u);
            check(corpus(&lists) == c && is(&lists, 1u, arm[a]), &lists);
            for (unsigned j = 2; j < 14; ++j) check(number(&lists, j) == values[j + 20], &lists);
            check(!values[32] && !values[33] && values[30] == functions[a][c] && resolved == requests[a][c], &lists);
            const unsigned common[] = { 25, 26, 28, 29, 30, 31 };
            for (unsigned j = 0u; j < sizeof(common) / sizeof(*common); ++j)
            {
                const unsigned index = common[j];
                check(values[index] == base[c][index], &lists);
            }
            if (a)
            {
                lazy += values[26];
                late += values[27];
                own += values[24] - values[27] - values[25];
            }
            else check(values[24] == values[27] + values[25], &lists);
        }
    }
    finish(&details);
    finish(&names);
    finish(&lists);
    printf("  %" PRIu64 " bindings, %" PRIu64 " typed initially at merge, %" PRIu64 " full and %" PRIu64 " result only, %" PRIu64 " neither\n",
           active, initial, full, result, active - full - result);
    printf("  %" PRIu64 " pending lists, %" PRIu64 " read later, %" PRIu64 " other deferred reads\n", lazy, late, own);
}

// Walk the raw hashes and their diagnostic rows together. A restored module is
// never used to turn a byte difference into a match.
static void merged_fields(const char* left, const char* right, const char* delta, const char* rows, unsigned files,
                          unsigned changed, unsigned count, unsigned vol, unsigned alias, bool member)
{
    Reader a, b, names, fields;
    open_table(&a, left, 0u);
    open_table(&b, right, 0u);
    open_table(&names, delta, 0u);
    open_table(&fields, rows, 0u);
    unsigned different = 0, n = 0, flags = 0, aliases = 0;
    if (count) row(&fields, 8u);
    for (unsigned i = 0u; i < files; ++i)
    {
        row(&a, 2u);
        row(&b, 2u);
        check(is(&b, 1u, a.fields[1]) && strlen(a.fields[0]) == 64u && strlen(b.fields[0]) == 64u, &b);
        bool unequal = !is(&b, 0u, a.fields[0]);
        check(unequal == (n < count && is(&fields, 0u, a.fields[1])), &fields);
        if (unequal)
        {
            row(&names, 1u);
            check(is(&names, 0u, a.fields[1]), &names);
            ++different;
        }
        while (n < count && is(&fields, 0u, a.fields[1]))
        {
            unsigned x, y;
            int length = -1;
            check(sscanf(fields.fields[7], "meta=%u:%u%n", &x, &y, &length) == 2 &&
                  length == (int)strlen(fields.fields[7]) && x == y, &fields);
            length = -1;
            check(sscanf(fields.fields[6], "alias=%u:%u%n", &x, &y, &length) == 2 &&
                  length == (int)strlen(fields.fields[6]), &fields);
            const bool add = is(&fields, 5u, "flags=0:16");
            check(add || is(&fields, 5u, "flags=0:0") || is(&fields, 5u, "flags=192:192"), &fields);
            check(x != y || add, &fields);
            if (add) check(is(&fields, 3u, "op=51") || (member && is(&fields, 3u, "op=52")), &fields);
            if (member && x != y)
            {
                check(is(&fields, 0u, "values-type_quals.ir") && is(&fields, 1u, "tq_deep_levels") &&
                      is(&fields, 3u, "op=51") && x == 13u && y == 0u && !add, &fields);
            }
            aliases += x != y;
            flags += add;
            if (++n < count) row(&fields, 8u);
        }
    }
    check(different == changed && n == count && flags == vol && aliases == alias, &fields);
    finish(&a);
    finish(&b);
    finish(&names);
    finish(&fields);
}

static void merged_ir(void)
{
    const char* const levels[] = { "O1", "O2", "O1-strict-on", "O2-strict-off" };
    const unsigned aliases[] = { 0, 108, 100, 0 };
    const unsigned files[] = { 2, 12, 12, 2 };
    for (unsigned i = 0; i < 4; ++i)
    {
        char before[128], after[128], delta[128], rows[128], path[128];
        snprintf(before, sizeof(before), "merged/hashes/extra-corrected-%s.sha256", levels[i]);
        snprintf(after, sizeof(after), "merged/hashes/extra-resolved-%s.sha256", levels[i]);
        snprintf(delta, sizeof(delta), "merged/ir/delta-%s.txt", levels[i]);
        snprintf(rows, sizeof(rows), "merged/ir/fields-%s.txt", levels[i]);
        merged_fields(before, after, delta, rows, 270, files[i], aliases[i] ? aliases[i] : 4u, 4, aliases[i], false);
        if (i < 2u)
        {
            snprintf(path, sizeof(path), "merged/hashes/extra-parent-%s.sha256", levels[i]);
            const Reader label = { .path = path };
            check(differences(path, before, 270, false) == 1u && differences(path, after, 270, false) == files[i] + 1u, &label);
        }
    }
    Reader objects;
    open_table(&objects, "merged/checks/objects.tsv", 6u);
    for (unsigned i = 0; i <= 3; ++i)
    {
        char path[128], reference[128];
        snprintf(path, sizeof(path), "merged/hashes/obj-extra-O%u.sha256", i);
        snprintf(reference, sizeof(reference), "merged/hashes/corrected-extra-O%u.sha256", i);
        const unsigned change = i != 0u;
        check(differences(path, reference, 273, false) == change, &objects);
        Reader x, y;
        open_table(&x, path, 0u);
        open_table(&y, reference, 0u);
        for (unsigned f = 0; f < 273u; ++f)
        {
            row(&x, 2u);
            row(&y, 2u);
            check((!is(&x, 0u, y.fields[0])) == (change && is(&x, 1u, "values-type_quals.o")), &x);
        }
        finish(&x);
        finish(&y);
        const char* const variants[] = { "corrected", "resolved", "early" };
        for (unsigned a = 0; a < (i ? 3u : 2u); ++a)
        {
            row(&objects, 6u);
            check(number(&objects, 0u) == i && is(&objects, 1u, variants[a]) &&
                  number(&objects, 2u) == 1594 && number(&objects, 3u) == 273 &&
                  number(&objects, 4u) == change && !number(&objects, 5u), &objects);
        }
    }
    finish(&objects);
    puts("  Supplemental O1 and O2 raw dumps, forced alias modes and four object levels reconciled");
}

static void merged_member_fix(void)
{
    for (unsigned level = 1u; level <= 2u; ++level)
    {
        const unsigned loads = level == 1u ? 217u : 105u;
        const unsigned stores = level == 1u ? 75u : 38u;
        const unsigned n = loads + stores;
        char path[128], other[128], delta[128], changes[128];
        snprintf(path, sizeof(path), "merged/hashes/b1-O%u.sha256", level);
        snprintf(other, sizeof(other), "merged/members/ir-O%u.sha256", level);
        snprintf(delta, sizeof(delta), "merged/members/ir-O%u.delta", level);
        snprintf(changes, sizeof(changes), "merged/members/ir-O%u.changes", level);
        merged_fields(path, other, delta, changes, 1594u, level == 1u ? 86u : 22u, n, n, 0, true);
        Reader r;
        open_table(&r, changes, 0);
        unsigned read = 0, written = 0;
        for (unsigned i = 0; i < n; ++i)
        {
            row(&r, 8u);
            read += is(&r, 3, "op=51");
            written += is(&r, 3, "op=52");
        }
        check(read == loads && written == stores, &r);
        finish(&r);
        snprintf(path, sizeof(path), "merged/hashes/extra-resolved-O%u.sha256", level);
        snprintf(other, sizeof(other), "merged/members/extra-O%u.sha256", level);
        snprintf(delta, sizeof(delta), "merged/members/extra-O%u.delta", level);
        snprintf(changes, sizeof(changes), "merged/members/extra-O%u.changes", level);
        merged_fields(path, other, delta, changes, 270u, 1, level == 1u ? 1u : 3u, level == 1u, level == 2u ? 3u : 0u, true);
    }
    for (unsigned i = 0; i < 4u; ++i)
    {
        for (unsigned extra = 0; extra < 2u; ++extra)
        {
            char before[128], after[128], names[128];
            if (extra) snprintf(before, sizeof(before), "merged/hashes/corrected-extra-O%u.sha256", i);
            else if (i == 2u) strcpy(before, "merged/hashes/objects.sha256");
            else snprintf(before, sizeof(before), "merged/hashes/obj-main-O%u.sha256", i);
            snprintf(after, sizeof(after), "merged/members/obj-%s-O%u.sha256", extra ? "extra" : "main", i);
            snprintf(names, sizeof(names), "merged/members/obj-%s-O%u.delta", extra ? "extra" : "main", i);
            Reader x, y, d;
            open_table(&x, before, 0);
            open_table(&y, after, 0);
            open_table(&d, names, 0);
            for (unsigned j = 0; j < (extra ? 273u : 1594u); ++j)
            {
                row(&x, 2);
                row(&y, 2);
                check(strlen(x.fields[0]) == 64u && strlen(y.fields[0]) == 64u && is(&x, 1, y.fields[1]), &x);
                if (!is(&x, 0, y.fields[0]))
                {
                    row(&d, 1);
                    check(!extra && i == 1u && is(&d, 0, x.fields[1]), &d);
                }
            }
            check(d.count == (!extra && i == 1u ? 4u : 0u), &d);
            finish(&x);
            finish(&y);
            finish(&d);
        }
    }
    Reader f;
    open_table(&f, "merged/members/changed-functions.tsv", 6u);
    for (unsigned i = 0; i < 8u; ++i)
    {
        row(&f, 6u);
        char name[96];
        check(strlen(f.fields[0]) < sizeof(name) - 3u, &f);
        strcpy(name, f.fields[0]);
        strcat(name, ".ir");
        Reader changes;
        open_table(&changes, "merged/members/ir-O1.changes", 0);
        unsigned r = 0, w = 0;
        for (unsigned j = 0; j < 292u; ++j)
        {
            row(&changes, 8);
            if (is(&changes, 0, name) && is(&changes, 1, f.fields[1]))
            {
                r += is(&changes, 3, "op=51");
                w += is(&changes, 3, "op=52");
            }
        }
        check(number(&f, 2) == r && number(&f, 3) == w && r + w > 0u, &f);
        finish(&changes);
    }
    finish(&f);
    member_controls(true);
    puts("  Separate member follow-up verified across four object levels, two IR levels and eight changed functions");
}

static int merged_compare_key(const void* x, const void* y)
{
    return strcmp((const char*)x, (const char*)y);
}

static void merged_list_reads(void)
{
    static char keys[6970][96], positions[5668][80], saved[5668][512];
    const char* const versions[] = { "before", "head" };
    Reader counts;
    open_table(&counts, "merged/lists/counts.tsv", 6u);
    for (unsigned a = 0; a < 2u; ++a)
    {
        Reader records, spans;
        open_table(&records, a ? "merged/lists/head-lists.txt" : "merged/lists/before-lists.txt", 0);
        open_table(&spans, a ? "merged/lists/head-spans.txt" : "merged/lists/before-spans.txt", 0);
        const unsigned n = a ? 5668u : 6970u;
        unsigned readers[256] = { 0 };
        for (unsigned i = 0u; i < n; ++i)
        {
            row(&records, 5u);
            char* suffix = strchr(records.fields[0], '.');
            check(suffix && !strcmp(suffix, ".o.log:wf_list") && strlen(records.fields[1]) == 1u, &records);
            ++readers[(unsigned char)records.fields[1][0]];
            *suffix = 0;
            const int len = snprintf(keys[i], sizeof(keys[i]), "%s %s %s %s\n", records.fields[0], records.fields[2],
                                     records.fields[3], records.fields[4]);
            check(len > 0 && len < (int)sizeof(keys[i]), &records);
        }
        finish(&records);
        if (a) check(readers['P'] == 4255u && readers['K'] == 1413u, &records);
        else check(readers['P'] == 5551u && readers['S'] == 1410u && readers['F'] == 9u, &records);
        qsort(keys, n, sizeof(keys[0]), merged_compare_key);
        unsigned i = 0, distinct = 0;
        U total = 0, once = 0;
        for (unsigned c = 0; c < 8u; ++c)
        {
            row(&counts, 6);
            check(is(&counts, 0, versions[a]), &counts);
            unsigned start = i, begin = distinct;
            U tokens = 0, unique_tokens = 0;
            size_t prefix = strlen(counts.fields[1]);
            while (i < n && !strncmp(keys[i], counts.fields[1], prefix) && keys[i][prefix] == '-')
            {
                const char* last = strrchr(keys[i], ' ');
                check(last != NULL, &records);
                const U length = strtoull(last + 1, NULL, 10);
                tokens += length;
                if (!i || strcmp(keys[i], keys[i - 1]))
                {
                    ++spans.count;
                    check(fgets(spans.line, sizeof(spans.line), spans.file) && !strcmp(keys[i], spans.line), &spans);
                    check(distinct < 5668u, &spans);
                    char* p = strchr(spans.line, ' ');
                    check(p && strchr(p + 1, ' '), &spans);
                    *p = 0;
                    int z = snprintf(positions[distinct], sizeof(positions[distinct]), "%s%s", spans.line, strchr(p + 1, ' '));
                    check(z > 0 && z < (int)sizeof(positions[0]), &spans);
                    ++distinct;
                    unique_tokens += length;
                }
                ++i;
            }
            check(i > start && i - start == number(&counts, 2) && distinct - begin == number(&counts, 3) &&
                  tokens == number(&counts, 4) && unique_tokens == number(&counts, 5), &counts);
            total += tokens;
            once += unique_tokens;
        }
        check(i == n && distinct == 5668u && once == 42325u && total == (a ? once : 52562u), &spans);
        finish(&spans);
        qsort(positions, distinct, sizeof(positions[0]), merged_compare_key);
        Reader words;
        open_table(&words, a ? "merged/lists/head-words.txt" : "merged/lists/before-words.txt", 0);
        for (unsigned j = 0; j < distinct; ++j)
        {
            ++words.count;
            check(fgets(words.line, sizeof(words.line), words.file) && strchr(words.line, '\n') &&
                  !strstr(words.line, "=unsupported"), &words);
            if (a) check(!strcmp(saved[j], words.line), &words);
            else
            {
                check(strlen(words.line) < sizeof(saved[j]), &words);
                strcpy(saved[j], words.line);
            }
            const size_t len = strlen(positions[j]) - 1u;
            check(!strncmp(positions[j], words.line, len) && words.line[len] == ' ', &words);
            unsigned tokens = 0;
            for (char* p = strtok(words.line, " \n"); p; p = strtok(NULL, " \n")) ++tokens;
            check(tokens == 4u + strtoul(strrchr(positions[j], ' ') + 1, NULL, 10), &words);
        }
        finish(&words);
    }
    finish(&counts);
    puts("  Parameter lists verified by offset, length, function and token spelling, 6970 reads reduced to 5668");
}

static void merged_generated(unsigned level)
{
#define GENERATED(name) (level == 1u ? "merged/generated/o1/" name : "merged/generated/" name)
    const char* const mode[] = { "parent", "resolved", "early" };
    const char* const suffix[] = { "o", "ir" };
    static char objects[3][2][1536][65];
    Reader summary;
    open_table(&summary, GENERATED("summary.tsv"), 7);
    for (unsigned g = 0; g < 3u; ++g)
    {
        const unsigned n = g < 2u ? 1536u : 512u;
        char name[24];
        snprintf(name, sizeof(name), "d%u", g + 1u);
        for (unsigned ir = 0; ir < 2u; ++ir)
        {
            char left[96], right[96];
            snprintf(left, sizeof(left), GENERATED("%s-parent-%s.sha256"), name, suffix[ir]);
            snprintf(right, sizeof(right), GENERATED("%s-resolved-%s.sha256"), name, suffix[ir]);
            const unsigned diff = differences(left, right, n, g < 2u);
            check(diff == (g == 0u ? 1344u : 0u), &summary);
            for (unsigned a = 0; a < 3u; ++a)
            {
                row(&summary, 7);
                check(is(&summary, 0, name) && is(&summary, 1, mode[a]) && is(&summary, 2, suffix[ir]) &&
                      number(&summary, 3) == n && number(&summary, 4) == (a ? diff : 0u) &&
                      number(&summary, 5) == (a ? 0u : diff) && number(&summary, 6) == (a ? 0u : diff), &summary);
            }
            if (ir && !g) merged_fields(left, right, GENERATED("d1.delta"), GENERATED("d1.changes"),
                                        1536u, 1344u, 2688u, 2688u, 0, false);
            if (!ir)
            {
                for (unsigned a = 0; a < 2u; ++a)
                {
                    Reader o;
                    open_table(&o, a ? right : left, 0);
                    for (unsigned i = 0; i < n; ++i)
                    {
                        row(&o, 2u);
                        char filename[48];
                        snprintf(filename, sizeof(filename), g == 2u ? "redecl%03u.o" : "decl%04u.o", i);
                        check(is(&o, 1, filename) && strlen(o.fields[0]) == 64u, &o);
                        memcpy(objects[g][a][i], o.fields[0], 65u);
                    }
                    finish(&o);
                }
            }
        }
    }
    finish(&summary);
    Reader flags;
    open_table(&flags, GENERATED("d1.changes"), 0u);
    for (unsigned i = 0u; i < 1536u; ++i)
    {
        check((strcmp(objects[0][0][i], objects[0][1][i]) != 0) == (i % 8u != 0u), &flags);
        if (i % 8u == 0u) continue;
        char file[40];
        snprintf(file, sizeof(file), "decl%04u.ir", i);
        for (unsigned j = 3; j <= 4; ++j)
        {
            row(&flags, 8);
            check(is(&flags, 0, file) && is(&flags, 1, "g") && number(&flags, 2) == j && is(&flags, 3, "op=51") &&
                  is(&flags, 4, "ty=4") && is(&flags, 5, "flags=0:16") && is(&flags, 6, level == 1u ? "alias=0:0" : "alias=3:3") && is(&flags, 7, "meta=4:4"), &flags);
        }
    }
    finish(&flags);
    const char* const driver[] = { "gcc", "clang", "parent", "resolved" };
    Reader direct;
    open_table(&direct, GENERATED("direct.tsv"), 4);
    char function[4][65], indirect[65];
    for (unsigned a = 0; a < 4u; ++a)
    {
        for (unsigned i = 0; i < 8u; ++i)
        {
            row(&direct, 4);
            char name[32];
            snprintf(name, sizeof(name), "decl%04u", i);
            check(is(&direct, 0, driver[a]) && is(&direct, 1, name) && strlen(direct.fields[2]) == 64u &&
                  strlen(direct.fields[3]) == 64u, &direct);
            if (!i) memcpy(function[a], direct.fields[3], 65u);
            if (a >= 2u) check(is(&direct, 2, objects[0][a - 2][i]), &direct);
            if (a == 2u && i == 1u) memcpy(indirect, direct.fields[3], 65u);
            check(is(&direct, 3, a == 2u && i ? indirect : function[a]), &direct);
        }
    }
    check(strcmp(indirect, function[2]) && !strcmp(function[2], function[3]), &direct);
    finish(&direct);
    Reader mixed, expected[3];
    open_table(&mixed, GENERATED("mixed.tsv"), 0);
    open_table(&expected[0], GENERATED("mixed-parent.sha256"), 0);
    open_table(&expected[1], GENERATED("mixed-resolved.sha256"), 0);
    open_table(&expected[2], GENERATED("mixed-early.sha256"), 0);
    unsigned changed = 0;
    unsigned count[3] = { 0 };
    for (unsigned i = 0; i < 768u; ++i)
    {
        row(&mixed, 2);
        unsigned g = 0, file = 0;
        int len = -1;
        check(sscanf(mixed.fields[1], "d%u/%*[^0-9]%u.c%n", &g, &file, &len) == 2 && len == (int)strlen(mixed.fields[1]) &&
              g > 0 && g <= 3u && file < (g == 3u ? 512u : 1536u), &mixed);
        ++count[--g];
        char item[32];
        snprintf(item, sizeof(item), "u%04u.c", i);
        check(is(&mixed, 0, item), &mixed);
        item[6] = 'o';
        for (unsigned a = 0; a < 3u; ++a)
        {
            Reader* r = &expected[a];
            row(r, 2);
            check(is(r, 0, objects[g][a != 0][file]) && is(r, 1, item), r);
        }
        changed += !is(&expected[0], 0, expected[1].fields[0]);
    }
    check(changed == 224u && count[0] == 256u && count[1] == 256u && count[2] == 256u, &mixed);
    finish(&mixed);
    for (unsigned a = 0; a < 3u; ++a) finish(&expected[a]);
    printf("  O%u, 3584 generated IR and object pairs, 2688 volatile loads and 768 mixed inputs reconciled\n", level);
#undef GENERATED
}

static void merged_trials(void)
{
    Reader history;
    open_table(&history, "merged/checks/history.tsv", 5u);
    const char* const version[] = { "parent", "corrected", "resolved", "early" };
    char digest[65];
    for (unsigned i = 0; i < 8; ++i)
    {
        row(&history, 5u);
        check(is(&history, 0, version[i / 2u]) && number(&history, 1) == (i % 2u ? 64u : 0u) &&
              number(&history, 2) == 1u && number(&history, 3) == 4u && strlen(history.fields[4]) == 64u, &history);
        if (!i) memcpy(digest, history.fields[4], sizeof(digest));
        check(is(&history, 4, digest), &history);
    }
    finish(&history);
    const unsigned masks[] = { 0, 1, 2, 3, 4, 5, 8, 10, 15 };
    Reader first, runs;
    open_table(&first, "merged/origin/counts.tsv", 5);
    open_table(&runs, "merged/origin/repeats.tsv", 5);
    char hashes[2][65];
    U total[2][9] = { 0 };
    for (unsigned pass = 1; pass <= 5; ++pass)
    {
        for (unsigned i = 0; i < 2; ++i)
        {
            U trial[9];
            for (unsigned j = 0u; j < 9; ++j)
            {
                const unsigned k = pass % 2u ? j : 8u - j;
                row(&runs, 5);
                check(corpus(&runs) == 1u - i && number(&runs, 1) == pass &&
                      number(&runs, 2) == masks[k] && strlen(runs.fields[4]) == 64u, &runs);
                trial[k] = number(&runs, 3);
                if (pass == 1u)
                {
                    row(&first, 5);
                    check(is(&first, 0, runs.fields[0]) && number(&first, 1) == masks[k] &&
                          number(&first, 2) == trial[k] && is(&first, 3, runs.fields[4]), &first);
                    if (!k) memcpy(hashes[i], first.fields[3], sizeof(hashes[i]));
                }
                check(is(&runs, 4, hashes[i]), &runs);
            }
            for (unsigned k = 1; k < 9; ++k)
            {
                check(trial[k] >= trial[0] && (trial[k] == trial[0]) == (!i && masks[k] == 4u), &runs);
                total[i][k] += trial[k] - trial[0];
            }
        }
    }
    finish(&runs);
    finish(&first);
    const unsigned sums[9][2] = {
        { 0, 0 }, { 538659, 2917093 }, { 351699, 385233 }, { 887480, 3325734 }, { 0, 304055 },
        { 538673, 3219715 }, { 7165169, 12945474 }, { 7520275, 13283944 }, { 8051884, 16484923 }
    };
    for (unsigned i = 0; i < 9; ++i)
        check(total[0][i] == sums[i][0] && total[1][i] == sums[i][1], &runs);
    printf("  Five alternating passes, all main-file names requested early, shell +%.1f, SQLite +%.1f\n",
           (double)total[0][5] / 5.0, (double)total[1][5] / 5.0);
}
static void merged_type_paths(void)
{
    Reader paths, values, clang, lost, flags, density, exec, paired, reused, repeat;
    open_table(&paired, "merged/checks/density-matched.tsv", 11u);
    open_table(&reused, "merged/trials/reused-output.tsv", 11u);
    open_table(&repeat, "merged/trials/new-vs-reused.tsv", 3u);
    for (unsigned i = 1; i <= 3; ++i)
    {
        row(&repeat, 3u);
        check(number(&repeat, 0) == i && number(&repeat, 1) == 28426182 &&
              number(&repeat, 2) == number(&repeat, 1) + 391, &repeat);
    }
    finish(&repeat);
    open_table(&paths, "merged/checks/type-paths.tsv", 9u);
    open_table(&values, "merged/checks/type-access.tsv", 12u);
    open_table(&clang, "merged/checks/type-clang.tsv", 6u);
    open_table(&lost, "merged/checks/type-missing.tsv", 5u);
    open_table(&flags, "merged/checks/type-flags.txt", 0u);
    open_table(&density, "merged/checks/density.tsv", 13u);
    open_table(&exec, "merged/checks/type-exec.tsv", 5u);
    unsigned checks = 0u;
    for (unsigned i = 0; i < 6; ++i)
    {
        row(&paths, 9u);
        check(number(&paths, 0) == i / 2 && number(&paths, 1) == (i % 2) * 64u && number(&paths, 2) == 1024, &paths);
        for (unsigned j = 3; j < 9; ++j)
        {
            check(number(&paths, j) == 1024, &paths);
            checks += 1024;
        }
    }
    const unsigned uses[] = { 0, 1, 16, 256, 1024 };
    const char* names[] = { "parent", "corrected", "resolved", "early" };
    unsigned loads = 0, stores = 0, v = 0, atomic = 0, missing = 0, calls = 0, objects = 0;
    for (unsigned s = 0, j = 0; s < 5; ++s)
    {
        const unsigned k = uses[s];
        // The query order is a permutation modulo 1024. Recompute all
        // expectations from the argument to the declaration generator.
        for (; j < k; ++j)
        {
            const unsigned n = (621u * j + 117u) % 1024u;
            const unsigned top = (n >> 7) & 1u, ptr = (n >> 4) & 1u, base = (n >> 1) & 1u;
            const unsigned a = (n >> 2) & 1u;
            row(&clang, 6u);
            check(number(&clang, 0) == n && number(&clang, 1) == 5 * top + 4 * ptr &&
                  number(&clang, 2) == 4 * base && number(&clang, 3) == top &&
                  number(&clang, 4) == 4 * a && number(&clang, 5) == 4 * a * base, &clang);
            loads += 13 + top;
            stores += top;
            v += 5 * top + 4 * (ptr + base);
            atomic += 4 * a;
            for (unsigned pos = 6; pos <= 7; ++pos)
            {
                if (top || !(pos == 6 ? ptr : base)) continue;
                ++missing;
                char key[32];
                snprintf(key, sizeof(key), "query%u", n);
                row(&lost, 5u);
                row(&flags, 8u);
                check(is(&lost, 0, key) && number(&lost, 2) == pos && number(&lost, 3) == 1 &&
                      number(&lost, 4) == 0, &lost);
                const bool aa = (pos == 7 && a);
                check(is(&flags, 1, key) && number(&flags, 2) == number(&lost, 1) &&
                      is(&flags, 3, aa ? "op=58" : "op=51") &&
                      is(&flags, 4, pos == 6 ? "ty=7" : "ty=4") &&
                      is(&flags, 5, aa ? "flags=192:208" : "flags=0:16") &&
                      is(&flags, 6, "alias=0:0") && is(&flags, 7, pos == 6 ? "meta=8:8" : "meta=4:4"), &flags);
            }
        }
        char hashes[2][2][2][65];
        U work[2][4] = { 0 };
        for (unsigned d = 0; d < 2; ++d)
        {
            for (unsigned level = 1; level <= 2; ++level)
            {
                for (unsigned b = 0; b < 4; ++b)
                {
                    const unsigned miss = level == 1 && b < 2 ? missing : 0;
                    row(&values, 12u);
                    check(is(&values, 0, names[b]) && number(&values, 1) == k &&
                          number(&values, 2) == d && number(&values, 3) == level &&
                          number(&values, 4) == k && number(&values, 5) == loads &&
                          number(&values, 6) == stores && number(&values, 7) == v - miss &&
                          number(&values, 8) == atomic && number(&values, 9) == miss &&
                          !number(&values, 10) && !number(&values, 11), &values);
                    for (unsigned t = 0; t < 2; ++t)
                    {
                        row(&density, 13u);
                        check(number(&density, 0) == k && number(&density, 1) == d &&
                              number(&density, 2) == level && is(&density, 3, names[b]) &&
                              number(&density, 4) == 64u * t && number(&density, 5) > 0 &&
                              number(&density, 6) == (b < 2 ? 1025 : b == 2 ? 0 : 2049) + k &&
                              number(&density, 7) == (b < 2 ? 0u : 1792u) &&
                              number(&density, 9) >= number(&density, 8), &density);
                        if (level == 2)
                        {
                            check(number(&density, 10) > 0, &density);
                        }
                        else check(is(&density, 10, "-"), &density);
                        for (unsigned h = 0; h < 2; ++h)
                        {
                            char* dst = hashes[level - 1][b / 2][h];
                            check(strlen(density.fields[11 + h]) == 64u, &density);
                            if (!d && !t && !(b % 2))
                                memcpy(dst, density.fields[11 + h], 65u);
                            check(is(&density, 11 + h, dst), &density);
                        }
                    }
                }
                for (unsigned h = 0; h < 2; ++h)
                {
                    bool eq = !strcmp(hashes[level - 1][0][h], hashes[level - 1][1][h]);
                    check(eq == (level == 2 || k == 0 || (h == 0 && k == 1)), &density);
                }
            }
            for (unsigned t = 0; t < 2; ++t)
            {
                row(&paired, 11);
                row(&reused, 11);
                check(number(&paired, 0) == k && number(&paired, 1) == d &&
                      number(&paired, 2) == t * 64, &paired);
                for (unsigned b = 0; b < 11; ++b)
                {
                    U n = number(&paired, b);
                    if (b >= 3)
                    {
                        check(n == number(&paired, 13u - b), &paired);
                        if (!t && b <= 6) work[d][b - 3] = n;
                    }
                    const bool overwrite = b >= 3 && (s || d || t || b != 3);
                    check(number(&reused, b) == n + (overwrite ? 391 : 0), &reused);
                }
            }
            row(&exec, 5u);
            check(number(&exec, 0) == k && is(&exec, 1, d == 0 ? "gcc" : "clang") &&
                  number(&exec, 2) == 32 && number(&exec, 3) == 32u * k && number(&exec, 4) == 0, &exec);
            calls += 32u * k;
            objects += 32u;
        }
        printf("Demand %4u of 1024, O2 instruction change, typeof %+.3f%%, typedef %+.3f%%\n",
               k, 100. * ((double)work[0][2] / work[0][0] - 1.), 100. * ((double)work[1][2] / work[1][0] - 1.));
    }
    finish(&paths);
    finish(&values);
    finish(&clang);
    finish(&lost);
    finish(&flags);
    finish(&density);
    finish(&paired);
    finish(&reused);
    finish(&exec);
    check(checks == 36864 && missing == 512 && v == 6656 && atomic == 2048 &&
          objects == 320 && calls == 83008, &exec);
    printf("Type paths %u checks, %u added required volatile flags at O1, %u runs, %u calls\n",
           checks, missing, objects, calls);
}
static unsigned merged_symbol_group(const char* name)
{
    if (strncmp(name, "wf_opt_", 7u)) return 2;
    name += 7;
    const char* old[] = {
        "parse_", "record_file_decl", "record_typedef_struct", "record_struct_fields", "can_defer_decl",
        "materialize_all_pending", "materialize_deps_in_range", "materialize_ident", "find_matching_rparen",
        "param_declarator", "type_from_wftype", NULL
    };
    const char* next[] = {
        "project", "use_expr_decl", "note_decl", "note_file", "note_record", "note_param_quals", "note_result_quals",
        "binding_type", "field_type", "ident_type", "resolve_ident", "resolve_field", "param_type",
        "touch_struct", "use_typedef", "materialize_proto", "alias_layer", "alias_matches", NULL
    };
    for (unsigned i = 0; old[i]; ++i)
        if (!strncmp(name, old[i], strlen(old[i]))) return 0;
    for (unsigned i = 0; next[i]; ++i)
        if (!strncmp(name, next[i], strlen(next[i]))) return 3;
    if (!strcmp(name, "intern_type") || !strcmp(name, "make_func")) return 1;
    return 2;
}

static void merged_profile(unsigned run)
{
    Reader summaries, functions, negative, paths;
    const unsigned cases = run == 3 ? N_HIGHER : 6;
    U strings[N_HIGHER][2][2] = { 0 };
    U totals[3][2] = { 0 };
    open_table(&summaries, POST_MERGE(run, "profile-totals.tsv"), 10);
    if (run != 3) open_table(&negative, POST_MERGE(run, "checks/negative.tsv"), 7);
    for (unsigned i = 0; i < 16 + cases; ++i)
    {
        char key[80], path[144];
        if (i < 16) snprintf(key, sizeof key, "%s-%s", i < 8 ? "obj" : "batch", group[i % 8]);
        else snprintf(key, sizeof key, "obj-%s", higher_key[i - 16]);
        row(&summaries, 10);
        check(is(&summaries, 0, key), &summaries);
        snprintf(path, sizeof path, POST_MERGE(run, "profile/%s.tsv"), key);
        open_table(&functions, path, 4);
        U sums[3][2] = { 0 };
        char last[256] = { 0 };
        for (U j = 0; j < number(&summaries, 3); ++j)
        {
            row(&functions, 4);
            const char* symbol = functions.fields[0];
            check(strlen(symbol) < sizeof last && strcmp(last, symbol) < 0, &functions);
            strcpy(last, symbol);
            unsigned family = merged_symbol_group(symbol);
            const U b = number(&functions, 1), h = number(&functions, 2);
            char change[64];
            snprintf(change, sizeof change, "%" PRId64, (int64_t)h - (int64_t)b);
            check(is(&functions, 3, change) && (b || h), &functions);
            if (family == 0) check(h == 0, &functions);
            if (family == 3)
            {
                check(b == 0, &functions);
                family = 0;
            }
            sums[family][0] += b;
            sums[family][1] += h;
            if (i >= 16 && (!strcmp(symbol, "strlen") || !strcmp(symbol, "memchr")))
            {
                unsigned which = !strcmp(symbol, "memchr");
                strings[i - 16][0][which] = b;
                strings[i - 16][1][which] = h;
            }
        }
        finish(&functions);
        U base_native = 0;
        for (unsigned a = 0; a < 2; ++a)
        {
            const U count = number(&summaries, 1 + a);
            check(count == sums[0][a] + sums[1][a] + sums[2][a], &summaries);
            for (unsigned b = 0; b < 3; ++b)
            {
                check(sums[b][a] == number(&summaries, 4 + 2 * b + a), &summaries);
                if (i >= 8 && i < 16) totals[b][a] += sums[b][a];
            }
            if (i < 16) check(count == matched_data[i / 8][i % 8][a], &summaries);
            else check(count == higher_count[i - 16][a], &summaries);
            if (i >= 16 && run != 3)
            {
                row(&negative, 7);
                check(is(&negative, 0, key + 4) && is(&negative, 2, arm[a]) &&
                      number(&negative, 1) == (i == 21 ? 935u : 0u) &&
                      number(&negative, 3) == number(&summaries, 2) - number(&summaries, 1) &&
                      number(&negative, 4) <= number(&negative, 5) && number(&negative, 6) == count, &negative);
                if (!a) base_native = number(&negative, 4);
                else check(number(&negative, 4) == base_native + (i == 21 ? (run == 2 ? 155u : 141u) : 159u), &negative);
            }
        }
    }
    finish(&summaries);
    if (run != 3) finish(&negative);
    puts("Driver instruction attribution, eight batches, including inlined code in its caller");
    for (unsigned b = 0; b < 3; ++b)
        printf("  %-14s %" PRIu64 " to %" PRIu64 " (%+" PRId64 ")\n",
               b == 0 ? "reader" : b == 1 ? "intern/make" : "other", totals[b][0], totals[b][1],
               (int64_t)totals[b][1] - (int64_t)totals[b][0]);
    open_table(&paths, POST_MERGE(run, "profile/strings.tsv"), 16);
    U before[N_HIGHER][16] = { 0 };
    U costs_added[2] = { 0 }, extra_loops[2] = { 0 };
    const char* tag = run == 3 ? "release" : run == 2 ? "latest" : "resolved";
    const U costs[] = { 9, 5, 5, 6, 2, 18, 2, 6, 3, 2, 3, 9 };
    for (unsigned a = 0; a < 2; ++a)
    {
        for (unsigned i = 0; i < cases; ++i)
        {
            const char* name = higher_key[i];
            row(&paths, 16u);
            check(is(&paths, 0, name) && is(&paths, 1, a ? tag : "parent"), &paths);
            U computed[2] = { 0 };
            for (unsigned j = 4; j < 16; ++j)
            {
                const U n = number(&paths, j);
                computed[j >= 8] += n * costs[j - 4];
                if (!a) before[i][j] = n;
                else if (j == 4 || j == 8) check(n == before[i][j], &paths);
                else if (run == 3)
                {
                    if (j == 6 || j == 11)
                    {
                        check(n > before[i][j], &paths);
                        extra_loops[j == 11] += n - before[i][j];
                    }
                }
                else if (j == 6) check(n == before[i][j] + 21u, &paths);
                else if (j == 11) check(n == before[i][j] + (i == 5 ? 2u : 3u), &paths);
            }
            if (run == 3 && a)
            {
                U slower = 0;
                for (unsigned j = 0; j < 2; ++j)
                {
                    check(computed[j] > strings[i][0][j], &paths);
                    const U added = computed[j] - strings[i][0][j];
                    costs_added[j] += added;
                    slower += added;
                }
                check(slower > higher_count[i][1] - higher_count[i][0], &paths);
            }
            for (unsigned j = 0; j < 2; ++j)
                check(computed[j] == strings[i][a][j] && computed[j] == number(&paths, j + 2), &paths);
        }
    }
    finish(&paths);
    if (run == 3)
    {
        check(costs_added[0] == 24024 && costs_added[1] == 2274 &&
              extra_loops[0] == 4004 && extra_loops[1] == 135, &paths);
        puts("78 higher fresh counts, unchanged calls, strlen +24024, memchr +2274, rest -21878");
    }
    else puts("Six higher fresh counts, both string-call counts unchanged and every string block accounted for");
}
static void merged_prefill(bool frontend)
{
    Reader slots, data, matched, drivers, bytes;
    open_table(&slots, frontend ? "frontend/prefill/slots.tsv" : "merged/prefill/slots.tsv", 6);
    open_table(&data, frontend ? "frontend/prefill/counts.tsv" : "merged/prefill/counts.tsv", 8);
    open_table(&matched, frontend ? "frontend/prefill/matched.tsv" : "merged/prefill/matched.tsv", 13);
    open_table(&drivers, frontend ? "frontend/prefill/drivers.sha256" : "merged/prefill/drivers.sha256", 0);
    open_table(&bytes, frontend ? "frontend/prefill/cmp-octal.txt" : "merged/prefill/cmp-octal.txt", 0);
    const unsigned masks[] = { 0, 1, 2, 4, 8, 15 };
    char code[65];
    for (unsigned i = 0; i < 6; ++i)
    {
        char path[64];
        const unsigned mask = masks[i];
        for (unsigned k = 0; k < 2; ++k)
        {
            snprintf(path, sizeof path, "%u/%s", mask, k ? "code" : "buster-opt");
            row(&drivers, 2);
            check(strlen(drivers.fields[0]) == 64 && is(&drivers, 1, path), &drivers);
            if (k)
            {
                if (!i) memcpy(code, drivers.fields[0], sizeof code);
                check(is(&drivers, 0, code), &drivers);
            }
        }
        if (i)
        {
            row(&bytes, 4);
            char octal[16];
            snprintf(octal, sizeof octal, "%o", 16 + mask);
            check(number(&bytes, 0) == mask && number(&bytes, 1) == (frontend ? 6238721 : 6234625) &&
                  is(&bytes, 2, "20") && is(&bytes, 3, octal), &bytes);
        }
    }
    finish(&drivers);
    finish(&bytes);
    U total[4] = { 0 }, by_mask[6] = { 0 };
    unsigned seen = 0;
    for (unsigned i = 0; i < 8; ++i)
    {
        row(&matched, 13);
        row(&data, 8);
        unsigned c = corpus(&matched);
        check(!(seen & (1u << c)) && corpus(&data) == c && number(&data, 1) == matched_data[1][c][1], &data);
        seen |= 1u << c;
        U counts[4] = { 0 };
        U last = 0;
        for (unsigned j = 0; j < units[c]; ++j)
        {
            row(&slots, 6);
            check(corpus(&slots) == c && number(&slots, 1) == j &&
                  number(&slots, 2) >= number(&slots, 3) + number(&slots, 4) &&
                  number(&slots, 2) >= last, &slots);
            last = number(&slots, 2);
            for (unsigned k = 0; k < 4; ++k) counts[k] += number(&slots, k + 2);
        }
        U bindings = 0;
        for (unsigned k = 0; k < 4; ++k)
        {
            bindings += reached_merged[c][1][2u + k * 5u];
            total[k] += counts[k];
        }
        check(counts[1] + counts[2] == bindings && counts[2] >= reached_merged[c][1][26], &slots);
        for (unsigned j = 0; j < 6; ++j)
        {
            const U n = number(&matched, j + 1);
            check(n > 0 && n == number(&matched, 12 - j), &matched);
            by_mask[j] += n;
        }
        check(number(&matched, 6) > number(&matched, 1), &matched);
        printf("  %-10s %" PRIu64 " positions, force all %+.3f%%\n",
               group[c], counts[0], 100. * ((double)number(&matched, 6) / number(&matched, 1) - 1.));
    }
    check(seen == 255u && total[0] == 16466597 && total[1] == 104296 && total[2] == 271725 &&
          total[3] == 10613 && by_mask[5] - by_mask[0] == (frontend ? 29986575 : 29968348), &slots);
    printf("Ready %" PRIu64 ", pending %" PRIu64 ", forcing all costs %" PRIu64 " extra instructions\n",
           total[1], total[2], by_mask[5] - by_mask[0]);
    finish(&slots);
    finish(&data);
    finish(&matched);
}
static void merged_headers(unsigned run)
{
    Reader data, paths, hashes;
    const char* types[] = { "aliases", "complete", "declarations", "globals", "inline", "plain", "scalars" };
    const unsigned sizes[] = { 0, 32, 256, 1024, 4096 };
    open_table(&data, POST_MERGE(run, "header-counts.tsv"), M_COLS - 2);
    open_table(&paths, POST_MERGE(run, "checks/headers-matched.tsv"), 5);
    open_table(&hashes, "merged/hashes/headers.sha256", 0);
    U total = 0, tokens = 0, fields = 0;
    puts("Generated headers, 35 matched pairs");
    for (unsigned i = 0; i < 7; ++i)
    {
        for (unsigned j = 0; j < 5; ++j)
        {
            char key[80];
            unsigned n = sizes[j], fn = i == 4 ? n : 0, cb = i == 1 || i == 2 ? n : 0;
            snprintf(key, sizeof key, "%s-%04u", types[i], n);
            U v[2][M_COLS] = { 0 };
            for (unsigned a = 0; a < 2; ++a) merged_unit(&data, key, a, v);
            total += v[0][M_PARSE];
            tokens += v[0][M_READ_TOKENS];
            fields += v[0][M_FIELDS];
            const U* x = v[1];
            check(x[M_TYPES] == 28 && x[M_SIGS] == 1 && x[M_ATTRIBUTES] == 1 + cb && x[M_BYTES] == 110 + 128 * fn &&
                  x[M_FNS] == 1 + fn && x[M_DEFERRED] == fn && x[M_BODY] == 18 + 10 * fn && x[M_MAKE] == 1 &&
                  x[M_PARAM] == 2 && x[M_FIELD] == 2 && x[M_PROJECT] == 4 && !x[M_IDENT] &&
                  x[M_FALLBACK] + x[M_REFS] == 0, &data);
            row(&paths, 5);
            check(is(&paths, 0, key) && number(&paths, 1) == number(&paths, 4) &&
                  number(&paths, 2) == number(&paths, 3) && number(&paths, 1) > number(&paths, 2), &paths);
            if (j == 4)
                printf("  %-19s %" PRIu64 " reads %" PRIu64 " tokens %+.3f%%\n", key, v[0][M_PARSE],
                       v[0][M_READ_TOKENS], 100. * ((double)number(&paths, 2) / number(&paths, 1) - 1.));
            for (unsigned h = 0; h < 2; ++h)
            {
                char name[96];
                snprintf(name, sizeof name, "%s.%s", key, h ? "o" : "ir");
                row(&hashes, 2);
                check(strlen(hashes.fields[0]) == 64 && is(&hashes, 1, name), &hashes);
            }
        }
    }
    check(total == 51273 && tokens == 606660 && fields == 5443, &data);
    finish(&data);
    finish(&paths);
    finish(&hashes);
}

static void check_frame(Reader* r, const char* unit, U fn, U slot, unsigned prev)
{
    for (unsigned i = 0; i < 2; ++i)
    {
        row(r, 5);
        check(is(r, 0, unit) && number(r, 1) == fn && number(r, 2) == slot &&
              number(r, 3) == (i ? 0 : prev) && number(r, 4) == (i ? 2 : prev + 1), r);
    }
}

static void merged_frames(bool extra)
{
    const unsigned count = extra ? 273 : 1594;
    const U expected_ok = extra ? 12829 : 12200, expected_refused = extra ? 1560 : 95;
    Reader snapshots, bodies, attempts, raw, live, inputs;
    open_table(&snapshots, extra ? "merged/production/bytes-extra.tsv" : "merged/production/bytes-main.tsv", 8);
    open_table(&bodies, extra ? "merged/production/current-extra.tsv" : "merged/production/current-main.tsv", 8);
    open_table(&attempts, extra ? "merged/production/attempts-extra-1.tsv" : "merged/production/attempts-main-1.tsv", 8);
    if (extra)
    {
        open_table(&raw, "merged/production/different.tsv", 5);
        open_table(&live, "merged/production/current-different.tsv", 5);
    }
    else
    {
        open_table(&inputs, "inputs.tsv", 0);
    }
    U total[8] = { 0 }, raw_total = 0, fixes = 0, rewritten = 0, changed = 0;
    for (unsigned u = 0; u < count; ++u)
    {
        row(&snapshots, 8);
        row(&bodies, 8);
        const char* key = bodies.fields[0];
        // Split at a unit boundary to keep each table under one megabyte.
        if (is(&bodies, 0, extra ? "values-generic_arms" : "musl1336-1071"))
        {
            finish(&attempts);
            open_table(&attempts, extra ? "merged/production/attempts-extra-2.tsv" : "merged/production/attempts-main-2.tsv", 8);
        }
        check(is(&snapshots, 0, key), &snapshots);
        if (!extra)
        {
            row(&inputs, 2);
            check(is(&inputs, 0, key), &inputs);
        }
        U got[8] = { 0 };
        const U built = number(&bodies, 1), refused = number(&bodies, 2);
        check(built <= expected_ok && refused <= expected_refused, &bodies);
        const U current = number(&bodies, 7);
        check(current <= built && current == number(&bodies, 4) + number(&bodies, 5) && !number(&bodies, 6), &bodies);
        unsigned prior = is(&bodies, 0, "values-type_quals") ? 0 : 1;
        check(number(&bodies, 4 + prior) == current && (extra || !current), &bodies);
        U cursor = 0, fn = 0, slot = 0;
        for (U j = 0; j < built + refused; ++j)
        {
            row(&attempts, 8);
            check(is(&attempts, 0, key) && is(&attempts, 7, "="), &attempts);
            if (is(&attempts, 2, "refused"))
            {
                check(is(&attempts, 4, "-") && is(&attempts, 5, "=") && is(&attempts, 6, "="), &attempts);
                ++got[2];
                continue;
            }
            ++got[1];
            check(number(&attempts, 2) > 0 && number(&attempts, 3) > 0 && strlen(attempts.fields[4]) == 64, &attempts);
            got[3] += number(&attempts, 3);
            if (is(&attempts, 5, "=") && is(&attempts, 6, "=")) continue;
            check(extra && current && is(&attempts, 6 - prior, "=") &&
                  strlen(attempts.fields[5 + prior]) == 64 && !is(&attempts, 5 + prior, attempts.fields[4]), &attempts);
            ++got[4 + prior];
            ++got[7];
            const U fi = number(&attempts, 1), s = number(&attempts, 2);
            check_frame(&raw, key, fi, s, prior);
            if (cursor < current)
            {
                if (!slot)
                {
                    row(&live, 5);
                    fn = number(&live, 1);
                    slot = number(&live, 2);
                    check(is(&live, 0, key) && slot && number(&live, 3) == prior && number(&live, 4) == prior + 1, &live);
                }
                if (fi == fn && s == slot)
                {
                    ++cursor;
                    row(&live, 5);
                    check(is(&live, 0, key) && number(&live, 1) == fn && number(&live, 2) == slot &&
                          !number(&live, 3) && number(&live, 4) == 2, &live);
                    slot = 0;
                }
            }
        }
        check(cursor == current && built == got[1] && refused == got[2] &&
              number(&bodies, 3) <= got[3] && (!built == !number(&bodies, 3)), &bodies);
        for (unsigned i = 1; i < 8; ++i)
        {
            check(got[i] == number(&snapshots, i), &snapshots);
            total[i] += number(&bodies, i);
        }
        raw_total += got[3];
        fixes += got[4];
        rewritten += got[5];
        changed += current != 0;
    }
    check(total[1] == expected_ok && total[2] == expected_refused && total[6] == 0, &bodies);
    if (extra)
    {
        check(raw_total == UINT64_C(6700479073) && total[3] == 867785273 && changed == 13 &&
              fixes == 10 && rewritten == 300 && total[4] == 1 && total[5] == 80 && total[7] == 81, &bodies);
        finish(&raw);
        finish(&live);
    }
    else
    {
        check(raw_total == UINT64_C(68680212288) && total[3] == UINT64_C(4304099682) &&
              !changed && !fixes && !rewritten, &bodies);
        finish(&inputs);
    }
    printf("O2 %-6s %u units, %" PRIu64 " live bodies (%" PRIu64 " bytes), %" PRIu64 " refusals, "
           "%" PRIu64 " prerequisite and %" PRIu64 " rewrite differences\n",
           extra ? "extra" : "main", count, total[1], total[3], total[2], total[4], total[5]);
    finish(&snapshots);
    finish(&bodies);
    finish(&attempts);
}

static void merged_production(void)
{
    merged_frames(false);
    merged_frames(true);
    Reader old, new, fields, extracted, standalone, overlap;
    open_table(&old, "merged/production/extracted-before.sha256", 0);
    open_table(&new, "merged/production/extracted-after.sha256", 0);
    open_table(&fields, "merged/production/current-flags.txt", 0);
    open_table(&extracted, "merged/production/extracted-fields.txt", 0);
    open_table(&standalone, "merged/ir/fields-O2.txt", 0);
    unsigned bodies = 0, flags = 0;
    for (unsigned i = 0; i < 111; ++i)
    {
        row(&fields, 8);
        if (!bodies || !is(&old, 1, fields.fields[0]))
        {
            row(&old, 2);
            row(&new, 2);
            check(is(&old, 1, fields.fields[0]) && is(&new, 1, fields.fields[0]) &&
                  strlen(old.fields[0]) == 64 && strlen(new.fields[0]) == 64 && !is(&old, 0, new.fields[0]), &fields);
            ++bodies;
        }
        if (i >= 108)
        {
            const unsigned index[] = { 3, 4, 10 };
            check(is(&fields, 0, "values-type_quals-00005.ir") && is(&fields, 1, "tq_old") &&
                  number(&fields, 2) == index[i - 108], &fields);
            continue;
        }
        row(&extracted, 8);
        row(&standalone, 8);
        for (unsigned j = 0; j < 8; ++j)
        {
            check(is(&extracted, j, fields.fields[j]), &fields);
            if (j) check(is(&standalone, j, fields.fields[j]), &fields);
        }
        char* suffix = strrchr(fields.fields[0], '-');
        check(suffix && strlen(suffix) == 9 && !strcmp(suffix + 6, ".ir"), &fields);
        strcpy(suffix, ".ir");
        check(is(&standalone, 0, fields.fields[0]), &fields);
        unsigned a, b;
        check(sscanf(fields.fields[6], "alias=%u:%u", &a, &b) == 2 && a != b, &fields);
        check(sscanf(fields.fields[5], "flags=%u:%u", &a, &b) == 2 && (a == b || (a == 0 && b == 16)), &fields);
        flags += a != b;
    }
    check(bodies == 81 && flags == 4, &fields);
    finish(&old);
    finish(&new);
    finish(&fields);
    finish(&extracted);
    finish(&standalone);
    open_table(&overlap, "merged/production/overlap.tsv", 9);
    const unsigned slot[] = { 36, 51, 57 }, offset[] = { 3196, 1276, 76 };
    for (unsigned i = 0; i < 4; ++i)
    {
        char key[100];
        snprintf(key, sizeof key, "values-always_inline%s-0007%u.ir", i < 2 ? "" : "_needed", 3 + i % 2);
        U pos[2] = { 0, 0 };
        for (unsigned j = 0; j < 3; ++j)
        {
            for (unsigned k = 0; k < 2; ++k)
            {
                row(&overlap, 9);
                if (j == 0) pos[k] = number(&overlap, 6);
                check(is(&overlap, 0, key) && is(&overlap, 1, k ? "resolved" : "corrected") &&
                      number(&overlap, 2) == slot[j] && number(&overlap, 5) == offset[j] &&
                      number(&overlap, 6) == pos[k] && number(&overlap, 7) + number(&overlap, 8) == pos[k] &&
                      number(&overlap, 8) == (i % 2 ? 364 : 412), &overlap);
            }
        }
    }
    finish(&overlap);
    puts("Live changes match standalone O2 fields, four stale snapshot offsets accounted for");
}

// In each row the first number folds repeated single-step stops.
// The estimate is independent. Match it to the batch in the right comparison.
static void merged_complete_steps(void)
{
    Reader steps;
    const unsigned order[] = { 1u, 4u, 3u };
    open_table(&steps, "merged/checks/steps-corpora.tsv", 6);
    for (unsigned i = 0; i < sizeof(order) / sizeof(*order); ++i)
    {
        const unsigned c = order[i];
        U observed[2], estimate[2];
        for (unsigned a = 0; a < 2; ++a)
        {
            row(&steps, 6);
            observed[a] = number(&steps, 3);
            estimate[a] = number(&steps, 5);
            check(corpus(&steps) == c && is(&steps, 1, arm[a]) && number(&steps, 2) == units[c] &&
                  number(&steps, 4) >= observed[a] && observed[a] > 0 &&
                  estimate[a] == matched_data[1][c][a], &steps);
        }
        printf("  %-10s complete %" PRIu64 " to %" PRIu64 ", steps %+.4f%%, assembly %+.4f%%\n", group[c],
               observed[0], observed[1], 100.0 * ((double)observed[1] / observed[0] - 1.0),
               100.0 * ((double)estimate[1] / estimate[0] - 1.0));
    }
    finish(&steps);
}
