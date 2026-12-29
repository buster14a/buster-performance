// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Narrow witness: only an adjacent build.log at the archive pin. Never
// infer address movement from different executable hashes or pad names.
static const char *symbols[] = {
    "wf_eval_expr",
    "wf_lower_function_body_fast",
    "wf_lex_tile_core",
    "wf_pp_expand_raw_to_tile",
    "wf_encode_flush",
    "wf_handle_directive",
    "wf_warp_inactive_if"
};

typedef struct Places Places;
struct Places
{
    unsigned long pc[2][8];
};

static int compare(const Places *a)
{
    int same = 1, distinct = 1;
    for (int i = 0; i < 8; ++i)
    {
        same &= a->pc[0][i] % 4096 == a->pc[1][i] % 4096;
        for (int b = 0; b < 2; ++b)
        {
            distinct &= a->pc[b][i] != 0;
            for (int j = 0; j < i; ++j)
            {
                distinct &= a->pc[b][i] % 4096 != a->pc[b][j] % 4096;
            }
        }
    }
    return !distinct ? -1 : same;
}

static int placement(FILE *out, const Panel *p, const char *dir)
{
    char path[512], line[4096];
    snprintf(path, sizeof(path), "%s/build.log", dir);
    FILE *f = fopen(path, "r");
    int status = -1;
    if (f)
    {
        Places a[7] = { 0 };
        int b = -1, i = -1, revisions = 0;
        while (fgets(line, sizeof(line), f))
        {
            char *at = strstr(line, "base is ");
            if (at && !strncmp(at + 8, p->base, 7))
            {
                revisions |= 1;
            }
            at = strstr(line, "head is ");
            if (at && !strncmp(at + 8, p->head, 7))
            {
                revisions |= 2;
            }
            if (!strncmp(line, "placement[", 10))
            {
                char *base = strstr(line, "/base/p");
                char *head = strstr(line, "/head/p");
                char *part = base ? base : head;
                int pad;
                require(part && sscanf(part + 7, "%d/", &pad) == 1 && pad >= 0 && pad <= 3696 && !(pad % 528), "placement tag");
                i = pad / 528;
                b = !base;
            }
            char symbol[80];
            unsigned long pc;
            unsigned offset, low;
            if (i >= 0 && sscanf(line, " %79s 0x%lx (page_off=0x%x line_off=0x%x)", symbol, &pc, &offset, &low) == 4)
            {
                require(pc % 4096 == offset && pc % 64 == low, "address arithmetic");
                for (int j = 0; j < 7; ++j)
                {
                    if (!strcmp(symbols[j], symbol))
                    {
                        require(!a[j].pc[b][i] || a[j].pc[b][i] == pc, "conflicting offset");
                        a[j].pc[b][i] = pc;
                    }
                }
            }
        }
        fclose(f);
        status = revisions == 3;
        for (int j = 0; j < 7; ++j)
        {
            int s = compare(&a[j]);
            if (s < status)
            {
                status = s;
            }
            for (int k = 0; k < 8; ++k)
            {
                unsigned long x = a[j].pc[0][k], y = a[j].pc[1][k];
                fprintf(out, "%s\t%s\t%d\t%lx\t%lx\t%lu\t%lu\t%lu\t%lu\t%d\n",
                        p->id, symbols[j], k * 528, x, y, x % 4096, y % 4096, x / 64 % 64, y / 64 % 64, s);
            }
        }
        if (revisions != 3)
        {
            status = -1;
        }
    }
    return status;
}

static void placements(void)
{
    source = "placement fixtures";
    Places a = { 0 };
    for (int i = 0; i < 8; ++i)
    {
        a.pc[0][i] = 8192 + 528 * i;
        a.pc[1][i] = a.pc[0][i] + 4096;
    }
    require(compare(&a) == 1, "matched page offsets");
    a.pc[1][7] += 16;
    require(compare(&a) == 0, "unequal page offsets");
    a.pc[1][7] = a.pc[1][0] + 4096;
    require(compare(&a) == -1, "page-only move");
    a.pc[1][7] = 0;
    require(compare(&a) == -1, "missing symbol");
    FILE *in = open_file("inputs.tsv", "r");
    FILE *out = open_file("tables/placements.tsv", "w");
    FILE *logs = open_file("tables/layout.tsv", "w");
    fprintf(out, "id\tsymbol\tpad\tbase_hex\thead_hex\tbase_offset\thead_offset\tbase_line\thead_line\tmatched_series\n");
    fprintf(logs, "id\tstatus\n");
    Pool matched = { .name = "matched" };
    for (int i = 0; i < panel_count; ++i)
    {
        char line[1024], dir[256];
        require(fgets(line, sizeof(line), in) && sscanf(line, "%*s %255s", dir) == 1, "missing source");
        source = dir;
        Panel *p = &panels[i];
        int s = placement(out, p, dir);
        fprintf(logs, "%s\t%s\n", p->id, s < 0 ? "unverified" : s ? "matched" : "different");
        if (s == 1 && !strcmp(p->group, "fit"))
        {
            matched.s[matched.size++] = p;
        }
    }
    fclose(in);
    fclose(out);
    fclose(logs);
    source = "layout check";
    require(matched.size > 0, "no matched panels");
    FILE *g = open_file("tables/matched.tsv", "w");
    fprintf(g, "corpus\tmethod\tbp\tpass\talarm\tcell_s\n");
    for (int c = 0; c < 8; ++c)
    {
        for (int j = 0; j < BUSTER_COUNT(bp); ++j)
        {
            double theta = percent(bp[j]);
            Rates now = baseline(&matched, c, theta);
            Rates next = sign_cell(&matched, &local[c], c, theta, 1, 1);
            fprintf(g, "%s\ttoday\t%d\t%.10g\t%.10g\t%.6f\n", names[c], bp[j], now.pass, now.alarm, now.seconds);
            fprintf(g, "%s\tlocal\t%d\t%.10g\t%.10g\t%.6f\n", names[c], bp[j], next.pass, next.alarm, next.seconds);
        }
    }
    fclose(g);
}
