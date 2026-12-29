// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Archive audit. Preserve the observed session, pad, corpus and retry joins.
typedef struct Panel Panel;
struct Panel
{
    char id[17];
    char base[41];
    char head[41];
    char bench[65];
    char inputs[65];
    char binary[2][8][65];
    int count;
    int mask;
    int equal;
    int opt;
    Cell cells[64];
    const char *group;
};

static Panel panels[128];
static int panel_count;
static double overhead[8];

static int corpus(const char *label)
{
    int c = 0;
    while (c < 8 && strcmp(names[c], label))
    {
        ++c;
    }
    require(c < 8, "unknown workload");
    return c;
}

static void manifest(const char *dir, Panel *p, const char *list)
{
    char file[512];
    snprintf(file, sizeof(file), "%s/manifest", dir);
    FILE *f = open_file(file, "r");
    char field[256], flag[32];
    require(fscanf(f, "%255s %31s %40s %40s", field, flag, p->base, p->head) == 4 && !strcmp(list, field), "bad manifest");
    require(!strcmp(flag, "-") || !strcmp(flag, "-O2"), "wrong driver");
    p->opt = !strcmp(flag, "-O2");
    for (char *s = strtok(field, ","); s; s = strtok(NULL, ","))
    {
        int c = corpus(s);
        require(!(p->mask & (1 << c)), "repeated workload");
        p->mask |= 1 << c;
        ++p->count;
    }
    for (int i = 0; i < 18; ++i)
    {
        char hash[65];
        require(fscanf(f, "%64[ \n\t]", hash) == 1, "separator");
        require(fscanf(f, "%64[0-9a-f] %255s", hash, field) == 2 && strlen(hash) == 64, "digest");
        if (!i || i == 17)
        {
            require(!strcmp(field, i ? "wavefront-inputs" : "wf_bench"), "input identity");
            strcpy(i ? p->inputs : p->bench, hash);
        }
        else
        {
            int pad;
            char side[16], driver[64];
            require(sscanf(field, "%15[^/]/p%d/%63s", side, &pad, driver) == 3 && pad >= 0 && pad <= 3696 && pad % 528 == 0, "pad");
            require(!strcmp(side, "base") || !strcmp(side, "head"), "arm");
            require(!strcmp(driver, "buster-wf-cc") || !strcmp(driver, "buster-cc"), "unexpected binary name");
            char *out = p->binary[!strcmp(side, "head")][pad / 528];
            require(!*out, "duplicate pad");
            strcpy(out, hash);
        }
    }
    require(fscanf(f, "%255s", field) == EOF, "extra manifest field");
    fclose(f);
    p->equal = 1;
    for (int i = 0; i < 8; ++i)
    {
        p->equal &= !strcmp(p->binary[0][i], p->binary[1][i]);
        for (int j = 0; j < i; ++j)
        {
            for (int b = 0; b < 2; ++b)
            {
                require(strcmp(p->binary[b][i], p->binary[b][j]), "stationary binary");
            }
        }
    }
}

typedef struct Ledger Ledger;
struct Ledger
{
    int retries;
    int over;
    int short_run;
    int changed;
    int launches;
    int exact_launches;
    double worst;
    double recorded;
    double today;
    double exact;
    double margin;
    double odd;
};

static Decision replay(FILE *file, FILE *check, const Panel *p, const Cell *cell, const char *name, int retry, Ledger *sum)
{
    const View *v = &cell->ab;
    Decision d = decide((Path){ .a = v }, 1, retry, cell->n);
    double reported = ratio(v, cell->n);
    require(d.over == (reported > BUSTER_LIMIT), "archived verdict changed");
    require(!retry || cell->n == 25, "short retry");
    sum->short_run += cell->n < 25;
    sum->changed += d.over != (reported > BUSTER_LIMIT);
    sum->retries += retry;
    sum->over += retry && d.over;
    if (!d.over || retry)
    {
        sum->worst = fmax(sum->worst, d.ratio);
    }
    sum->launches += (1 + retry) * (24 + 16 * d.today);
    sum->exact_launches += (1 + retry) * (24 + 16 * d.exact);
    sum->recorded += (double)(cell->first + cell->warm + cell->samples) * 1e-9;
    sum->today += d.today_s;
    sum->exact += d.exact_s;
    sum->margin += d.margin_s;
    sum->odd += d.odd_s;
    fprintf(check, "%s %s %d %.10f\n", p->id, name, cell->n, reported);
    fprintf(file, "%s\t%s\t%d\t%d\t%d\t%d\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%lu\t%lu\t%lu\t%.8f\t%.8f\n",
            p->id, name, cell->n, d.today, d.exact, d.over, reported, d.ratio, d.lo, d.hi, cell->other, cell->control, cell->spread,
            (unsigned long)cell->first, (unsigned long)cell->warm, (unsigned long)cell->samples, d.today_s, d.exact_s);
    return d;
}

static void archive(void)
{
    FILE *in = open_file("inputs.tsv", "r");
    FILE *out = open_file("tables/replay.tsv", "w");
    FILE *check = open_file("recomputed", "w");
    FILE *sets = open_file("tables/sweeps.tsv", "w");
    fprintf(out, "id\tcell\tn\ttoday\texact\tover\tobserved\ttoday_ratio\tlower\tupper\tother\tbase_AA\tbase_spread\tfirst_ns\twarm_ns\tsample_ns\ttoday_s\texact_s\n");
    fprintf(sets, "id\tgroup\tK\tshort\tretries\tfinal_over\tchanged\tworst\trecorded_s\ttoday_s\tmargin_s\todd_s\texact_s\tlaunches\texact_launches\tbase\thead\tbench_sha256\tinput_sha256\n");
    char hash[65], dir[256], witness[48], list[128], raw[65];
    int files;
    while (fscanf(in, "%64s %255s %47s %127s %d %64s", hash, dir, witness, list, &files, raw) == 6)
    {
        source = dir;
        require(panel_count < BUSTER_COUNT(panels), "panel limit");
        Panel *p = &panels[panel_count];
        memcpy(p->id, hash, 16);
        for (int i = 0; i < panel_count; ++i)
        {
            require(strcmp(p->id, panels[i].id), "duplicate manifest");
        }
        ++panel_count;
        manifest(dir, p, list);
        Ledger sum = { 0 };
        for (int i = 0; i < 64; ++i)
        {
            if (p->mask & (1 << (i % 8)))
            {
                int again = 0;
                do
                {
                    char name[64], file[512], stamp[160];
                    snprintf(name, sizeof(name), "p%d-%s%s", (i / 8) * 528, names[i % 8], again ? "-again" : "");
                    snprintf(file, sizeof(file), "%s/raw/%s.raw", dir, name);
                    snprintf(stamp, sizeof(stamp), "complete sweep=%s cell=%s copies=%d", p->id, name, again ? 4 : 2);
                    Cell cell = load_cell(file, stamp, again ? 4 : 2);
                    if (!again)
                    {
                        p->cells[i] = cell;
                    }
                    Decision d = replay(out, check, p, &cell, name, again, &sum);
                    again = !again && d.over;
                } while (again);
            }
        }
        source = dir;
        require(files == 8 * p->count + sum.retries, "unaccounted file");
        require((sum.worst > BUSTER_LIMIT) == (sum.over > 0), "family verdict");
        p->group = "subset";
        if (p->equal)
        {
            p->group = p->opt ? "AAopt" : p->count == 8 ? "AA" : "AApair";
        }
        else if (strstr(dir, "types-6202-2026-12-24") || strstr(dir, "constants-6202-2026-12-24") ||
                 strstr(dir, "6333-preamble-") || strstr(dir, "pp-bugs-6247-"))
        {
            require(!sum.short_run && p->count == 8, "reserve incomplete");
            p->group = "reserve";
        }
        else if (p->count == 8)
        {
            if (sum.short_run)
            {
                p->group = "recent";
            }
            else
            {
                p->group = strstr(dir, "2026-12-24") ? "test" : !strncmp(p->inputs, "ce1d858d", 8) ? "fit" : "variant";
                require(strstr(dir, "2026-12-24") || strstr(dir, "2026-12-26"), "date split");
            }
        }
        fprintf(sets, "%s\t%s\t%d\t%d\t%d\t%d\t%d\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%d\t%d\t%s\t%s\t%s\t%s\n",
                p->id, p->group, p->count * 8, sum.short_run, sum.retries, sum.over, sum.changed, sum.worst,
                sum.recorded, sum.today, sum.margin, sum.odd, sum.exact, sum.launches, sum.exact_launches, p->base, p->head, p->bench, p->inputs);
    }
    source = "input list";
    require(feof(in) && panel_count == 114, "input count");
    fclose(in);
    fclose(out);
    fclose(sets);
    fclose(check);
}

static void controls(void)
{
    source = "clocks";
    FILE *f = open_file("clocks", "r");
    char cell[64];
    unsigned long total, first, warm, samples, extra;
    Panel *p = NULL;
    for (int i = 0; i < panel_count; ++i)
    {
        if (!strcmp(panels[i].id, "64037b9b36656297"))
        {
            p = &panels[i];
        }
    }
    require(p && p->equal, "missing cc control");
    for (int i = 0; i < 64; ++i)
    {
        char name[64];
        snprintf(name, sizeof(name), "p%d-%s", i / 8 * 528, names[i % 8]);
        require(fscanf(f, "%63s %lu %lu %lu %lu %lu", cell, &total, &first, &warm, &samples, &extra) == 6 && !strcmp(cell, name), "clock identity");
        Cell *a = &p->cells[i];
        require(a->first == first && a->warm == warm && a->samples == samples && total == first + warm + samples + extra, "clock mismatch");
        overhead[i % 8] += extra * 1e-9 / 8;
    }
    fclose(f);
    f = open_file("plants", "r");
    FILE *g = open_file("tables/plants.tsv", "w");
    fprintf(g, "plant\tcell\tobserved_n\ttoday_n\texact_n\tratio\tlower\tupper\tretry_required\ttoday_s\texact_s\n");
    int n = 0;
    int k;
    while (fscanf(f, "%d %63s", &k, cell) == 2)
    {
        char file[256], stamp[128];
        snprintf(file, sizeof(file), "k%d/alone/%s.raw", k, cell);
        snprintf(stamp, sizeof(stamp), "test k%d alone %s", k, cell);
        Cell a = load_cell(file, stamp, 2);
        Decision d = decide((Path){ .a = &a.ab }, 1, 0, a.n);
        fprintf(g, "%d\t%s\t%d\t%d\t%d\t%.8f\t%.8f\t%.8f\t%d\t%.8f\t%.8f\n",
                k, cell, a.n, d.today, d.exact, d.ratio, d.lo, d.hi, d.over, d.today_s, d.exact_s);
        ++n;
    }
    source = "plant logs";
    require(n == 32, "planted cells");
    fclose(f);
    fclose(g);
}
