// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// Each bits field is ordered by target, not by level of implementation.
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DRIVERS = 4, TARGETS = 5, SERIES = 3, BUILTINS = 8491, FEATURES = 72, MAX_PROFILES = 12 };
static const char *const drivers[] = { "gcc", "clang", "cc", "opt" };
static const char *const families[] = { "iso", "gnu", "experimental" };
static const char *const arches[] = { "x86-64", "x86-64-v2", "x86-64-v3", "x86-64-v4", "znver5" };
static const char *const languages[] = {
    "c90", "iso9899:199409", "c99", "c11", "c17", "c23",
    "gnu90", "gnu99", "gnu11", "gnu17", "gnu23",
    "c2y", "gnu2y"
};
static const int offset[] = { 0, 6, 11, 13 };

typedef struct {
    char name[256];
    char masks[SERIES][DRIVERS][MAX_PROFILES][TARGETS+1];
} Answer;

typedef struct {
    unsigned yes[DRIVERS], available[DRIVERS];
    unsigned both_refs, one_ref, neither_driver, one_driver, two_drivers, extra, delta;
} Count;

static void check(int ok, const char *description)
{
    if (!ok) {
        fprintf(stderr, "isa comparison failed at %s\n", description);
        exit(EXIT_FAILURE);
    }
}

static FILE *open_table(const char *file, const char *mode)
{
    FILE *f = fopen(file, mode);
    check(f != NULL, file);
    return f;
}

static void finish(FILE *f)
{
    check(!ferror(f) && fclose(f) == 0, "table I/O");
}

static void read_answers(const char *kind, Answer *answers, size_t count, int series, int driver)
{
    char path[128], line[1024];
    int n = snprintf(path, sizeof path, "%s/%s-%s.tsv", drivers[driver], kind, families[series]);
    check(n > 0 && (size_t)n < sizeof path, "input path");
    FILE *f = open_table(path,"r");
    check(fgets(line, sizeof line, f) != NULL &&
        !strcmp(line, "name\tx86-64\tx86-64-v2\tx86-64-v3\tx86-64-v4\tznver5\n"), path);
    const int width = 2*(offset[series+1]-offset[series]);
    check(width <= MAX_PROFILES, path);
    for (size_t i = 0; i < count; ++i) {
        Answer *row = answers+i;
        check(fgets(line, sizeof line, f) != NULL && strchr(line,'\n') != NULL, path);
        char *col = strchr(line, '\t');
        check(col && col > line && (size_t)(col-line) < sizeof row->name, path);
        *col++ = 0;
        check(i == 0 || strcmp(answers[i-1].name, line) < 0, line);
        if (!row->name[0]) strcpy(row->name, line);
        check(!strcmp(row->name,line),line);
        for (int a = 0; a < TARGETS; ++a) {
            check((int)strcspn(col,"\n\t") == width, line);
            for (int p = 0; p < width; ++p) {
                char c = *col++;
                check(c == '1' || c == '0' || c == '-', line);
                row->masks[series][driver][p][a] = c;
            }
            check(*col++ == (a+1 == TARGETS ? '\n' : '\t'), line);
        }
        check(!*col,line);
    }
    check(!fgets(line,sizeof line,f) && feof(f), path);
    finish(f);
}

static void add(Count *sum, const Answer *row, int s, int p, int a)
{
    int known = 1;
    int yes[DRIVERS];
    for (int d = 0; d < DRIVERS; ++d) {
        char c = row->masks[s][d][p][a];
        known &= c != '-';
        yes[d] = c == '1';
        sum->available[d] += c != '-';
        sum->yes[d] += yes[d];
    }
    if (known) {
        sum->both_refs += yes[0] && yes[1];
        sum->one_ref += yes[0] != yes[1];
        sum->delta += yes[2] != yes[3];
        sum->extra += !yes[0] && !yes[1] && (yes[2] || yes[3]);
        if (yes[0] && yes[1]) {
            sum->neither_driver += !yes[2] && !yes[3];
            sum->one_driver += yes[2] != yes[3];
            sum->two_drivers += yes[2] && yes[3];
        }
    }
}

static void comparisons(const char *kind, const Answer *answers, size_t count, int experiment)
{
    char path[128];
    int n = snprintf(path, sizeof path, "%s%s-comparison.tsv", experiment ? "experimental-" : "", kind);
    check(n > 0 && (size_t)n < sizeof path, "comparison path");
    FILE *f = open_table(path,"w");
    fprintf(f, "name");
    for (int d=0; d<DRIVERS; ++d) fprintf(f, "\t%s_varies", drivers[d]);
    const int host[] = {experiment?0:10,experiment?2:6};
    for (int j=0; j<2; ++j) {
        int s = experiment ? 2 : j;
        const char *mode=languages[offset[s]+host[j]/2];
        for (int d=0; d<DRIVERS; ++d) fprintf(f,"\t%s_%s",drivers[d],mode);
    }
    fputc('\n',f);
    unsigned changed[DRIVERS]={0}, common=0, either=0;
    for (size_t i=0; i<count; ++i) {
        const Answer *row=answers+i;
        int varies[DRIVERS]={0};
        fprintf(f,"%s",row->name);
        for (int d=0; d<DRIVERS; ++d) {
            int complete=1;
            for (int s=0; s<SERIES; ++s) {
                if ((s==2)!=experiment) continue;
                for (int p=0; p<2*(offset[s+1]-offset[s]); ++p) {
                    const char *bits=row->masks[s][d][p];
                    if (strchr(bits,'-')) complete=0;
                    else for (int a=1; a<TARGETS; ++a) varies[d] |= bits[a]!=bits[0];
                }
            }
            changed[d] += varies[d];
            fprintf(f,"\t%c",varies[d]?'1':complete?'0':'-');
        }
        common += varies[0] && varies[1];
        either += varies[0] || varies[1];
        for (int j=0; j<2; ++j) {
            int s = experiment ? 2 : j;
            for (int d=0; d<DRIVERS; ++d) fprintf(f,"\t%s",row->masks[s][d][host[j]]);
        }
        fputc('\n',f);
    }
    finish(f);
    printf("%s changed %u %u %u %u. Reference intersection %u, union %u\n",path,
           changed[0],changed[1],changed[2],changed[3],common,either);
}

static void report(FILE *f, int exp, const char *kind, size_t count)
{
    Answer *v=calloc(count,sizeof *v);
    check(v!=NULL,"answers");
    for (int s=0; s<SERIES; ++s) {
        if ((s==2)!=exp) continue;
        for (int d=0; d<DRIVERS; ++d) read_answers(kind,v,count,s,d);
        for (int p=0; p<2*(offset[s+1]-offset[s]); ++p) {
            const char *mode=languages[offset[s]+p/2];
            for (int a=0; a<TARGETS; ++a) {
                Count sum={0};
                for (size_t i=0; i<count; ++i) add(&sum,v+i,s,p,a);
                fprintf(f,"%s\t%s\t%s\t%s",kind,mode,p%2?"freestanding":"hosted",arches[a]);
                int complete=1;
                for (int d=0; d<DRIVERS; ++d) {
                    check(sum.available[d]==count || !sum.available[d],mode);
                    if (sum.available[d]) fprintf(f,"\t%u",sum.yes[d]);
                    else { fprintf(f,"\t-"); complete=0; }
                }
                check(sum.both_refs==sum.neither_driver+sum.one_driver+sum.two_drivers,mode);
                if (complete) fprintf(f,"\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
                       sum.both_refs,sum.one_ref,sum.neither_driver,sum.one_driver,sum.two_drivers,sum.extra,sum.delta);
                else fprintf(f,"\t-\t-\t-\t-\t-\t-\t-\n");
            }
        }
    }
    comparisons(kind,v,count,exp);
    free(v);
}

int main(void)
{
    for (int exp=0; exp<2; ++exp) {
        FILE *f=open_table(exp?"experimental-counts.tsv":"counts.tsv","w");
        fprintf(f,"kind\tmode\tenvironment\ttarget\tgcc\tclang\tcc\topt\tboth_refs\tone_ref\tboth_refs_neither_buster\tboth_refs_one_buster\tboth_refs_both_buster\tneither_ref_some_buster\tdriver_delta\n");
        report(f,exp,"builtin",BUILTINS);
        report(f,exp,"features",FEATURES);
        finish(f);
    }
    return 0;
}
