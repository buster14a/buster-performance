// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use the original launch validator, including both recorded exceptions.
// Emit audit tables in the format of startup-position's offline.c.
static FILE* output(const char* path, const char* header)
{
    FILE* f = fopen(path, "wx");
    check(f && fprintf(f, "%s\n", header) > 0, path);
    return f;
}

static void finish(FILE* f)
{
    check(!ferror(f) && !fclose(f), "write table");
}

static void load_panel(int id, int index, FILE* ranks, FILE* contrasts, FILE* exceptions, FILE* samples)
{
    Screen* s = &archive[id];
    Panel* p = &s->cases[index].panel;
    const Group* g = &batch[index];
    char path[BUSTER_PATH];
    int n = snprintf(path, sizeof(path), "records/A%03d/00-%s.log", id, g->list);
    format_path(path, sizeof(path), n);
    Record r = { .file = fopen(path, "r"), .arms = BUSTER_ARMS };
    check(r.file != NULL, path);
    copies(&r, 0, g);
    for (int i = 0; i < N; i += 1)
    {
        for (int pos = 0; pos < r.arms; pos += 1)
        {
            launch(&r, g->level, g, i, pos);
            if (r.self_major)
            {
                bool first = id == 8 && index == 2 && i == 14 && pos == 1;
                bool second = id == 187 && index == 1 && i == 2 && pos == 5;
                check(!s->invalid && r.self_major == 1 && (first || second), "launcher exception");
                s->invalid = true;
                fprintf(exceptions, "A%03d\t%d\t%d\t%d\t%d\t%d\n", id, g->level, g->pad, i, pos, r.self_major);
            }
        }
    }
    read_line(&r);
    match(&r, "# end 196\n");
    check(fgetc(r.file) == EOF && !ferror(r.file) && !fclose(r.file), "end of stream");
    for (int a = 0; a < BUSTER_ARMS; a += 1)
    {
        const int* values = r.samples[0][a];
        int sorted[N];
        memcpy(sorted, values, sizeof(sorted));
        qsort(sorted, N, sizeof(int), compare);
        p->median[a] = median2(values);
        fprintf(samples, "A%03d\t%d\t%d\t%s", id, g->level, g->pad, names[a]);
        for (int i = 0; i < N; i += 1)
        {
            p->sum[a] += values[i];
            fprintf(samples, "\t%d", values[i]);
        }
        fputc('\n', samples);
        fprintf(ranks, "A%03d\t%d\t%d\t%s\t%d\t%d\t%d\t%d\t%d\t%.1f\n",
                id, g->level, g->pad, names[a], p->sum[a], sorted[0], sorted[13], sorted[14], sorted[27], p->median[a] / 2.);
    }
    memcpy(p->x, r.samples[0][VOTES], sizeof(p->x));
    score(p, 0, 0, &s->cases[index].null);
    for (int a = 0; a < VOTES; a += 1)
    {
        int dm = p->median[VOTES] - p->median[a];
        int ds = p->sum[VOTES] - p->sum[a];
        int old = !s->cases[index].null.miss[MEDIAN][a];
        int proposed = !s->cases[index].null.miss[MEAN][a];
        fprintf(contrasts, "A%03d\t%d\t%d\t%s\t%.1f\t%d\t%.6f\t%d\t%d\n",
                id, g->level, g->pad, names[a], dm / 2., ds, ds / 28., old, proposed);
    }
}

static void read_screens(void)
{
    FILE* ranks = output("ranks.tsv", "block\tlevel\tpad\trole\tsum\tmin\trank14\trank15\tmax\tmedian");
    FILE* contrasts = output("contrasts.tsv", "block\tlevel\tpad\tcontrol\td_median\td_sum\td_mean\told\tproposed");
    FILE* blocks = output("blocks.tsv", "block\tmedian\tmean\tstrict_loss\tabove_138\told_stop\tcombined_stop\tinvalid");
    FILE* exceptions = output("exceptions.tsv", "block\tlevel\tpad\tround0\tslot0\tself_major");
    FILE* samples = fopen("samples.tsv", "wx");
    check(samples != NULL, "samples.tsv");
    check(groups(0, batch) == CASES, "five cases");
    for (int id = 0; id < BLOCKS; id += 1)
    {
        Screen* s = &archive[id];
        bool old = false;
        bool proposed = false;
        bool strict = false;
        bool ceiling = false;
        for (int i = 0; i < CASES; i += 1)
        {
            load_panel(id, i, ranks, contrasts, exceptions, samples);
            Case* c = &s->cases[i];
            int* med = c->panel.median;
            old |= increased(med);
            for (int a = 0; a < VOTES; a += 1)
            {
                proposed |= !c->null.miss[MEAN][a];
            }
            if (batch[i].level == 2)
            {
                c->strict_loss = med[VOTES] >= med[0] || med[VOTES] >= med[2];
                c->above = med[VOTES] > 276;
                strict |= c->strict_loss;
                ceiling |= c->above;
            }
        }
        check(s->invalid == (id == 8 || id == 187), "exception status");
        fprintf(blocks, "A%03d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", id, old, proposed, strict, ceiling,
                old || strict || ceiling, proposed || strict || ceiling, s->invalid);
    }
    check(used == 28000, "distinct copies");
    finish(ranks);
    finish(contrasts);
    finish(blocks);
    finish(exceptions);
    finish(samples);
}
