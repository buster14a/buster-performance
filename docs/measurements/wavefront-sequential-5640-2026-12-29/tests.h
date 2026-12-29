// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Deterministic fixtures. Also count all length-16 paths independently
// and compare the selected boundary to known Bernoulli experiments.
static void parser_tests(void)
{
    FILE *f = open_file("benchpress-clocks-6528-2026-12-27/controls/64037b9b36656297/raw/p0-shell.raw", "r");
    char text[65536];
    size_t size = fread(text, 1, sizeof(text) - 1, f);
    require(feof(f), "fixture size");
    text[size] = '\0';
    fclose(f);
    const char *faults[] = {
        "", "round=2 slot=2", "prev_copy=1", "label=head", "state=self", "copy=1",
        "complete sweep=6", "rounds=17", "slot=10", "prev=main", "warmup", "first", "wall_ns=4"
    };
    for (int i = 0; i < BUSTER_COUNT(faults); ++i)
    {
        char *at = strstr(text, faults[i]);
        require(at != NULL, "fixture string missing");
        at += strlen(faults[i]) - (i != 0);
        char old = *at;
        *at = i == 0 ? old : 'X';
        f = open_file("fixture.raw", "w+");
        require(fwrite(text, 1, size, f) == size, "fixture write");
        rewind(f);
        Raw r;
        require(read_raw(f, &r, "complete sweep=64037b9b36656297 cell=p0-shell copies=2", 2) == !i, "damaged receipt accepted");
        *at = old;
        fclose(f);
    }
    const char *start = strstr(text, "sample round=3 slot=0 ");
    const char *end = strstr(text, "sample round=4 slot=0 ");
    require(start && end && end > start, "rounds absent");
    f = open_file("fixture.raw", "w+");
    require(fwrite(text, 1, start - text, f) == (size_t)(start - text), "round fixture");
    fputs(end, f);
    rewind(f);
    Raw r;
    require(!read_raw(f, &r, "complete sweep=64037b9b36656297 cell=p0-shell copies=2", 2), "lost round");
    fclose(f);
}

static void fixtures(void)
{
    source = "fixtures";
    parser_tests();
    Raw r = { .n = 25, .copies = 2 };
    for (int j = 0; j < 8; ++j)
    {
        r.first[j] = 1000000;
        r.warm[j] = 2000000;
        for (int n = 0; n < 25; ++n)
        {
            r.wall[j][n][0] = 1000000;
            r.wall[j][n][1] = inner(j) ? 1010000 : 1000000;
        }
    }
    Cell a;
    summarize(&a, &r);
    Path path = { .a = &a.ab };
    Decision tie = decide(path, 1, 0, 25);
    require(!tie.over && tie.today == 25 && tie.exact == 13 && tie.lo == BUSTER_LIMIT && tie.hi == BUSTER_LIMIT, "tie must not retest");
    require(!clear(1.007, 1.0075, BUSTER_LIMIT - .0025) && !clear(.994, 1, 1.002), "strict shortcut");
    require(fabs(tie.exact_s - (24 + 16 * 13 + 13 * .04) * .001) < 1e-12, "first and warmup");
    r.wall[1][0][1] += 40000;
    summarize(&a, &r);
    require(decide(path, 1, 0, 25).exact == 14, "even look");
    for (int n = 0; n < 25; ++n)
    {
        r.wall[1][n][1] = 1010001;
        r.wall[0][n][0] = 4000000;
    }
    summarize(&a, &r);
    require(decide(path, 1, 0, 25).over && a.other < .8, "one slow file and predecessor");
    require(decide(path, .99, 1, 25).today == 25 && !decide(path, .99, 1, 25).over, "deciding fresh retry");
    require(exp(log(1.02) * (1 + 2.364625) / 8) < BUSTER_LIMIT && (7 + 1.02) / 8 < BUSTER_LIMIT, "one-pad dilution");
    Plan p = plan(1, 1, 40, .5, 64);
    require(classify(&p, 5, 5, 0) == MORE && classify(&p, 6, 6, 0) == PASS && classify(&p, 12, 0, 12) == ALARM, "opening looks");
    require(classify(&p, 16, 8, 8) == MORE || classify(&p, 16, 8, 8) == OPEN, "order conflict");
    require(classify(&p, 40, 20, 20) == OPEN && classify(&p, 40, 0, 0) == OPEN, "tie or persistent disagreement");
    Track t = { 0 };
    Block b = { .run = { .ratio = 1 }, .aa = { 1.025, 1 } };
    for (int n = 1; n <= 40; ++n)
    {
        observe(&t, &p, b, n, 1);
    }
    require(t.done && t.verdict == PASS && t.controls != 15, "slow control must veto");
    Rates none = absorb(&p, 0, 0);
    require(!none.pass && !none.alarm, "tie mass");
    for (int j = 0; j < 2; ++j)
    {
        p = plan(1, 3, 16, j ? .5 : .3, 64);
        Rates r16 = absorb(&p, .5, .5);
        int outcomes[4] = { 0 };
        for (int path_bits = 0; path_bits < 65536; ++path_bits)
        {
            int below = 0;
            int result = OPEN;
            for (int n = 1; n <= 16; ++n)
            {
                below += (path_bits >> (n - 1)) & 1;
                if (n - below <= p.pass[n] || below <= p.alarm[n])
                {
                    result = n - below <= p.pass[n] ? PASS : ALARM;
                    break;
                }
            }
            ++outcomes[result];
        }
        require(r16.pass == outcomes[PASS] / 65536. && r16.alarm == outcomes[ALARM] / 65536., "path enumeration");
    }
}

static void known(void)
{
    FILE *f = open_file("tables/known.tsv", "w");
    fprintf(f, "p_below\tmetric\ttruth\tmean_40_sets\tsets\tattempts_each\tWilson95_contains\n");
    state = UINT64_C(564040);
    const int chance[] = { 15, 50, 75, 90 };
    const char *metric[] = { "pass", "alarm", "open", "today_pass" };
    for (int i = 0; i < BUSTER_COUNT(chance); ++i)
    {
        const Plan *p = &local[0];
        double q = chance[i] / 100.;
        Rates r = absorb(p, q, 1 - q);
        double truth[] = { r.pass, r.alarm, 1 - r.pass - r.alarm, 1 - (1 - q) * (1 - q) };
        double sums[4] = { 0 };
        int inside[4] = { 0 };
        for (int set = 0; set < 40; ++set)
        {
            int counts[4] = { 0 };
            for (int rep = 0; rep < 4096; ++rep)
            {
                int below = 0;
                for (int n = 1; n <= p->cap; ++n)
                {
                    below += (int)pick(100) < chance[i];
                    int verdict = classify(p, n, below, n - below);
                    if (verdict != MORE)
                    {
                        ++counts[verdict - 1];
                        break;
                    }
                }
                counts[3] += (int)pick(100) < chance[i] || (int)pick(100) < chance[i];
            }
            for (int j = 0; j < 4; ++j)
            {
                double x = counts[j] / 4096.;
                sums[j] += x;
                inside[j] += fabs(x - truth[j]) <= 1.96 * sqrt(fmax(0, truth[j] * (1 - truth[j])) / 4096.);
            }
        }
        for (int j = 0; j < 4; ++j)
        {
            double mean = sums[j] / 40;
            fprintf(f, "%.2f\t%s\t%.10g\t%.10g\t40\t4096\t%d\n", q, metric[j], truth[j], mean, inside[j]);
            require(fabs(mean - truth[j]) < .005, "known paths");
        }
    }
    fclose(f);
}
