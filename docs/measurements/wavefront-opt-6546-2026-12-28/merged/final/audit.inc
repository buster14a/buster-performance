// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Recheck the final correction against the preceding run at the level of
// individual bindings, across both baselines. Leave the instruction count
// out of this equality check. Its own matched measurements are checked below.
static void final_capture(void)
{
    Reader older, changed;
    const char* const first[] = { "merged/units.tsv", "merged/prerequisite/units.tsv" };
    const char* const last[] = { "merged/final/units.tsv", "merged/final/prerequisite/units.tsv" };
    for (unsigned j = 0; j < 2; ++j)
    {
        open_table(&older, first[j], 0);
        open_table(&changed, last[j], 0);
        for (unsigned i = 0; i <= 3188; ++i)
        {
            row(&older, M_COLS - 2);
            row(&changed, M_COLS - 2);
            for (unsigned k = 0; k < M_COLS - 2; ++k)
                if (i == 0 || k != 2) check(is(&changed, k, older.fields[k]), &changed);
        }
        finish(&older);
        finish(&changed);
    }
    Reader objects;
    open_table(&objects, "merged/final/objects.tsv", 6);
    for (unsigned level = 0; level < 4; ++level)
    {
        for (unsigned mode = 0; mode <= (level != 0); ++mode)
        {
            row(&objects, 6);
            check(number(&objects, 0) == level && is(&objects, 1, mode ? "early" : "latest") &&
                  number(&objects, 2) == 1594 && number(&objects, 3) == 273 &&
                  number(&objects, 4) == (level != 0) && !number(&objects, 5), &objects);
        }
    }
    finish(&objects);
    puts("Same declaration counts for all 1,594 units, both baselines and both revisions");
}

static void final_aliases(void)
{
    Reader data;
    open_table(&data, "merged/final/loads.tsv", 9);
    unsigned vol = 0, atom = 0, wide = 0, clang = 0, merged = 0, narrow = 0, proto = 0;
    for (unsigned i = 1; i <= 87; ++i)
    {
        char label[8];
        snprintf(label, sizeof label, "f%02u", i);
        const bool two = i == 5 || i == 10 || i == 13 || i == 16 || i == 49 || i == 71 || i == 75 || i == 84 || i == 87;
        const bool mixed = i == 37 || i == 38 || i == 45 || i == 46 || i == 65 || i == 66;
        const unsigned count = i == 26 ? 0 : 1 + two;
        for (unsigned j = 1; j <= count; ++j)
        {
            row(&data, 9);
            const U required = number(&data, 2);
            check(is(&data, 0, label) && number(&data, 1) == j &&
                  (required == 0 || required == 3 || required == 13) && number(&data, 6) == required, &data);
            if (mixed) check(!required && number(&data, 3) == 3, &data);
            else check(number(&data, 3) == required, &data);
            check(number(&data, 7) <= 1 && number(&data, 8) <= 1, &data);
            vol += number(&data, 7);
            atom += number(&data, 8);
            wide += !required;
            clang += mixed;
            merged += number(&data, 4) != required;
            narrow += number(&data, 4) != required && !required;
            if (number(&data, 5) != required)
            {
                check(!required, &data);
                ++proto;
            }
        }
    }
    finish(&data);
    check(data.count == 96 && vol == 3 && atom == 5 && wide == 77 && clang == 6 &&
          merged == 22 && narrow == 19 && proto == 46, &data);
    const char* const rev[] = { "parent", "resolved", "latest", "early" };
    open_table(&data, "merged/final/run-alias.tsv", 6);
    U calls = 0, callbacks = 0;
    char hash[65];
    for (unsigned i = 0; i < 4; ++i)
    {
        for (unsigned level = 1; level <= 3; ++level)
        {
            for (unsigned tile = 0; tile <= 64; tile += 64)
            {
                row(&data, 6);
                check(is(&data, 0, rev[i]) && number(&data, 1) == level && number(&data, 2) == tile &&
                      strlen(data.fields[3]) == 64 && number(&data, 4) == 4096 && number(&data, 5) == 4096, &data);
                if (!calls) memcpy(hash, data.fields[3], sizeof hash);
                check(is(&data, 3, hash), &data);
                callbacks += number(&data, 4) + number(&data, 5);
                calls += (number(&data, 4) + number(&data, 5)) * 87;
            }
        }
    }
    finish(&data);
    printf("Alias controls, 95 loads in 87 functions, %u conservative joins, %" PRIu64 " calls and %" PRIu64 " callbacks\n",
           clang, calls, callbacks);
}
// The two prototype runs used the exact same executable and output names as
// the final comparison. Check the common columns as well as both prototype runs.
static void final_isolation(unsigned run)
{
    const char* const detail[] = { POST_MERGE(run, "checks/isolated-obj.tsv"), POST_MERGE(run, "checks/isolated-batch.tsv") };
    const char* const primary[] = { POST_MERGE(run, "checks/matched-obj.tsv"), POST_MERGE(run, "checks/matched-batch.tsv") };
    const unsigned col[] = { 0u, 1u, 2u, 4u, 5u, 7u, 8u };
    for (unsigned mode = 0; mode < 2; ++mode)
    {
        Reader original, four;
        open_table(&original, primary[mode], 0);
        open_table(&four, detail[mode], 0);
        U total[4] = { 0 };
        U grouped[4] = { 0 };
        const unsigned count = mode ? 8 : 1594;
        unsigned equal = 0, more = 0;
        for (unsigned i = 0; i <= count; ++i)
        {
            row(&original, 7);
            row(&four, 9);
            for (unsigned j = 0; j < 7; ++j) check(is(&four, col[j], original.fields[j]), &four);
            if (i)
            {
                for (unsigned j = 0; j < 4; ++j)
                {
                    const U n = number(&four, j + 1);
                    check(n && n == number(&four, 8 - j), &four);
                    total[j] += n;
                    if (mode && units[i - 1] == 1) grouped[j] += n;
                }
                const U a = number(&four, 3), b = number(&four, 4);
                equal += b == a;
                more += b > a;
                if (mode) check((run == 3 || b > a) && (b > a ? b - a : a - b) * 10000 < 3 * a, &four);
            }
        }
        finish(&four);
        finish(&original);
        if (run == 3)
        {
            check(!equal && more == (mode ? 1u : 1498u), &four);
            if (mode) check(total[2] == total[3] + 356816 && grouped[2] == grouped[3] + 223181, &four);
            else check(total[3] == total[2] + 31652, &four);
            printf("  %s, alias layers %" PRIu64 " to %" PRIu64 " (%+.5f%%), %u higher\n",
                   mode ? "batch" : "fresh", total[2], total[3],
                   100.0 * ((double)total[3] / total[2] - 1.0), more);
            continue;
        }
        printf("  %s, inferred alias correction adds %" PRIu64 " / %" PRIu64 " (%+.4f%%), %u higher, %u equal\n",
               mode ? "batch" : "fresh", total[3] - total[2], total[2],
               100.0 * ((double)total[3] / total[2] - 1.0), more, equal);
        if (mode)
        {
            printf("  five unity inputs, inferred alias correction adds %" PRIu64 " / %" PRIu64 " (%+.4f%%)\n",
                   grouped[3] - grouped[2], grouped[2], 100.0 * ((double)grouped[3] / grouped[2] - 1.0));
            printf("  architecture after the prerequisite, %" PRIu64 " to %" PRIu64 " (%+.4f%%)\n",
                   total[1], total[3], 100.0 * ((double)total[3] / total[1] - 1.0));
        }
    }
}
static void final_auto(void)
{
    Reader data;
    open_table(&data, "merged/final/auto-loads.tsv", 11);
    unsigned old = 0, too_narrow = 0, proto = 0;
    for (unsigned fn = 1; fn <= 16; ++fn)
    {
        char name[8];
        snprintf(name, sizeof name, "f%02u", fn);
        for (unsigned j = 1; j <= 1u + (fn == 3); ++j)
        {
            row(&data, 11);
            U expected = fn == 2 || fn == 11 || fn == 13 || j == 2 ? 3 : 0;
            U vol = fn == 4 || fn == 10 || fn == 16;
            check(is(&data, 0, name) && number(&data, 1) == j && number(&data, 2) == expected &&
                  number(&data, 3) == expected && number(&data, 6) == expected && number(&data, 7) == vol &&
                  number(&data, 8) == (fn == 5) && !number(&data, 9) && number(&data, 10) == vol, &data);
            old += number(&data, 4) != expected;
            too_narrow += !expected && number(&data, 4);
            proto += number(&data, 5) != expected;
        }
    }
    finish(&data);
    check(old == 5 && too_narrow == 1 && proto == 13, &data);
    const char* const rev[] = { "parent", "resolved", "latest", "early" };
    open_table(&data, "merged/final/run-auto.tsv", 6);
    char hash[65];
    U tests = 0;
    for (unsigned i = 0; i < 24; ++i)
    {
        row(&data, 6);
        check(is(&data, 0, rev[i / 6]) && number(&data, 1) == i / 2 % 3 + 1 && number(&data, 2) == (i % 2) * 64 &&
              strlen(data.fields[3]) == 64 && number(&data, 4) == 4096 && number(&data, 5) == 4096, &data);
        if (!i) memcpy(hash, data.fields[3], sizeof hash);
        check(is(&data, 3, hash), &data);
        tests += (number(&data, 4) + number(&data, 5)) * 16;
    }
    finish(&data);
    printf("__auto_type, 17 loads with 3 volatile and one atomic, 14 initializers, %" PRIu64 " calls\n", tests);
}
static void final_memory(unsigned run)
{
    Reader data;
    U peak[2][8] = { 0 }, minor[2][8] = { 0 }, major[2] = { 0 };
    U low[2][8] = { 0 }, high[2][8] = { 0 };
    open_table(&data, POST_MERGE(run, "checks/memory.tsv"), 6);
    for (unsigned pass = 0; pass < 3; ++pass)
    {
        for (unsigned i = 0; i < 2; ++i)
        {
            const unsigned a = i ^ (pass == 1);
            for (unsigned c = 0; c < 8; ++c)
            {
                row(&data, 6);
                check(is(&data, 0, a ? "final" : "parent") && number(&data, 1) == pass + 1 &&
                      is(&data, 2, group[c]) && number(&data, 3) && number(&data, 4), &data);
                const U kib = number(&data, 3);
                peak[a][c] += kib;
                minor[a][c] += number(&data, 4);
                major[a] += number(&data, 5);
                if (!pass || low[a][c] > kib) low[a][c] = kib;
                if (high[a][c] < kib) high[a][c] = kib;
            }
        }
    }
    finish(&data);
    printf("Three runs of each uninstrumented binary, major faults %" PRIu64 " / %" PRIu64 "\n", major[0], major[1]);
    for (unsigned c = 0; c < 8; ++c)
    {
        if (run == 3)
            check(peak[1][c] < peak[0][c] && minor[1][c] < minor[0][c] && !major[0] && !major[1], &data);
        printf("  %-9s peak KiB %.1f [%" PRIu64 ",%" PRIu64 "] to %.1f [%" PRIu64 ",%" PRIu64 "], minor %.1f to %.1f\n",
               group[c], peak[0][c] / 3., low[0][c], high[0][c], peak[1][c] / 3., low[1][c], high[1][c],
               minor[0][c] / 3., minor[1][c] / 3.);
    }
}
// The final fix changes some programs. Confirm which evidence for 891dbdcff
// was independently reproduced byte for byte with 86a243a03.
static void final_copy(const char* name, bool release)
{
    char paths[2][192];
    Reader a, b;
    snprintf(paths[0], sizeof(paths[0]), "merged/%s", name);
    snprintf(paths[1], sizeof(paths[1]), "%s/%s", release ? "frontend" : "merged/final", name);
    open_table(&a, paths[0], 0);
    open_table(&b, paths[1], 0);
    while (fgets(a.line, sizeof(a.line), a.file))
    {
        a.count += 1;
        b.count += 1;
        check(fgets(b.line, sizeof(b.line), b.file) && !strcmp(a.line, b.line), &b);
    }
    finish(&a);
    finish(&b);
}

static void final_duplicates(void)
{
    static const char* const same[] = {
        "checks/contexts.tsv", "checks/diagnostics.tsv", "checks/history.tsv", "checks/order.tsv",
        "checks/versions.tsv", "checks/lowered.tsv", "checks/controls.log",
        "reuse/lists.tsv", "reuse/names.tsv", "reuse/units.tsv",
        "lists/before-lists.txt", "lists/before-spans.txt", "lists/before-words.txt",
        "lists/head-lists.txt", "lists/head-spans.txt", "lists/head-words.txt", "lists/counts.tsv",
        "members/flags.tsv", "members/objects.tsv", "members/demand.ir", "members/demand.s",
        "members/follow.ir", "members/follow.s", "members/parent.ir", "members/parent.s"
    };
    for (unsigned i = 0; i < sizeof(same) / sizeof(*same); ++i)
    {
        final_copy(same[i], false);
        if (strncmp(same[i], "members/", 8)) final_copy(same[i], true);
    }
    for (unsigned extra = 0; extra < 2; ++extra)
    {
        for (unsigned level = 0; level < 4; ++level)
        {
            const char* const suffix[] = { "sha256", "delta", "changes" };
            for (unsigned s = 0; s < 3; ++s)
            {
                char path[96];
                if (s < 2)
                {
                    snprintf(path, sizeof path, "members/obj-%s-O%u.%s", extra ? "extra" : "main", level, suffix[s]);
                    final_copy(path, false);
                }
                if (level == 1 || level == 2)
                {
                    snprintf(path, sizeof path, "members/%s-O%u.%s", extra ? "extra" : "ir", level, suffix[s]);
                    final_copy(path, false);
                }
            }
        }
    }
    puts("Three revisions agree on bindings, lists and diagnostics. The two older member controls also agree");
}
// Compare a fresh replay against the original counters and compute the
// marginal cost of the diagnostic switch on the very same compiler.
// Its full identifier scan includes entries with no file binding.
static void projection_replay(bool release)
{
    Reader raw, paired, report, initial, rc;
    open_table(&raw, release ? "frontend/projection-units.tsv" : "merged/final/projection-units.tsv", M_COLS - 2);
    open_table(&paired, release ? "frontend/projection-totals.tsv" : "merged/final/projection-totals.tsv", M_COLS);
    open_table(&report, release ? "frontend/units.tsv" : "merged/final/units.tsv", M_COLS - 2);
    open_table(&initial, release ? "frontend/totals.tsv" : "merged/final/totals.tsv", M_COLS);
    open_table(&rc, release ? "frontend/replay-totals.tsv" : "merged/final/replay-totals.tsv", M_COLS);
    U all[2][M_COLS] = { 0 };
    for (unsigned c = 0; c < 8; ++c)
    {
        U sums[2][M_COLS] = { 0 };
        for (unsigned j = 0; j < units[c]; ++j)
        {
            char name[48];
            snprintf(name, sizeof name, "%s-%04u", group[c], j);
            row(&report, M_COLS - 2);
            row(&report, M_COLS - 2);
            check(is(&report, 0, name) && is(&report, 1, "head"), &report);
            for (unsigned a = 0; a < 2; ++a)
            {
                row(&raw, M_COLS - 2);
                check(is(&raw, 0, name) && is(&raw, 1, arm[a]), &raw);
                for (unsigned i = M_INS; i < M_COLS; ++i)
                {
                    const U n = number(&raw, i - 2);
                    sums[a][i] += n;
                    const bool different = i == M_INTERN || i == M_MAKE || i == M_IDENT || i == M_FIELD ||
                        i == M_PROJECT || i == M_TYPES || i == M_SIGS || i == M_TOTAL;
                    if (i != M_INS && (!a || !different)) check(n == number(&report, i - 2), &raw);
                }
            }
        }
        U replay_batch[2] = { 0 };
        for (unsigned a = 0; a < 2; ++a)
        {
            row(&rc, M_COLS);
            row(&initial, M_COLS);
            row(&paired, M_COLS);
            for (unsigned i = 0; i < M_COLS; ++i)
            {
                if (i != M_INS && i != M_BATCH) check(is(&rc, i, initial.fields[i]), &rc);
                if (i == M_BATCH)
                {
                    sums[a][i] = number(&paired, i);
                    replay_batch[a] = number(&rc, i);
                }
                else if (i < M_INS) check(is(&paired, i, initial.fields[i]), &paired);
                else check(sums[a][i] == number(&paired, i), &paired);
                all[a][i] += sums[a][i];
            }
        }
        check(replay_batch[1] == sums[0][M_BATCH] && sums[0][M_INS] == number(&rc, M_INS), &rc);
        check(sums[0][M_TYPES] <= sums[1][M_TYPES] && sums[0][M_SIGS] <= sums[1][M_SIGS], &paired);
        printf("  %-10s forcing early requests, fresh %+.3f%%, batch %+.3f%%\n", group[c],
               100.0 * ((double)sums[1][M_INS] / sums[0][M_INS] - 1.0),
               100.0 * ((double)sums[1][M_BATCH] / sums[0][M_BATCH] - 1.0));
    }
    finish(&raw);
    finish(&paired);
    finish(&report);
    finish(&initial);
    finish(&rc);
    check(all[0][M_TYPES] == 55200 && all[1][M_TYPES] == 113831 &&
          all[0][M_SIGS] == 4830 && all[1][M_SIGS] == 36871, &paired);
    printf("  Calls to identifier resolution %" PRIu64 " to %" PRIu64 ", field resolution %" PRIu64 " to %" PRIu64 "\n",
           all[0][M_IDENT], all[1][M_IDENT], all[0][M_FIELD], all[1][M_FIELD]);
    printf("  Types %" PRIu64 " to %" PRIu64 ", signatures %" PRIu64 " to %" PRIu64 "\n",
           all[0][M_TYPES], all[1][M_TYPES], all[0][M_SIGS], all[1][M_SIGS]);
}
