// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The report is an index over pinned observations. Preserve unknowns.
typedef struct {
    char name[96], scope[32], query[5], table[24];
    char macro, gcc_macro, decl[4];
    int row;
    int group;
} Name;

static Name builtin[8491], api[7897];
static int nb, na;
static FILE *detail;
static int rows;
static const char *path;
static char *v[64];
static int n;

static void check(int ok)
{
    if (!ok) {
        fprintf(stderr, "input invariant at %s line %d\n", path, rows);
        exit(1);
    }
}

static void copy(char *dst, size_t cap, const char *src)
{
    check(strlen(src)<cap);
    strcpy(dst,src);
}

static FILE *open_file(const char *file, const char *mode)
{
    FILE *f=fopen(file,mode);
    if (!f) { perror(file); exit(1); }
    return f;
}

static void close_file(FILE *file)
{
    check(!ferror(file) && !fclose(file));
}

static int table(const char *file, int fields, void (*visit)(void))
{
    path=file;
    FILE *fp=open_file(file,"r");
    char *s=NULL;
    size_t cap=0;
    rows=0;
    while (getline(&s,&cap,fp)>=0) {
        ++rows;
        s[strcspn(s,"\r\n")]=0;
        n=0;
        for(char *p=s;p;) {
            check(n<64);
            v[n++]=p;
            p=strchr(p,'\t');
            if (p) *p++=0;
        }
        check(n==fields);
        if (rows>1) visit();
    }
    close_file(fp);
    free(s);
    return rows-1;
}

static int compare(const void *key, const void *cell)
{
    return strcmp(key,((const Name *)cell)->name);
}

static Name *find(const char *key, int header)
{
    Name *p=bsearch(key,header?api:builtin,(size_t)(header?na:nb),sizeof(Name),compare);
    check(p!=NULL);
    return p;
}

static Name *add(Name *list, int *count, int limit)
{
    check(*count<limit && (*count==0 || strcmp(list[*count-1].name,v[0])<0));
    Name *a=&list[(*count)++];
    copy(a->name,sizeof(a->name),v[0]);
    strcpy(a->decl,"---");
    return a;
}

static void names(void)
{
    Name *p=add(builtin,&nb,8491);
    copy(p->scope,sizeof(p->scope),v[1]);
    copy(p->table,sizeof(p->table),v[15]);
    for(int i=0;i<4;i++) {
        check(strlen(v[i+2])==1 && strchr("01",v[i+2][0])!=NULL);
        p->query[i]=v[i+2][0];
    }
}

static void macros(void)
{
    Name *p=add(api,&na,7897);
    for(int i=1;i<21;i++) {
        check(strlen(v[i])==1 && strchr("01",v[i][0])!=NULL);
        check(!strcmp(v[i],v[(i>=9 && i<=12)?9:1]));
    }
    p->macro=*v[1];
    p->gcc_macro=*v[9];
}

static int driver(const char *s)
{
    static const char *const label[]={"gcc","clang","cc","opt","strict"};
    for (int i=0;i<5;i++) if (!strcmp(label[i],s)) return i;
    check(0);
    return -1;
}

static void types(void)
{
    Name *p=find(v[4],1);
    int d=driver(v[0])-1;
    check(d>=0 && d<=2 && p->decl[d]=='-');
    check(!strcmp(v[5],"111") || !strcmp(v[5],"R"));
    p->decl[d]=*v[5]=='R'?'R':'P';
    int line=atoi(v[3]);
    check(!p->row || p->row==line);
    p->row=line;
    p->group=atoi(v[1]);
}

static int sig_rows;
static void symbols(void)
{
    Name *p=find(v[0],0);
    check(!p->row);
    check(strstr(path,p->table)!=NULL);
    p->row=rows;
    ++sig_rows;
}

typedef struct {
    char key[96];
    const char *origin,*issue,*action;
    char type[4],fold[4],run[4],init[4],query[4];
    int header, count[3][5];
} Slice;
static Slice samples[1024];
static int ns;

static Slice *sample(const char *name,int header,const char *origin,const char *issue,const char *action)
{
    find(name,header);
    for(int i=0;i<ns;i++)
        if (samples[i].header==header && !strcmp(samples[i].key,name) && !strcmp(samples[i].origin,origin))
            return &samples[i];
    check(ns<1024);
    Slice *p=&samples[ns++];
    copy(p->key,sizeof(p->key),name);
    p->origin=origin;
    p->issue=issue;
    p->action=action;
    p->header=header;
    strcpy(p->type,"---");
    strcpy(p->fold,"---");
    strcpy(p->run,"---");
    strcpy(p->init,"---");
    strcpy(p->query,"---");
    return p;
}

static void observe(Slice *p,int d,int kind,char outcome)
{
    if (d<2) return;
    d-=2;
    check(kind>=0 && kind<=4);
    char *a[]={p->type,p->fold,p->init,p->run,p->query};
    char prev=a[kind][d];
    if (prev=='-') a[kind][d]=outcome;
    else if (prev!=outcome) a[kind][d]='M';
    p->count[d][kind]++;
}

static char outcome(int col,int execute)
{
    if(strcmp(v[col],"0")) return 'R';
    if(!execute) return 'P';
    if(strcmp(v[col+1],"0")) return 'L';
    return strcmp(v[col+2],"0")?'W':'P';
}

static void bits(void)
{
    int kind=!strcmp(v[3],"type")?0:!strcmp(v[3],"fold")?1:3;
    check(kind!=3 || !strcmp(v[3],"runtime"));
    Slice *p=sample(v[1],0,"bits","6739",strstr(v[1],"clrsb")?"compare-sign-branch":"check-lowering");
    observe(p,driver(v[2]),kind,outcome(4,kind==3));
}

static const char *const reverse_names[]={"__builtin_bitreverse8","__builtin_bitreverse16","__builtin_bitreverse32","__builtin_bitreverse64"};
static const char *const sign_names[]={"__builtin_clrsb","__builtin_clrsbl","__builtin_clrsbll"};
static const char *const relations[]={"__builtin_isgreater","__builtin_isgreaterequal","__builtin_isless","__builtin_islessequal","__builtin_islessgreater","__builtin_isunordered"};
static const char *const rotations[]={"__builtin_rotateleft32","__builtin_rotateright32","__builtin_rotateleft64","__builtin_rotateright64"};

static void candidate(void)
{
    int i=atoi(v[0])-1;
    int d=driver(v[2]);
    int rev=strstr(path,"6753")!=NULL;
    int rel=strstr(path,"6742")!=NULL;
    check(i>=0 && i<(rev?4:rel?6:3));
    Slice *p=sample(rev?reverse_names[i]:rel?relations[i]:sign_names[i],0,
                    rev?"reverse":rel?"relations":"sign",
                    rev?"6791":rel?"6784":"6794",rel?"check-fold-and-wide":"integrate");
    int kind=rel || !strcmp(v[1],"expression")?3:!strcmp(v[1],"initializer")?2:1;
    check(kind!=1 || !strcmp(v[1],"assertion"));
    char c=outcome(4,1);
    observe(p,d,kind,c);
    if(kind==3) observe(p,d,0,c);
}

static void rotate(void)
{
    int fold=!strcmp(v[0],"rot.c");
    check(fold || !strcmp(v[0],"rot-runtime.c"));
    int d=driver(v[1]);
    for(int i=0;i<4;i++) {
        Slice *p=sample(rotations[i],0,"rotations","6789","check-on-integrated-base");
        char c=outcome(3,1);
        if (fold && c=='R') check(strstr(v[6],rotations[i])!=NULL);
        observe(p,d,fold?1:3,c);
    }
}

static void changed(void)
{
    if (strcmp(v[1],"gnu")) return;
    int d=!strcmp(v[0],"buster-cc")?2:!strcmp(v[0],"buster-opt")?3:0;
    check(d!=0);
    int found=0;
    for(int k=0;k<ns;k++) {
        Slice *p=&samples[k];
        if (!strcmp(v[2],p->key) && strcmp(p->origin,"bits")) {
            check(strlen(v[4])==19 && v[4][12]=='1');
            observe(p,d,4,'1');
            found++;
        }
    }
    check(found==1);
}

static void shifts(void)
{
    int i=atoi(v[0]);
    check(i>=1 && i<=16);
    const char *issue=i<=3?"6846":i<=6?"6819":i<=8?"6832":"6847";
    for(int h=0;h<2;h++) {
        Slice *p=sample(v[1+h],h,"shifts",issue,i>=4 && i<=6?"integrate":"retest-slice");
        for(int d=2;d<=4;d++) {
            int k=9+(d-2)*4;
            int width=h;
            check(!strcmp(v[k+width],"pass") || !strcmp(v[k+width],"refused"));
            observe(p,d,3,!strcmp(v[k+width],"pass")?'P':'R');
            if(!h) {
                check(!strcmp(v[k+2],"pass") || !strcmp(v[k+2],"refused"));
                observe(p,d,2,!strcmp(v[k+2],"pass")?'P':'R');
                check(!strcmp(v[k+3],"yes") || !strcmp(v[k+3],"no"));
                observe(p,d,4,!strcmp(v[k+3],"yes")?'1':'0');
            }
        }
    }
}

static void operations(void)
{
    const char *name=v[0];
    const char *issue=
        strstr(name,"_mulhi")?"6853":strstr(name,"_min_") || strstr(name,"_max_")?"6854":
        strstr(name,"_avg_")?"6862":strstr(name,"_sad_")?"6863":
        strstr(name,"_madd_")?"6864":strstr(name,"_pack")?"6865":
        strstr(name,"_adds_") || strstr(name,"_subs_")?"6861":
        strstr(name,"_unpack")?"6593":"6739";
    Slice *p=sample(name,1,strstr(path,"arithmetic")?"arithmetic":"multiply",
                    issue,"check-lanes-and-lowering");
    observe(p,driver(v[2]),3,outcome(3,1));
}

static int math_form;
static char math_name[183][96], math_issue[183][16], math_action[183][48];
static int math_runtime[183][5], math_expected[183][5], math_init[183], math_i;
static unsigned char math_seen[183][5][4];

static void math_names(void)
{
    check(math_i<183 && atoi(v[0])==math_i+1);
    copy(math_name[math_i],sizeof(math_name[0]),v[1]);
    math_init[math_i]=atoi(v[6]);
    ++math_i;
}

static int math_index(int col)
{
    int k=atoi(v[col])-1;
    check(k>=0 && k<183 && !strcmp(math_name[k],v[col+1]));
    return k;
}

static void math_plan(void)
{
    int k=math_index(0);
    check(!*math_issue[k]);
    copy(math_issue[k],sizeof(math_issue[k]),v[2]);
    copy(math_action[k],sizeof(math_action[k]),v[3]);
}

static Slice *math_sample(int k)
{
    check(*math_issue[k]);
    return sample(math_name[k],0,"mathfn",math_issue[k],math_action[k]);
}

static void math_calls(void)
{
    int k=math_index(0),d=driver(v[2]);
    check(!math_seen[k][d][math_form]++);
    char r=outcome(3,math_form!=2);
    Slice *p=math_sample(k);
    if(math_form==0) math_runtime[k][d]=r;
    if(math_form==1) check(math_runtime[k][d]==r);
    if(math_form==3) check(math_init[k]);
    observe(p,d,math_form<2?3:math_form==2?0:2,r);
}

static void math_queries(void)
{
    int k=math_index(3),d=driver(v[0]);
    check(d<4 && strlen(v[5])==1 && (*v[5]=='0' || *v[5]=='1'));
    int s=!strcmp(v[1],"gnu17")?0:!strcmp(v[1],"c17")?1:-1;
    int e=!strcmp(v[2],"hosted")?0:!strcmp(v[2],"freestanding")?1:-1;
    check(s>=0 && e>=0);
    int profile=1<<(s*2+e);
    check(!(math_expected[k][d] & profile));
    math_expected[k][d]|=profile;
    if(!s && !e) observe(math_sample(k),d,4,*v[5]);
}

static void math_verify(void)
{
    for(int k=0;k<183;k++){
        for(int d=0;d<5;d++){
            if(d<4) check(math_expected[k][d]==15);
            for(int j=0;j<4;j++)check(math_seen[k][d][j]==(j==3?math_init[k]:1));
        }
    }
}

static Slice *details(Name *p,int header)
{
    Slice *last=NULL;
    for(int i=0;i<ns;i++) {
        Slice *s=&samples[i];
        if(s->header!=header || strcmp(s->key,p->name)) continue;
        last=s;
        for(int k=0;k<5;k++) check(s->count[0][k]==s->count[1][k]);
        fprintf(detail,"%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",
            p->name,header?"api":"builtin",s->origin,s->type,s->fold,s->init,
            s->run,s->query,s->issue,s->action);
    }
    return last;
}

static void write_all(void)
{
    detail=open_file("samples.tsv","w");
    fputs("name\tkind\tevidence\ttype\tassert\tinitializer\trun\tquery\tissue_or_pr\tnext\n",detail);
    FILE *general=open_file("common.tsv","w"),*isa=open_file("x86.tsv","w"),
        *draft=open_file("c2y.tsv","w"), *header=open_file("header.tsv","w");
    const char *legend="name\tinspect\tdeclaration\tquery_0\tevidence\tissue_or_pr\tnext\n";
    fputs(legend,general);
    fputs(legend,isa);
    fputs(legend,draft);
    int matched=0, deferred=0;
    for(int i=0;i<nb;i++) {
        Name *p=&builtin[i];
        int experimental=!strcmp(p->scope,"Clang-C2y-only");
        FILE *out=experimental?draft:!strcmp(p->table,"x86")?isa:general;
        Slice *s=details(p,0);
        const char *action=experimental?"track-experimental":
            !strncmp(p->scope,"check",5) || !strcmp(p->scope,"mention-only")?"check-scope":
            !strcmp(p->scope,"C-keyword")?"keyword-control":
            !strcmp(p->scope,"atomic")?"audit-atomic-family":
            !strcmp(p->scope,"library")?"check-hosted-pair":
            !strcmp(p->scope,"x86")?"check-isa-and-call":
            p->query[2]=='1' || p->query[3]=='1'?"verify-advertised-call":"check-typed-call";
        fprintf(out,"%s\t%s\t%s:%d\t%s\t%s\t%s\t%s\n",p->name,p->scope,p->table,p->row,p->query,
            s?s->origin:"-",s?s->issue:!strcmp(p->scope,"atomic")?"5565":"6739",s?s->action:action);
        matched+=s!=NULL;
        deferred+=experimental;
    }
    fputs("api\tmacro_0\tclang_fn_line\tdeclaration\tevidence\tissue_or_pr\tnext\n",header);
    int ah=0,decl=0;
    for(int i=0;i<na;i++) {
        Name *p=&api[i];
        Slice *s=details(p,1);
        int known=p->row!=0;
        check((known && !strchr(p->decl,'-')) || (!known && !strcmp(p->decl,"---")));
        const char *action=p->decl[1]=='R'?(p->group?"implement-scalar-type":"inspect-header-guard"):p->decl[0]=='R'?"check-direct-only":
            known?"exercise-call":p->macro=='1'?"test-macro-expansion":"inspect-header-guard";
        fprintf(header,"%s\t%c%c\t%d\t%s\t%s\t%s\t%s\n",p->name,
            p->gcc_macro,p->macro,p->row,p->decl,s?s->origin:"-",s?s->issue:p->decl[1]=='R' && p->group==1?"6814":p->decl[1]=='R' && p->group==2?"6872":"6739",s?s->action:action);
        ah+=s!=NULL;
        decl+=known;
    }
    check(na==7897 && nb==8491 && sig_rows==nb && deferred==16 && decl==5399);
    close_file(detail);
    close_file(header);
    close_file(isa);
    close_file(general);
    close_file(draft);
    printf("%d builtin candidates (%d experimental), %d with selected tests\n",nb,deferred,matched);
    printf("%d API names, %d signature attempts, %d with selected tests\n",na,decl,ah);
    printf("%d per-name sample summaries\n",ns);
}

#define INPUT(where,cols,fn,want) check(table(where,cols,fn)==(want))
#define GATES OLD "/gates/"
#define MATRIX "../"
int main(void)
{
    INPUT(MATRIX "index/names.tsv",16,names,8491);
    INPUT(MATRIX "index/common.tsv",11,symbols,4085);
    INPUT(MATRIX "index/x86.tsv",11,symbols,4406);
    INPUT(MATRIX "header-types/macros/macros.tsv",21,macros,7897);
    INPUT(MATRIX "header-types/declarations/cc.tsv",8,types,5399);
    INPUT(MATRIX "header-types/declarations/opt.tsv",8,types,5399);
    INPUT(MATRIX "header-types/declarations/clang.tsv",8,types,5399);
    INPUT(MATRIX "observations/bits/results.tsv",8,bits,315);
    INPUT(GATES "6753/results.tsv",8,candidate,96);
    INPUT(GATES "6757/review-489b8a128/results.tsv",8,candidate,90);
    INPUT(GATES "6742/review-164e4e38a/results.tsv",8,candidate,180);
    INPUT(GATES "6756/results.tsv",7,rotate,16);
    INPUT(GATES "6756/changes.tsv",5,changed,16);
    INPUT(GATES "6753/changes.tsv",5,changed,16);
    INPUT(GATES "6757/review-489b8a128/changes.tsv",5,changed,12);
    INPUT(GATES "6742/review-164e4e38a/changes.tsv",5,changed,24);
    INPUT(OLD "/headers/shifts/matrix.tsv",23,shifts,16);
    INPUT(MATRIX "observations/operations.tsv",7,operations,160);
    INPUT(MATRIX "arithmetic/operations.tsv",7,operations,320);
    INPUT(MATRIX "mathfn/cases.tsv",7,math_names,183);
    INPUT(MATRIX "mathfn/plan.tsv",4,math_plan,183);
    math_form=0;
    INPUT(MATRIX "mathfn/runtime-gnu17.tsv",9,math_calls,915);
    math_form=1;
    INPUT(MATRIX "mathfn/runtime-c17.tsv",9,math_calls,915);
    math_form=2;
    INPUT(MATRIX "mathfn/type-gnu17.tsv",9,math_calls,915);
    math_form=3;
    INPUT(MATRIX "mathfn/initializer-gnu17.tsv",9,math_calls,855);
    INPUT(MATRIX "mathfn/queries.tsv",7,math_queries,2928);
    math_verify();
    write_all();
    return 0;
}
