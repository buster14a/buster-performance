// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Build a clause index and a case-by-case ledger from existing measurements.
// Never infer that success of an example proves the whole clause.
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_HEADINGS = 6400, MAX_CASES = 64, MAX_FIELDS = 32, DRIVERS = 5, MODES = 2 };

typedef struct {
    char key[96];
    char *source, *page, *area, *topic;
    char coverage[1024];
    unsigned count;
    int experiment;
} Heading;

typedef struct {
    char *name, *path, *revision;
    unsigned n;
    char *mode[MODES];
    char *locator[MAX_CASES], *label[MAX_CASES], *issue[MAX_CASES];
    char code[MAX_CASES][MODES][DRIVERS];
} Suite;

static Heading headings[MAX_HEADINGS];
static unsigned nheading, nlinked, ncase, nresults;
static const char *old, *matrix;
static const char *const drivers[] = { "gcc", "clang", "cc", "opt", "strict" };
static FILE *ledger, *summary;

static void need(int ok, const char *what)
{
    if (!ok) {
        fprintf(stderr, "check failed: %s\n", what);
        exit(EXIT_FAILURE);
    }
}

static char *save(const char *s)
{
    char *p = strdup(s);
    need(p != NULL, "allocate");
    return p;
}

static unsigned count(const char *s, unsigned limit)
{
    char *end;
    errno = 0;
    unsigned long v = strtoul(s, &end, 10);
    need(!errno && end != s && !*end && v && v <= limit, s);
    return (unsigned)v;
}

static FILE *open_file(const char *dir, const char *path, const char *mode)
{
    char full[2048];
    const int n = snprintf(full, sizeof full, "%s/%s", dir, path);
    need(n > 0 && n < (int)sizeof full, path);
    FILE *f = fopen(full, mode);
    need(f != NULL, full);
    return f;
}

static void done(FILE *f)
{
    need(!ferror(f) && fclose(f) == 0, "I/O");
}

static int read_fields(FILE *f, char **col, size_t width)
{
    static char *buf;
    static size_t cap;
    ssize_t len = getline(&buf, &cap, f);
    if (len < 0) {
        need(feof(f), "missing input");
        return 0;
    }
    while (len && (buf[len-1] == '\n' || buf[len-1] == '\r')) {
        buf[--len] = 0;
    }
    need(strlen(buf) == (size_t)len && width && width <= MAX_FIELDS, "input row");
    char *p = buf;
    for (size_t i = 0; i < width; ++i) {
        col[i] = p;
        p = strchr(p, '\t');
        need((p != NULL) == (i+1 < width), col[0]);
        if (p) {
            *p++ = 0;
        }
    }
    return 1;
}

static Heading *find(const char *key)
{
    for (unsigned i = 0; i < nheading; ++i) {
        if (!strcmp(key, headings[i].key)) return &headings[i];
    }
    return NULL;
}

static void index_text(const char *src, const char *dir, const char *file, int experiment)
{
    FILE *f = open_file(dir, file, "r");
    char *t[4];
    need(read_fields(f, t, 4) && !strcmp(t[0], "clause"), file);
    while (read_fields(f, t, 4)) {
        need(nheading < MAX_HEADINGS, "heading capacity");
        Heading *h = &headings[nheading];
        int n = snprintf(h->key, sizeof h->key, "%s:%s", src, t[0]);
        need(n > 0 && n < (int)sizeof h->key && !find(h->key), h->key);
        h->source = save(src);
        h->page = save(t[1]);
        h->area = save(t[2]);
        h->topic = save(t[3]);
        h->experiment = experiment;
        ++nheading;
    }
    done(f);
}

static void note(const char *links, const char *label)
{
    char *list = save(links), *state = NULL;
    unsigned seen = 0;
    for (char *p = strtok_r(list, ",", &state); p; p = strtok_r(NULL, ",", &state)) {
        Heading *h = find(p);
        need(h && !h->experiment, p);
        size_t used = strlen(h->coverage);
        need(used + strlen(label) + 2 <= sizeof h->coverage, "linked suites");
        if (used) strcat(h->coverage, ",");
        strcat(h->coverage, label);
        if (!h->count++) ++nlinked;
        ++seen;
    }
    need(seen > 0, label);
    free(list);
}

static void emit_index(int experiment, const char *file)
{
    FILE *f = open_file(".", file, "w");
    fprintf(f, "locator\tpdf_page\tarea\ttopic\tstatus\tsuites_or_cases\n");
    for (unsigned i = 0; i < nheading; ++i) {
        Heading *h = &headings[i];
        if (h->experiment == experiment) {
            fprintf(f, "%s\t%s\t%s\t%s\t%s\t%s\n", h->key, h->page, h->area,
                    h->topic, h->count ? "EXAMPLES" : "UNAUDITED", h->count ? h->coverage : "-");
        }
    }
    done(f);
}

static char outcome(char **t)
{
    if (strcmp(t[3], "0")) {
        need(!strcmp(t[4], "-") && !strcmp(t[5], "-"), "after compile");
        return !strcmp(t[3], "1") ? 'R' : 'E';
    }
    if (strcmp(t[4], "0")) {
        need(strcmp(t[4], "-") && !strcmp(t[5], "-"), "after link");
        return 'L';
    }
    need(strcmp(t[5], "-") != 0, "no execution");
    if (!strcmp(t[5], "0")) return 'P';
    return count(t[5], 255) < 124 ? 'W' : 'E';
}

static void measure(Suite *s)
{
    char file[512];
    const int external = s->path[0] == '@';
    int n = snprintf(file, sizeof file, "%s%s/results.tsv",
                     external ? "gates/" : "", s->path + external);
    need(n > 0 && n < (int)sizeof file, s->name);
    FILE *f = open_file(external ? old : matrix, file, "r");
    char *t[7];
    need(read_fields(f, t, 7) && !strcmp(t[0], "case") && !strcmp(t[5], "run"), file);
    while (read_fields(f, t, 7)) {
        unsigned i = count(t[0], s->n)-1, m = 0, d = 0;
        while (m < MODES && strcmp(s->mode[m], t[2])) ++m;
        while (d < DRIVERS && strcmp(drivers[d], t[1])) ++d;
        need(m < MODES && d < DRIVERS && !s->code[i][m][d], file);
        s->code[i][m][d] = outcome(t);
        ++nresults;
    }
    done(f);
    for (unsigned m = 0; m < MODES; ++m) {
        unsigned pass[DRIVERS] = { 0 };
        unsigned agree = 0, common = 0;
        for (unsigned i = 0; i < s->n; ++i) {
            char *c = s->code[i][m];
            fprintf(ledger, "%s\t%u\t%s\t%s\t%s\t%s\t%s", s->name, i+1, s->revision,
                    s->mode[m], s->locator[i], s->label[i], s->issue[i]);
            for (unsigned d = 0; d < DRIVERS; ++d) {
                need(c[d] != 0, "missing observation");
                fprintf(ledger, "\t%c", c[d]);
                pass[d] += c[d] == 'P';
            }
            agree += c[0] == c[1];
            common += c[2] == 'P' && c[3] == 'P';
            fprintf(ledger, "\t%s\t%s\n", c[0] == c[1] ? "same" : "different", s->path);
        }
        fprintf(summary, "%s\t%s\t%s\t%u", s->name, s->revision, s->mode[m], s->n);
        for (unsigned d = 0; d < DRIVERS; ++d) fprintf(summary, "\t%u", pass[d]);
        fprintf(summary, "\t%u\t%u\n", s->n-agree, common);
    }
    ncase += s->n;
}

static void suites(void)
{
    FILE *f = open_file(".", "suites.tsv", "r");
    char *t[7];
    need(read_fields(f, t, 7) && !strcmp(t[0], "suite"), "suite header");
    while (read_fields(f, t, 7)) {
        Suite s = { .name = save(t[0]), .path = save(t[1]), .revision = save(t[2]),
                    .n = count(t[3], MAX_CASES), .mode = { save(t[4]), save(t[5]) } };
        need(strcmp(s.mode[0], s.mode[1]) && !strncmp(s.mode[1], "gnu", 3), s.name);
        note(t[6], s.name);
        char *links = save(t[6]);
        for (unsigned i = 0; i < s.n; ++i) {
            s.locator[i] = links;
            s.label[i] = "suite";
            s.issue[i] = "-";
        }
        measure(&s);
        free(links);
        free(s.name);
        free(s.path);
        free(s.revision);
        free(s.mode[0]);
        free(s.mode[1]);
    }
    done(f);
}

static void c23_controls(void)
{
    FILE *f = open_file(old, "standards/controls.tsv", "r");
    char *t[9];
    need(read_fields(f, t, 9) && !strcmp(t[0], "case"), "controls header");
    Suite s = { .name = "edition", .path = "@6740/review-5dbde77e6", .revision = "5dbde77e6",
                .n = 24, .mode = { "c23", "gnu23" } };
    while (read_fields(f, t, 9)) {
        unsigned i = count(t[0], s.n)-1;
        need(s.locator[i] == NULL, "duplicate control");
        char links[256], name[64];
        int n = snprintf(links, sizeof links, "n3096:%s,n3220:%s", t[2], t[3]);
        need(n > 0 && n < (int)sizeof links, "locator");
        s.locator[i] = save(links);
        s.label[i] = save(t[1]);
        s.issue[i] = save(t[8]);
        snprintf(name, sizeof name, "edition.%u", i+1);
        note(links, name);
    }
    done(f);
    for (unsigned i = 0; i < s.n; ++i) need(s.locator[i] != NULL, "missing control");
    measure(&s);
    for (unsigned i = 0; i < s.n; ++i) {
        free(s.locator[i]);
        free(s.label[i]);
        free(s.issue[i]);
    }
}

static void corrections(void)
{
    FILE *f = open_file(".", "corrections.tsv", "r");
    char *t[5];
    need(read_fields(f, t, 5) && !strcmp(t[0], "source"), "corrections");
    while (read_fields(f, t, 5)) {
        if (strcmp(t[3], "-")) {
            char key[96];
            int n = snprintf(key, sizeof key, "fips:%s", t[3]);
            need(n > 0 && n < (int)sizeof key && find(key), "FIPS cross-reference");
        }
        if (!strcmp(t[0], "n1606")) {
            char key[96];
            int n = snprintf(key, sizeof key, "n1570:%s", t[2]);
            need(n > 0 && n < (int)sizeof key && find(key), "C11 cross-reference");
        }
        need(!strcmp(t[4], "UNAUDITED"), "unmeasured corrections");
    }
    done(f);
}

int main(int argc, char **argv)
{
    need(argc == 3, "clauses ORIGINAL_RECORD MATRIX_RECORD");
    old = argv[1];
    matrix = argv[2];
    index_text("fips", old, "standards/fips.tsv", 0);
    index_text("n325", ".", "n325.tsv", 0);
    index_text("n1256", old, "standards/n1256.tsv", 0);
    index_text("n1570", old, "standards/n1570.tsv", 0);
    index_text("n2310", old, "standards/n2310.tsv", 0);
    index_text("n3096", old, "standards/n3096.tsv", 0);
    index_text("n3220", old, "standards/n3220.tsv", 0);
    index_text("n3998", old, "standards/experimental/n3998.tsv", 1);
    corrections();
    ledger = open_file(".", "cases.tsv", "w");
    summary = open_file(".", "suites-by-mode.tsv", "w");
    fprintf(ledger, "suite\tcase\tbuild\tmode\tlocators\tlink_or_case\tissue\tgcc\tclang\tcc\topt\tstrict\treference_status\tpath\n");
    fprintf(summary, "suite\tbuild\tmode\tcases\tgcc\tclang\tcc\topt\tstrict\treference_differences\tboth_buster\n");
    suites();
    c23_controls();
    done(ledger);
    done(summary);
    emit_index(0, "clauses.tsv");
    emit_index(1, "experimental.tsv");
    printf("%u source locators, %u with examples, %u cases, %u observations\n",
           nheading, nlinked, ncase, nresults);
    for (unsigned i = 0; i < nheading; ++i) {
        free(headings[i].source);
        free(headings[i].page);
        free(headings[i].area);
        free(headings[i].topic);
    }
    return 0;
}
