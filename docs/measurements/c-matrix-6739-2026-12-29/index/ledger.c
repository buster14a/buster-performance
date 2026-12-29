// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Join pinned builtin records, target guards and __has_builtin replies by exact spelling.
// Run from a fresh output directory with types.tsv and the reviewed observations.
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

enum { CAP = 16000, G = 0, C = 1, CC = 2, OPT = 3 };
typedef struct {
    char *name;
    char *gcc, *isa[2], *pattern, *clang, *clangisa, *guard, *flags, *user, *role;
    char *data[4][3];
    int gen, x86, ex, cg, cx, cx64, refs;
    int first[7];
    bool description, alias;
    int mapped, missing;
    int calls;
} Row;

typedef struct {
    char *key, *type;
    int line;
} Key;

static Row rows[CAP];
static int n;
static Key types[4096];
static int nt;
static const char *path;
static int line;
static FILE *out, *inc;

static void check(bool valid, const char *message)
{
    if (!valid) {
        fprintf(stderr,"%s:%d: %s\n", path ? path : "input", line, message);
        exit(1);
    }
}

static char *save(const char *v)
{
    char *p = strdup(v);
    check(p != NULL,"allocation");
    return p;
}

static const char *txt(const char *s)
{
    return s && s[0] ? s : "-";
}

static void add(char **where, const char *value)
{
    if (value && value[0] && strcmp(value,"-") != 0) {
        if (*where) {
            const size_t a = strlen(*where), b = strlen(value);
            check(a+b < 32768,"output length");
            char *m = realloc(*where,a+b+2);
            check(m != NULL,"record");
            m[a]='|';
            memcpy(m+a+1,value,b+1);
            *where=m;
        } else *where=save(value);
    }
}

static int split(char *s, char **cells)
{
    char *t;
    int num=0;
    s[strcspn(s,"\r\n")]=0;
    do {
        check(num<64,"columns");
        cells[num++]=s;
        t=strchr(s,'\t');
        if (t) {
            *t=0;
            s=t+1;
        }
    } while (t);
    return num;
}

static void open_in(const char *file, const char *dir)
{
    static char name[2048];
    int z=snprintf(name,sizeof(name),"%s/%s",dir,file);
    check(z>0 && (size_t)z<sizeof(name),"path");
    path=name;
    line=0;
    inc=fopen(name,"r");
    check(inc!=NULL,"open");
}

static char buf[131072];
static char *f[64];
static int take(int nf)
{
    int more=fgets(buf,sizeof buf,inc)!=NULL;
    if (more) {
        ++line;
        check(strchr(buf,'\n')!=NULL,"line truncated");
        check(split(buf,f)==nf,"field count");
        if (line==1) more=take(nf);
    } else {
        check(!ferror(inc) && !fclose(inc),"read");
    }
    return more;
}

static Row *get(const char *s)
{
    int lo=0, hi=n;
    while(lo<hi) {
        int mid=(lo+hi)/2;
        if(strcmp(s,rows[mid].name)>0) lo=mid+1; else hi=mid;
    }
    return lo<n && !strcmp(rows[lo].name,s) ? &rows[lo] : NULL;
}

static FILE *make(const char *name)
{
    FILE *p=fopen(name,"w");
    check(p!=NULL,name);
    return p;
}

static void stop(FILE *p)
{
    check(!ferror(p) && !fclose(p),"write");
}

static void answers(const char *dir)
{
    const char *tool[]={"gcc","clang","buster-cc","buster-opt"};
    const char *variant[]={"iso","gnu","experimental"};
    const int cols[]={12,10,4};
    for(int t=0;t<4;t++) for(int v=0;v<3;v++) {
        char file[128];
        snprintf(file,sizeof file,"query-%s-%s.tsv",tool[t],variant[v]);
        open_in(file,dir);
        while(take(cols[v]+1)) {
            int i=line-2;
            if(t==0 && v==0) {
                check(n<CAP && (n==0 || strcmp(rows[n-1].name,f[0])<0),f[0]);
                rows[n++].name=save(f[0]);
            }
            check(i<n && !strcmp(rows[i].name,f[0]),"query order");
            char code[14]={0};
            for(int j=1;j<=cols[v];j++) {
                check(strlen(f[j])==1 && strchr("10-",*f[j]),"query cell");
                code[j-1]=*f[j];
            }
            rows[i].data[t][v]=save(code);
        }
        check(line==n+1,"profile size");
    }
}

static void keys(void)
{
    open_in("types.tsv",".");
    while(take(4)) {
        check(nt<4096,"types");
        types[nt++]=(Key){save(f[0]),save(f[1]),line};
    }
}

static Key *type_of(const char *key)
{
    Key *result = NULL;
    for(int i=0;i<nt;i++) if(!strcmp(types[i].key,key)) {
        result=&types[i];
        break;
    }
    return result;
}

static const char *resolve(void)
{
    const char *key=f[2];
    if(!strcmp(key,"0") || !strncmp(key,"E_CC",4)) {
        const char *name=f[0];
        if(!strncmp(name,"__builtin_ia32_pcmpestr",23))
            key = strstr(name,"strm")?"V16QI_FTYPE_V16QI_INT_V16QI_INT_INT":"INT_FTYPE_V16QI_INT_V16QI_INT_INT";
        else if(!strncmp(name,"__builtin_ia32_pcmpistr",23))
            key = strstr(name,"strm")?"V16QI_FTYPE_V16QI_V16QI_INT":"INT_FTYPE_V16QI_V16QI_INT";
        else {
            check(strstr(name,"comi")!=NULL && (!strcmp(f[3],"OPTION_MASK_ISA_SSE")||!strcmp(f[3],"OPTION_MASK_ISA_SSE2")),name);
            key=!strcmp(f[3],"OPTION_MASK_ISA_SSE2")?"INT_FTYPE_V2DF_V2DF":"INT_FTYPE_V4SF_V4SF";
        }
    }
    return key;
}

static void declarations(const char *dir)
{
    const char *names[]={"gcc-generic.tsv","gcc-x86.tsv","gcc-explicit.tsv",
        "clang-Builtins.tsv","clang-BuiltinsX86.tsv","clang-BuiltinsX86_64.tsv","mentions.tsv"};
    const int counts[]={10,7,3,12,12,12,2};
    for(int a=0;a<7;a++) {
        open_in(names[a],dir);
        while(take(counts[a])) {
            Row *r=get(f[0]);
            check(r!=NULL, f[0]);
            if(!r->first[a]) r->first[a]=line;
            if(a<=1) {
                const char *key=a?resolve():f[2];
                Key *k=type_of(key);
                if(a) {
                    ++r->x86;
                    add(&r->isa[0],f[3]);
                    add(&r->isa[1],f[4]);
                    add(&r->pattern,f[5]);
                } else {
                    ++r->gen;
                    r->alias |= !strcmp(f[3],"library");
                }
                check(k!=NULL || (a==0 && !strcmp(key,"BT_LAST")),key);
                if(k) {
                    add(&r->gcc,k->type);
                    r->mapped++;
                } else {
                    add(&r->gcc,"BT_LAST");
                    r->missing++;
                }
            } else if(a==2) {
                ++r->ex;
                r->role=save(f[2]);
            } else if(a<6) {
                if(a==3) ++r->cg;
                if(a==4) ++r->cx;
                if(a==5) ++r->cx64;
                add(&r->clang, f[2]);
                add(&r->clangisa, f[3]);
                add(&r->guard, f[4]);
                add(&r->user, f[5]);
                add(&r->flags,f[8]);
            } else ++r->refs;
        }
    }
}

static const char *scope(const Row *r)
{
    if(!r->gen && !r->x86 && !r->ex) {
        if(!r->cg && !r->cx && !r->cx64) return "mention-only";
        if(r->guard && !strcmp(r->guard,"C2Y_LANG")) return "Clang-C2y-only";
        if(r->guard && !strcmp(r->guard,"ALL_MS_LANGUAGES")) return "check-MS-mode";
        if(r->guard && strcmp(r->guard,"ALL_LANGUAGES") &&
           strcmp(r->guard,"ALL_GNU_LANGUAGES") && strcmp(r->guard,"C23_LANG")) return "check-language";
    }
    if(r->x86 || r->cx || r->cx64 || (r->role && !strcmp(r->role,"x86-registration"))) return "x86";
    if(r->alias || (r->user && strncmp(r->name,"__",2))) return "library";
    if(!strncmp(r->name,"__atomic",8) || !strncmp(r->name,"__c11_atomic",12) ||
       !strncmp(r->name,"__sync_",7)) return "atomic";
    if(!strncmp(r->name,"__builtin__ITM",14)) return "transactional";
    if(r->role) return r->role;
    if(r->guard && !strcmp(r->guard,"C23_LANG")) return "check-C23";
    return "generic";
}

static void profile(FILE *file, const Row *r, int which)
{
    fprintf(file,"%s",r->name);
    for(int i=0;i<4;i++) fprintf(file,"\t%s",r->data[i][which]);
    fputc('\n',file);
}

static void rows_out(void)
{
    FILE *iso=make("iso.tsv"), *gnu=make("gnu.tsv"), *e=make("experimental.tsv");
    FILE *cross=make("names.tsv");
    fputs("name\tgcc_ISO\tclang_ISO\tcc_ISO\topt_ISO\n",iso);
    fputs("name\tgcc_GNU\tclang_GNU\tcc_GNU\topt_GNU\n",gnu);
    fputs("name\tclang_language\tgcc_C2y\tclang_C2y\tcc_C2y\topt_C2y\n",e);
    fputs("name\tinspect\tgcc\tclang\tcc\topt\tgcc_generic\tgcc_x86\tgcc_explicit\tclang_common\tclang_x86\tclang_x86_64\tmanual\tfirst_mention\tcompiler_header_uses\tsignature_group\n",cross);
    int m=0,u=0;
    for(int i=0;i<n;i++) {
        Row *r=&rows[i];
        profile(iso,r,0);
        profile(gnu,r,1);
        fprintf(e,"%s\t%s",r->name,txt(r->guard));
        for(int j=0;j<4;j++) fprintf(e,"\t%s",r->data[j][2]);
        fputc('\n',e);
        const char *group=r->x86||r->cx||r->cx64||(r->role && !strcmp(r->role,"x86-registration"))?"x86":"common";
        fprintf(cross,"%s\t%s",r->name,scope(r));
        for(int j=0;j<4;j++) fprintf(cross,"\t%c",r->data[j][1][6]);
        for(int j=0;j<6;j++) fprintf(cross,"\t%d",r->first[j]);
        fprintf(cross,"\t%d\t%d\t%d\t%s\n",r->refs,r->first[6],r->calls,group);
        m+=r->mapped;
        u+=r->missing;
    }
    stop(cross); stop(iso); stop(gnu); stop(e);
    printf("spellings %d, gcc signatures %d, special %d\n",n,m,u);
    for(int a=0;a<2;a++) {
        out=make(a?"x86.tsv":"common.tsv");
        fputs("name\tgcc_symbolic\tclang_signature\tclang_languages\tclang_header\tclang_flags\tgcc_mask\tgcc_mask2\tgcc_pattern\tclang_features\tgcc_extra\n",out);
        for(int i=0;i<n;i++) {
            Row *r=&rows[i];
            bool arch=r->x86 || r->cx || r->cx64 || (r->role && !strcmp(r->role,"x86-registration"));
            if(arch==a)
                fprintf(out,"%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",r->name,txt(r->gcc),
                    txt(r->clang),txt(r->guard),txt(r->user),txt(r->flags),txt(r->isa[0]),txt(r->isa[1]),
                    txt(r->pattern),txt(r->clangisa),txt(r->role));
        }
        stop(out);
    }
}

typedef struct {
    char *name;
    char *forms[4];
    int functions[4], macros[4], targets[4];
    char *m_uses[4];
    char *uses[4];
} Api;
static Api api[10000];
static int n_api;

static Api *lookup(const char *id, bool optional)
{
    int lo=0, hi=n_api;
    while(lo<hi) {
        int mid=(lo+hi)/2;
        if(strcmp(id,api[mid].name)>0) lo=mid+1; else hi=mid;
    }
    if(optional && (lo>=n_api || strcmp(id,api[lo].name))) return NULL;
    check(lo<n_api && !strcmp(id,api[lo].name),id);
    return &api[lo];
}

static void headers(const char *dir)
{
    open_in("surface.tsv",dir);
    while(take(5)) {
        check(n_api<10000 && (n_api==0 || strcmp(api[n_api-1].name,f[0])<0),f[0]);
        Api *a=&api[n_api++];
        a->name=save(f[0]);
        for(int p=0;p<4;p++) a->forms[p]=save(f[p+1]);
    }
    const char *profiles[]={"O0/gcc","O2/gcc","O0/clang","O2/clang"};
    for (int p=0;p<4;p++) {
        char file[128];
        snprintf(file,sizeof file,"%s-fns.tsv",profiles[p]);
        open_in(file,dir);
        while(take(4)) {
            if(strcmp(f[1],"function")) continue;
            Api *a=lookup(f[0],false);
            check(strchr(a->forms[p],'F')!=NULL,"unexpected function");
            check(!a->functions[p],a->name);
            a->functions[p]=line;
        }
        for(int m=0;m<2;m++) {
            snprintf(file,sizeof file,"%s-%s.tsv",profiles[p],m?"macros":"targets");
            open_in(file,dir);
            while(take(6)) {
                if(m && !strcmp(f[1],"object")) continue;
                Api *a=lookup(f[0],m);
                if(m && (!a || !strchr(a->forms[p],'M'))) continue;
                if(m) {
                    a->macros[p]=line;
                    free(a->m_uses[p]);
                    a->m_uses[p]=save(f[5]);
                    continue;
                } else {
                    check(!a->targets[p] && a->functions[p],a->name);
                    a->targets[p]=line;
                }
                if(strcmp(f[5],"-")!=0) {
                    char *token=strtok(f[5],",");
                    while(token) {
                        Row *r=get(token);
                        check(r!=NULL,token);
                        add(&a->uses[p],token);
                        ++r->calls;
                        token=strtok(NULL,",");
                    }
                }
            }
        }
        snprintf(file,sizeof file,"api-%s-%s.tsv",p<2?"gcc":"clang",p%2?"O2":"O0");
        FILE *map=make(file);
        fputs("api\tform\tfunction\ttarget\tmacro\tdirect_mentions\n",map);
        for(int j=0;j<n_api;j++) {
            Api *a=&api[j];
            check(!!a->functions[p]==!!strchr(a->forms[p],'F'),a->name);
            check(!!a->macros[p]==!!strchr(a->forms[p],'M'),a->name);
            check(!!a->functions[p]==!!a->targets[p],a->name);
            if(a->m_uses[p] && strcmp(a->m_uses[p],"-")) {
                char *token=strtok(a->m_uses[p],",");
                while(token) {
                    Row *r=get(token);
                    check(r!=NULL,token);
                    add(&a->uses[p],token);
                    ++r->calls;
                    token=strtok(NULL,",");
                }
            }
            fprintf(map,"%s\t%s\t%d\t%d\t%d\t%s\n",a->name,a->forms[p],
                a->functions[p],a->targets[p],a->macros[p],txt(a->uses[p]));
        }
        stop(map);
    }
    printf("compiler header names %d\n",n_api);
}

static void dynamic_queries(const char *selector, const char *mainline, const char *ce)
{
    const char *series[]={"iso","gnu","experimental"};
    const char *drivers[]={"gcc","clang","buster-cc","buster-opt"};
    const char *editions[]={"c90","iso9899:199409","c99","c11","c17","c23",
                            "gnu90","gnu99","gnu11","gnu17","gnu23","c2y","gnu2y"};
    const int cols[]={12,10,4};
    const int first[]={0,6,11};
    const char *data[]={selector,selector,mainline,mainline,ce,ce,ce,ce};
    static char runs[CAP][8][13];
    for(int v=0;v<3;v++) {
        char file[128];
        for(int t=0;t<8;t++) {
            int driver=t<4 ? CC+(t%2) : t-4;
            snprintf(file,sizeof file,"query-%s-%s.tsv",drivers[driver],series[v]);
            open_in(file,data[t]);
            check(fgets(buf,sizeof buf,inc)!=NULL && strchr(buf,'\n'),"profile header");
            ++line;
            check(split(buf,f)==cols[v]+1 && strcmp(f[0],"name")==0,"profile width");
            for(int j=0;j<cols[v];j++) {
                char col[64];
                snprintf(col,sizeof col,"%s.%s",editions[first[v]+j/2],j%2?"freestanding":"hosted");
                check(!strcmp(f[j+1],col),col);
            }
            while(take(cols[v]+1)) {
                int i=line-2;
                check(i<n && !strcmp(rows[i].name,f[0]),"profile spelling");
                for(int j=1;j<=cols[v];j++) {
                    check(strlen(f[j])==1 && strchr("10-",*f[j]),"query result");
                    runs[i][t][j-1]=*f[j];
                }
                runs[i][t][cols[v]]=0;
                if(t==2 || t==3)
                    check(!strcmp(rows[i].data[driver][v],runs[i][t]),"mainline answer changed");
            }
            check(line==n+1,"profile size");
        }
        snprintf(file,sizeof file,"selector-%s.tsv",series[v]);
        FILE *s=make(file);
        snprintf(file,sizeof file,"constexpr-%s.tsv",series[v]);
        FILE *c=make(file);
        fputs("name\tcc_5dbd\topt_5dbd\n",s);
        fputs("name\tgcc\tclang\tcc_5dbd\topt_5dbd\n",c);
        for(int i=0;i<n;i++) {
            fprintf(s,"%s\t%s\t%s\n",rows[i].name,runs[i][0],runs[i][1]);
            fprintf(c,"%s\t%s\t%s\t%s\t%s\n",rows[i].name,
                runs[i][4],runs[i][5],runs[i][6],runs[i][7]);
        }
        stop(s);
        stop(c);
    }
}

int main(int argc, char **argv)
{
    check(argc==6,"pass the inventory, headers, selector, mainline and constexpr directories");
    answers(argv[1]);
    keys();
    declarations(argv[1]);
    headers(argv[2]);
    rows_out();
    dynamic_queries(argv[3],argv[4],argv[5]);
    return 0;
}
