// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Verify the private declaration work and compare it with the fixed snapshot.
// Traces only, no time conversion. Inputs are this experiment's own TSVs.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#ifdef NDEBUG
#error Run the study with assertions
#endif

typedef struct
{
    unsigned kind, id, tokens, mentions, count, resolved;
} Record;

typedef struct
{
    unsigned hits, unused, remaining, duplicated, both, demand, resolved;
    uint64_t tokens, resolved_tokens;
} Work;

static Record baseline[100000];
static unsigned size;
static char directory[3000];
static char file[4096];

static FILE* open_input(const char* label, char mode, unsigned limit, const char* suffix)
{
    int n = snprintf(file,sizeof(file),"%s/%s.%c%u.%s",directory,label,mode,limit,suffix);
    assert(n > 0 && n < (int)sizeof(file));
    FILE* f = fopen(file,"r");
    if (!f) perror(file);
    assert(f);
    return f;
}

static unsigned get(const char* line, const char* key)
{
    const char* p = strstr(line,key);
    assert(p);
    p += strlen(key);
    char* q;
    unsigned long v = strtoul(p,&q,10);
    assert(v <= UINT32_MAX && p != q && (*q == ' ' || *q == '\n'));
    return (unsigned)v;
}

static void profile(const char* label, char mode, unsigned limit)
{
    char line[1024], prep[1024] = {0}, jobs[1024] = {0};
    unsigned ok = 0, retained = 0, checks = 0;
    FILE* f = open_input(label,mode,limit,"obs");
    while (fgets(line,sizeof(line),f))
    {
        if (!strncmp(line,"preparation ",12)) strcpy(prep,line);
        if (!strncmp(line,"isolated structs=",17)) strcpy(jobs,line);
        if (!strncmp(line,"isolated retained=",18))
        {
            retained = get(line," retained=");
            checks = get(line," checks=");
        }
        if (!strncmp(line,"isolated sealed_bytes=",22) && !get(line," serial_jobs_so_far=")) ok |= 1;
        if (!strncmp(line,"isolated order_equal=1 ",23)) ok |= 2;
        if (!strncmp(line,"replay order=isolated ",22) && get(line," pre_elf_equal=") == 1) ok |= 4;
        if (!strcmp(line,"serial_elf_equal=1\n")) ok |= 8;
    }
    assert(feof(f) && !fclose(f) && ok == 15 && retained && checks);
    assert(get(prep," window=") == (mode == 'w' ? limit : 0));
    assert(get(prep," min=") == (mode == 'm' ? limit : 0));
    Work w[2] = {0};
    f = open_input(label,mode,limit,"demands.tsv");
    assert(fgets(line,sizeof(line),f));
    unsigned n = 0;
    while (fgets(line,sizeof(line),f))
    {
        char kind[8];
        Record r;
        assert(sscanf(line,"%7s%u%u%u%u%u",kind,&r.id,&r.tokens,&r.mentions,&r.count,&r.resolved)==6);
        r.kind = !strcmp(kind,"proto");
        assert(r.kind || !strcmp(kind,"struct"));
        assert(n < sizeof(baseline)/sizeof(*baseline) && r.resolved <= 1);
        if (mode == 'm' && !limit) baseline[n] = r;
        Record a = baseline[n++];
        assert(a.id == r.id && a.kind == r.kind && a.tokens == r.tokens && a.mentions == r.mentions);
        Work* p = w+r.kind;
        p->hits += r.resolved && a.count;
        p->unused += r.resolved && !a.count;
        p->remaining += r.count != 0;
        p->both += r.count && r.resolved;
        p->duplicated += r.count > 1 ? r.count-1 : 0;
        p->demand += r.count;
        p->resolved += r.resolved;
        p->tokens += (uint64_t)r.tokens*r.count;
        p->resolved_tokens += (uint64_t)r.tokens*r.resolved;
    }
    if (!limit && mode == 'm') size = n;
    assert(feof(f) && !fclose(f) && size == n);
    assert(w[0].resolved == get(prep," resolved_structs="));
    assert(w[1].resolved == get(prep," resolved_protos="));
    assert(w[0].demand == get(jobs," lazy=") && w[1].demand == get(jobs," protos="));
    assert(w[0].tokens == get(prep," estimated_private_struct_tokens="));
    assert(w[0].tokens+w[1].tokens == get(prep," estimated_private_tokens="));
    assert(w[0].resolved_tokens+w[1].resolved_tokens == get(prep," estimated_coordinator_tokens="));
    unsigned sum[18] = {0};
    f = open_input(label,mode,limit,"tsv");
    assert(fgets(line,sizeof(line),f));
    unsigned ordinal = 0;
    while (fgets(line,sizeof(line),f))
    {
        unsigned row[18];
        char* at = line;
        for (unsigned k = 0; k < 18; k++)
        {
            char* next;
            unsigned long v = strtoul(at,&next,10);
            assert(next > at && v <= UINT32_MAX && *next == (k == 17 ? '\n':'\t'));
            row[k] = (unsigned)v;
            at = next+1;
        }
        assert(row[0] == ++ordinal && row[2] == (ordinal > retained));
        if (!row[2])
            for (unsigned k = 6; k <= 12; k++) sum[k] += row[k];
    }
    assert(feof(f) && !fclose(f) && ordinal == retained+checks);
    assert(sum[6] == w[0].demand && sum[7] == w[1].demand && sum[9] == get(prep," private_fields="));
    assert(sum[10] == get(prep," private_sigs="));
    printf("%s\t%s\t%u\t%u\t%u\t%u",label,mode == 'm' ? "mentions":"commits",limit,
           get(prep," versions="),get(prep," selected_structs="),get(prep," selected_protos="));
    for (unsigned k = 0; k < 2; k++)
        printf("\t%u\t%u\t%u\t%u\t%u\t%u\t%u",w[k].resolved,w[k].unused,w[k].demand,w[k].remaining,
               w[k].duplicated,w[k].both,(unsigned)w[k].tokens);
    printf("\t%u\t%u\t%u\t%u\t%u\t%u\n",get(prep," fields="),sum[9],get(prep," sigs="),sum[10],
           get(prep," estimated_coordinator_tokens="),get(prep," estimated_private_tokens="));
}

int main(int argc, char** argv)
{
    assert(argc == 2 && strlen(argv[1]) < sizeof(directory));
    strcpy(directory,argv[1]);
    const unsigned mentions[] = {0,1,2,3,4,6,8,12,16,24,32,48,64};
    const unsigned commits[] = {0,1,8,16,32,64,128,256,512};
    const char* labels[] = {"raddbg","radbin","lnk"};
    puts("input\tstrategy\tlimit\tversions\tchosen_structs\tchosen_protos\tresolved_structs\textra_structs\tprivate_structs\tunique_structs\trepeated_structs\tboth_structs\tstruct_tokens\tresolved_protos\textra_protos\tprivate_protos\tunique_protos\trepeated_protos\tboth_protos\tproto_tokens\tcoordinator_fields\tprivate_fields\tcoordinator_sigs\tprivate_sigs\tcoordinator_tokens\tprivate_tokens");
    for (unsigned n = 0; n < 3; n++)
    {
        for (unsigned i = 0; i < sizeof(mentions)/sizeof(*mentions); i++) profile(labels[n],'m',mentions[i]);
        for (unsigned i = 0; i < sizeof(commits)/sizeof(*commits); i++) profile(labels[n],'w',commits[i]);
    }
    return 0;
}
