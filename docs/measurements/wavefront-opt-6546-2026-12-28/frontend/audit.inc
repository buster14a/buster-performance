// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Independently enumerate the alias masks represented by the generator.
static void frontend_layers(void)
{
    Reader counts, compact;
    open_table(&compact, "frontend/checks/layers.tsv", 6);
    unsigned narrower = 0;
    for (unsigned i = 1; i <= 16; ++i)
    {
        char fn[8];
        snprintf(fn, sizeof fn, "f%02u", i);
        const bool triple = i == 2 || i == 5 || i == 8 || i == 11;
        const bool inner_int = i == 4 || i == 5 || i == 10 || i == 11;
        const bool outer_pointer = i == 3 || i == 9 || i == 14 || i == 16;
        const unsigned n = triple ? 3 : 2;
        for (unsigned j = 1; j <= n; ++j)
        {
            row(&compact, 6);
            const unsigned expected = j == n && inner_int ? 3 : j == 1 && outer_pointer ? 13 : 0;
            check(is(&compact, 0, fn) && number(&compact, 1) == j &&
                  number(&compact, 2) == expected && number(&compact, 3) == expected &&
                  number(&compact, 5) == expected, &compact);
            if (number(&compact, 4) != expected)
            {
                check(!expected && number(&compact, 4) == 13, &compact);
                narrower += 1;
            }
        }
    }
    check(narrower == 12 && compact.count == 37, &compact);
    finish(&compact);
    open_table(&counts, "frontend/checks/layer-counts.tsv", 11);
    const char* const sets[3] = { "through6", "seven", "eight" };
    U all[11] = { 0 };
    unsigned nf[3] = { 0 };
    for (unsigned g = 0; g < 3; ++g)
    {
        unsigned n = 0, expected_single = 0;
        for (unsigned d = g ? 6 + g : 0; d <= 6 + g; ++d)
        {
            const unsigned masks = 2u << d;
            for (unsigned i = 0; i < masks; ++i)
            {
                n += d + 1;
                nf[g] += 10;
                // A single retained rule can cover the innermost set bit.
                // Any other layer carrying may_alias is erroneously narrow.
                expected_single += (unsigned)__builtin_popcount(i) - (i != 0);
            }
        }
        for (unsigned form = 0; form < 10; ++form)
        {
            row(&counts, 11);
            const bool atomic = form == 6;
            const bool expression = form == 1 || form == 4 || form == 5 || form >= 8;
            check(is(&counts, 0, sets[g]) && number(&counts, 1) == form && number(&counts, 2) == n &&
                  number(&counts, 3) == (atomic ? nf[g]/10 : 0) &&
                  number(&counts, 4) == (atomic ? nf[g]/20 : 0) &&
                  number(&counts, 5) <= n && number(&counts, 6) <= number(&counts, 5) &&
                  (expression || number(&counts, 5) == 0) &&
                  number(&counts, 7) == expected_single && number(&counts, 8) == expected_single &&
                  number(&counts, 9) == 0 && number(&counts, 10) == 0, &counts);
            for (unsigned col = 2; col < 11; ++col) all[col] += number(&counts, col);
        }
    }
    check(all[2] == 81940 && all[3] == 1022 && all[4] == 511 && all[5] == 17918 &&
          all[6] == 3063 && all[7] == 30840 && all[8] == 30840, &counts);
    finish(&counts);
    printf("Layer combinations %u functions, %" PRIu64 " loads, %" PRIu64 " atomic, %" PRIu64 " broader Clang tags\n",
           nf[0] + nf[1] + nf[2], all[2], all[3], all[4]);
    printf("Overly narrow classes, merge %" PRIu64 ", single word %" PRIu64 ", corrected %" PRIu64 "\n",
           all[6], all[8], all[9]);
}
static void frontend_executions(void)
{
    const char* const sets[] = { "through6", "seven", "eight" };
    const char* const builds[] = { "merge", "single", "layered", "early" };
    const unsigned levels[] = { 2, 1, 3 };
    const unsigned functions[] = { 2540, 2560, 5120 };
    Reader runs;
    open_table(&runs, "frontend/checks/layer-execution.tsv", 7);
    U calls = 0;
    for (unsigned g = 0; g < 3; ++g)
    {
        for (unsigned i = 0; i < 3; ++i)
        {
            char digest[65] = { 0 };
            for (unsigned t = 0; t < 2; ++t)
            {
                for (unsigned a = 0; a < 4; ++a)
                {
                    row(&runs, 7);
                    const unsigned n = functions[g] * 256u;
                    check(is(&runs, 0, sets[g]) && is(&runs, 1, builds[a]) && number(&runs, 2) == levels[i] &&
                          number(&runs, 3) == t * 64 && strlen(runs.fields[4]) == 64 &&
                          number(&runs, 5) == n && number(&runs, 6) == n, &runs);
                    if (!a && !t) strcpy(digest, runs.fields[4]);
                    check(is(&runs, 4, digest), &runs);
                    calls += 2u * n;
                }
            }
        }
    }
    finish(&runs);
    check(calls == 10220u * 256u * 4u * 3u * 2u * 2u, &runs);
    printf("Layered typedef controls 72 objects, 144 independently linked runs, %" PRIu64 " calls\n", calls);
}
// All 78 higher counts get 64 output path spellings per compiler.
// The output directory grows by one byte per pass without changing the input.
static void frontend_lengths(void)
{
    Reader r;
    U before[64][N_HIGHER];
    unsigned changes[2] = { 0 };
    open_table(&r, "frontend/checks/lengths.tsv", 4);
    for (unsigned a = 0; a < 2; ++a)
    {
        for (unsigned n = 0; n < 64; ++n)
        {
            for (unsigned j = 0; j < N_HIGHER; ++j)
            {
                row(&r, 4);
                const U cost = number(&r, 3);
                check(is(&r, 0, higher_key[j]) && is(&r, 1, a ? "release" : "parent") &&
                      number(&r, 2) == n && cost > 0, &r);
                changes[a] += cost != higher_count[j][a];
                if (!n) check(cost == higher_count[j][a], &r);
                if (!a) before[n][j] = cost;
                else check(cost + higher_count[j][0] == before[n][j] + higher_count[j][1], &r);
            }
        }
    }
    finish(&r);
    check(changes[0] == 63 * N_HIGHER && changes[1] == changes[0], &r);
    puts("Every path extension changed absolute work, all 4992 paired deltas unchanged");
}
// The comparison after #7005 has the same compiler on both sides.
// Keep its object and execution receipts independent of the historical IR.
static int by_digest(const void* a, const void* b)
{
    return strcmp((const char*)a, (const char*)b);
}

static void handoff_main(void)
{
    Reader rd;
    static char hashes[2][1594][65];
    const char* const files[2] = { "frontend/main/default-batch.sha256", "frontend/main/default-obj.sha256" };
    for (unsigned m = 0; m < 2; ++m)
    {
        open_table(&rd, files[m], 0);
        char prev[256] = { 0 };
        unsigned per[8] = { 0 };
        for (unsigned i = 0; i < 1594; ++i)
        {
            row(&rd, 2);
            const char* name = rd.fields[1];
            check(strlen(rd.fields[0]) == 64 && strlen(name) < sizeof prev &&
                  !strncmp(name, "./", 2) && strcmp(name, prev) > 0, &rd);
            memcpy(hashes[m][i], rd.fields[0], 65);
            strcpy(prev, name);
            unsigned c = 0;
            while (c < 8 && strncmp(name + 2, group[c], strlen(group[c]))) ++c;
            check(c < 8 && name[2 + strlen(group[c])] == (m ? '-' : '/'), &rd);
            ++per[c];
        }
        finish(&rd);
        for (unsigned c = 0; c < 8; ++c) check(per[c] == units[c], &rd);
        qsort(hashes[m], 1594, 65, by_digest);
    }
    check(!memcmp(hashes[0], hashes[1], sizeof hashes[0]), &rd);

    open_table(&rd, "frontend/main/types-0-default.sha256", 0);
    for (unsigned i = 0; i < 21; ++i)
    {
        char name[64];
        snprintf(name, sizeof name, "decl%02u.o", i);
        row(&rd, 2);
        check(strlen(rd.fields[0]) == 64 && is(&rd, 1, name), &rd);
    }
    finish(&rd);

    static const char* const names[] = { "array", "comma", "next", "order", "pointer", "used", "apart", "together",
        "attr_front", "vla_types", "type_quals", "const_values", "declared_scope", "hidden_scopes", "always_inline_scope" };
    open_table(&rd, "frontend/main/cases.tsv", 5);
    for (unsigned i = 0; i < sizeof names / sizeof *names; ++i)
    {
        char result[65], obj[65];
        for (unsigned j = 0; j < 4; ++j)
        {
            row(&rd, 5);
            check(is(&rd, 0, names[i]) && number(&rd, 1) == 1 + j / 2 && number(&rd, 2) == (j % 2) * 64 &&
                  strlen(rd.fields[3]) == 64 && strlen(rd.fields[4]) == 64, &rd);
            if (!j) memcpy(result, rd.fields[4], 65);
            if (!(j % 2)) memcpy(obj, rd.fields[3], 65);
            check(is(&rd, 4, result) && is(&rd, 3, obj), &rd);
        }
    }
    finish(&rd);
    open_table(&rd, "frontend/main/members.tsv", 11);
    for (unsigned i = 0; i < 16; ++i)
    {
        row(&rd, 11);
        check(number(&rd, 0) == 1 + i / 8 && number(&rd, 1) == i / 4 % 2 &&
              is(&rd, 2, (i & 2) ? "off" : "default") && number(&rd, 3) == (i % 2) * 64 &&
              number(&rd, 4) == 1 && number(&rd, 5) == 1 && number(&rd, 6) == 1 &&
              number(&rd, 7) == 0 && number(&rd, 8) == 2 && number(&rd, 9) == 2 &&
              strlen(rd.fields[10]) == 64, &rd);
    }
    finish(&rd);

    static const char* const pattern[] = { "alias", "auto", "through6", "seven", "eight" };
    static const U calls[] = { 87 * 4096, 16 * 4096, 650240, 655360, 1310720 };
    U total = 0;
    open_table(&rd, "frontend/main/loads.tsv", 6);
    for (unsigned i = 0; i < 5; ++i)
    {
        char digest[65];
        for (unsigned j = 0; j < 6; ++j)
        {
            row(&rd, 6);
            check(is(&rd, 0, pattern[i]) && number(&rd, 1) == 1 + j / 2 && number(&rd, 2) == (j % 2) * 64 &&
                  strlen(rd.fields[3]) == 64 && number(&rd, 4) == calls[i] && number(&rd, 5) == calls[i], &rd);
            if (!(j % 2)) memcpy(digest, rd.fields[3], 65);
            check(is(&rd, 3, digest), &rd);
            total += number(&rd, 4) + number(&rd, 5);
        }
    }
    finish(&rd);
    check(total == 36458496, &rd);
    puts("121f20e2c after #7005. Same 1594 object hashes in both modes. 21 input, 60 execution and 16 member controls");
    printf("  30 objects, two independent callers and %" PRIu64 " calls\n", total);
}
// The matched comparison recorded every per-process increase, even for empty inputs.
// Pair each native compiler execution with the count from the instrumented build.
static void increased_cases(void)
{
    Reader measurements;
    U native[2] = { 0 }, estimated[2] = { 0 };
    unsigned more = 0, same = 0, empty = 0;
    open_table(&measurements, "frontend/checks/negative.tsv", 7);
    for (unsigned i = 0; i < N_HIGHER; ++i)
    {
        U size = 0, count[2];
        for (unsigned a = 0; a < 2; ++a)
        {
            row(&measurements, 7);
            count[a] = number(&measurements, 4);
            U estimate = number(&measurements, 6);
            if (!a) size = number(&measurements, 1);
            check(is(&measurements, 0, higher_key[i]) && number(&measurements, 1) == size &&
                  is(&measurements, 2, arm[a]) &&
                  number(&measurements, 3) == higher_count[i][1] - higher_count[i][0] &&
                  count[a] > 0 && number(&measurements, 5) >= count[a] &&
                  estimate == higher_count[i][a], &measurements);
            native[a] += count[a];
            estimated[a] += estimate;
        }
        empty += size == 0;
        more += count[1] > count[0];
        same += count[1] == count[0];
    }
    check(more == N_HIGHER && empty == 5 && native[1] == native[0] + 4479 &&
          estimated[1] == estimated[0] + 4420, &measurements);
    finish(&measurements);
    printf("Fresh process increases, %u inputs (%u empty). Native counts higher on %u, equal on %u, lower on %u\n",
           N_HIGHER, empty, more, same, N_HIGHER - more - same);
    printf("  Native %" PRIu64 " to %" PRIu64 ", estimated %" PRIu64 " to %" PRIu64 "\n",
           native[0], native[1], estimated[0], estimated[1]);
}
