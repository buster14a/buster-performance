#define _GNU_SOURCE
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>

static unsigned seed = 0x004961u;
static unsigned r(unsigned n)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed % n;
}

static int run(char* exe, const char* obj, const char* err)
{
    pid_t pid = fork();
    if (pid == 0)
    {
        int fd = open(err, O_WRONLY | O_CREAT | O_TRUNC, 0600);
        if (fd < 0 || dup2(fd, 2) != 2 || dup2(fd, 1) != 1)
        {
            _exit(126);
        }
        close(fd);
        alarm(5);
        execl(exe, exe, "-c", "-w", "-std=gnu11", "probe.c", "-o", obj, (char*)0);
        _exit(127);
    }
    int result = 0;
    if (pid < 0 || waitpid(pid, &result, 0) != pid)
    {
        exit(11);
    }
    return result;
}

static bool same(const char* x, const char* y)
{
    FILE* a = fopen(x, "rb");
    FILE* b = fopen(y, "rb");
    bool eq = (a != NULL) == (b != NULL);
    if (a && b)
    {
        int c;
        do
        {
            c = getc(a);
            eq = c == getc(b);
        }
        while (eq && c != EOF);
    }
    if (a) fclose(a);
    if (b) fclose(b);
    return eq;
}

static void generate_if(FILE* f, unsigned index)
{
    char expr[1024] = { 0 };
    unsigned length = 0;
    const unsigned terms = 1u + r(5);
    bool sum = false;
    bool prod = true;
    const unsigned bad = index % 4;
    for (unsigned j = 0; j < terms; ++j)
    {
        const unsigned def = r(2);
        const unsigned neg = r(2);
        const unsigned paren = r(2);
        const unsigned sep = r(2);
        const char* name = def ? "Yy_X" : "Undefined_Z";
        if (j)
        {
            if (sep)
            {
                sum |= prod;
                prod = true;
            }
            length += (unsigned)sprintf(expr + length, "%*s%s%*s", (int)r(3), "", sep ? "||" : "&&", (int)r(3), "");
        }
        prod &= def != neg;
        length += (unsigned)sprintf(expr + length, "%sdefined%*s%s%*s%s%*s%s", neg ? "! " : "",
                                  (int)r(3), "", paren ? "(" : " ", (int)r(2), "", name, (int)r(3), "", paren ? ")" : "");
    }
    if (index % 8 == 0)
    {
        const unsigned target = (unsigned[]){ 63,64,65,66,125,126,127,128,129 }[r(9)];
        while (length < target) expr[length++] = ' ';
    }
    if (bad != 0)
    {
        static const char choices[] = "X_123!\t()\n|&#^~+/!*\v\r\f\\$?= :.,-Z@\200";
        unsigned n = 1 + r(3);
        while (n--) expr[r(length)] = choices[r(sizeof choices - 1)];
    }
    fprintf(f, "#define Yy_X 1\n");
    if (index & 16) fputs("#if 0\n#error bad\n#elif ", f);
    else fputs("#if ", f);
    fprintf(f, "%s\nint a = 1;\n#else\nint a = 0;\n#endif\nint b = __COUNTER__;\n", expr);
    if (!bad)
    {
        fprintf(f, "#if %s\n%s\n#else\n%s\n#endif\n",expr,(sum|prod)?"":"#error false",(sum|prod)?"#error true":"");
    }
}

#include "lex.inc"
#include "num.inc"
#include "guard.inc"
#include "run.inc"
static void generate_expr(FILE* f, unsigned index)
{
    static const char* const types[] = { "int", "signed char", "unsigned", "short", "_Bool", "long", "unsigned long", "unsigned short" };
    static const char* const ops[] = { "=", "+=", "+", "-", ">>", ">=", "!=", "<=", "*", "&", "|", "^", "^=", "==", "<", "*" };
    static const char* const terms[] = { "x", "y", "u.i", "v->i", "v->j", "t->j", "1", "3", "0", "t->i", "v->bad" };
    const char* op = ops[r(sizeof(ops)/sizeof(ops[0]))];
    const unsigned n = sizeof(terms)/sizeof(terms[0]) - ((index & 7) ? 1u : 0u);
    const char* a = terms[r(n)];
    const char* b = terms[r(n)];
    const char* t = types[r(8)];
    const char* t2 = types[r(8)];
    fputs("struct S { ", f);
    fprintf(f,"%s i; %s j; };\n", t,t2);
    fprintf(f,"%s fn(%s x, %s y, struct S *v, struct S *t) { struct S u={1,2};\n", t,t,t2);
    const char* format[] = { "return %s %s %s;", "if (%s %s %s) return y; return x;", "(%s %s %s); return x;", "%s %s %s; return x;", "return y + (%s %s %s);", "x = (%s %s %s); return x;", "return ((%s %s %s));", "return y ? (%s %s %s) : x;" };
    fprintf(f,format[index&7],a,op,b);
    fputs("}\n", f);
}

static void generate_stack(FILE* f, unsigned index)
{
    static const char* const left[] = { "!", "~", "+", "-", "(int)", "(unsigned short)", "((int)", "x = (", "x + (", "x & (", "x << (", "x || (", "x && (", "x ? (", "x, (", "g(y, (" };
    static const char* const right[] = { "", "", "", "", "", "", ")", ")", ")", ")", ")", ")", ")", ") : y", ")", "))" };
    unsigned items[68];
    const unsigned n = 1u + (index % 66u);
    fputs("extern int g(int,int);\nint fn(int x, int y){return (",f);
    for (unsigned i=0;i<n;++i)
    {
        unsigned a = r(index / 66 % 4 == 2 ? 6 : 16);
        if (index / 66 % 4 == 1) a = (r(16)==0 ? 13 : 7 + r(4));
        items[i] = a;
        fprintf(f,"%s ",left[a]);
    }
    const char* const ends[] = {"g(x, y)", "x>>1", "3", "x+y", "x++", "x[0]", "y%3", "(-y)"};
    fputs(ends[r(8)], f);
    for (unsigned i=n;i>0;--i) fprintf(f, " %s",right[items[i-1]]);
    fputs(");}\n", f);
}

static void generate_names(FILE* f, unsigned index)
{
    static const char* const names[] = { "a", "ab", "abc", "_d90", "x0000", "y11111", "_z22222", "_S222223", "_W0000009", "identifier12345678" };
    fputs("#define CAT_(a,b) a##b\n#define CAT(a,b) CAT_(a,b)\n", f);
    fputs("#line 991 \"translated.c\"\nenum {",f);
    for (unsigned i=0;i<10;++i) fprintf(f,"%s=%u,",names[i],i);
    fputs("extra=1};\n", f);
    unsigned ng=1+r(3);
    for (unsigned g=0;g<ng;g++)
    {
        const unsigned m=r(9);
        fprintf(f,"#define %s __LINE__\n",names[m]);
        fputs("#define scount __COUNTER__\n",f);
        fprintf(f,"int foo%u(void){return ",g);
        const unsigned total = (index%193?1+r(105):1400+r(3200));
        for (unsigned i=0;i<total;i++)
        {
            if(i%27==0)fputc('\n',f);
            if(i%57==1)fprintf(f,"/*%*s*/",(int)r(220),"");
            const unsigned v=r(17);
            if(v<10) fputs(names[v],f);
            else if(v==10) fputs("scount",f);
            else if(v==11) fputs("CAT(a,b)",f);
            else if(v==12) fputs("a\\\nbc",f);
            else if(v==13) fputs("__LINE__",f);
            else if(v==14) fputs("sizeof(\"ab\")",f);
            else fprintf(f,"%u",r(131));
            fputc('+',f);
        }
        fputs((index % 16 == 6) ? "missing; }\n" : "1; }\n", f);
        fprintf(f,"#undef %s\n#undef scount\n",names[m]);
    }
}

static void generate_grid(FILE* f, unsigned index)
{
    fputs("#define A 3\n#define B 4\n#define C ((int)5)\n#define D 6.0\n#define R e\n#define Z\n#define EQ +\n", f);
    fputs("#define F(x) + x\n#define G(y) + y\n#define H(z) F(z)\n#define L(k) k\n#define NEXT(k) + F(k)\n",f);
    fputs("#define STR_(x) #x\n#define STR(x) STR_(x)\nextern int e;\n",f);
    unsigned n = (index%13==0) ? (r(16)+1) : 33+r(207);
    const char* const values[] = { "3", "e", "0xad", "0", "A", "B", "D", "R", "__LINE__", "__COUNTER__", "C", "(A)", "H(A)", "L(D)", "Z", "'/'" };
    const char* const gap[] = { " ", " ", " ", " ", " + 1 ", " + 6 + e ", " + A ", " + R + D ", " EQ A ", " Z + 1 ", " + 3 + R + D + e + D ", " G(4) ", "\n", " /**/ ", " + Z 4 ", " + (-A) " };
    const unsigned style=(index/32)%6;
    if (style==4)fputs("char s[] = STR(",f);
    else fputs("long f(void){return ",f);
    fputs("0 ", f);
    for(unsigned j=0;j<(index&31);j++)fputs("+e ",f);
    for(unsigned j=0;j<n;j++)
    {
        const unsigned k = r(style==0?4:style==1?7:style==2?10:16);
        const char* const v = values[k];
        if((index%23)==1 && j==29)fputs("F(,) ", f);
        else if((index%23)==2 && j==17)fputs("F(F) ", f);
        else if((index%23)==3 && j==16)fputs("F((1,2)) ", f);
        else if((index%23)==4 && j==22)fputs("F() ", f);
        else fprintf(f,"F(%s)%s%s",v,k==14?"1":"",gap[r(style==0?4:16)]);
    }
    if (style==4) fputs(");\n",f);
    else fputs(" + __COUNTER__; }\n",f);
}

static void generate_span(FILE* f, unsigned index)
{
    fputs("#define A 3\n#define B 4\n#define C (7)\n#define R e\n#define Z\n#define EQ +\n", f);
    fputs("#define W(t,u) ((t)+(u))\n#define Q(a) (a)\n#define P(in) ((in)+3)\n", f);
    fputs("extern int a,b,c,e,g(int,int);\n",f);
    const char* const values[] = { "3", "e+e", "0xad-a+b", "a*b", "c + a * 4", "e+e+e+e+e", "0.5 * e", "a * 3 / b", "a||b", "!a", "sizeof a + 1", "A", "B", "a|R", "Z", "'/'", "__LINE__", "g(a,b)", "Q(a)", "(a*b)" };
    const char* const forms1[] = {"x", "(x)", "(x+x)", "1+x+x", "(x) + (x) + (x)", "a+x*2", "Q(x)", "P(x) - P(x)", "W(x,b)", "g(x,3)", "x*2+x+x*x", "x+x+x+x+x+x+x+x","x+x+x+x+x+x+x+x+x+x+x+x+x+x+x+x","x+x+x+x+x+x+x+x+x","x+x+x+x+x+x+x+x+x+x+x+x"};
    const char* const forms2[] = {"x+y", "y+x", "(x)", "(x)+(y)", "y+(x)+y", "x+y*2+x*y", "g(y,x)", "W(x,y)", "P(y)+P(x)", "W(y,y)-W(x,x)", "a*x*y+b", "x*x*y*y*x*x*y*y","x+y+x+y+x+y+x+y+x+y+x+y+x+y+x+y","x+y+x+y+x+y+x+y+x","y+y+x+x+x+x+x+y+y+y+x+y"};
    const bool two=index & 1;
    fprintf(f, two?"#define M(x,y) %s\n":"#define M(x) %s\n", two?forms2[r(15)]:forms1[r(15)]);
    fputs("double f(void){return ", f);
    fputs(two?"M(a,b)":"M(a)", f);
    const unsigned total = 1+r(32);
    for(unsigned j=0;j<total;j++)
    {
        const unsigned n = (j%3) ? 11 : 20;
        const char* x=values[r(n)];
        const char* y=values[r(n)];
        if((index%23)==1 && j==4)fputs("+M(,a,)",f);
        else if((index%23)==2 && j==8)fputs("+M(A) (1)",f);
        else if((index%23)==3 && j==7)fputs("+M()",f);
        else if((index%23)==4 && j==9)fputs("+M(a,b,c)",f);
        else if (two) fprintf(f,"+M(%s,%s)",x,y);
        else fprintf(f,"+M(%s)",x);
    }
    fputs(" + __COUNTER__; }\n", f);
}

#include "row.inc"
#include "flat.inc"
#include "emit.inc"
#include "tree.inc"
#include "decl.inc"
#include "logic.inc"
#include "join.inc"
#include "def.inc"
#include "comment.inc"
#include "literal.inc"
#include "pair.inc"
#include "pocket.inc"
#include "inread.inc"
#include "tile.inc"
#include "arc.inc"
#include "stamp.inc"
#include "ledger.inc"
#include "wake.inc"
#include "amp.inc"
#include "eddy.inc"
#include "shelf.inc"
#include "raw.inc"
#include "overflow.inc"
#include "rawbig.inc"
#include "live.inc"
#include "args.inc"
#include "hull.inc"
#include "links.inc"
#include "head.inc"
#include "truth.inc"
#include "edge.inc"
int main(int argc, char** argv)
{
    if (argc != 5) exit(3);
    const unsigned count = (unsigned)strtoul(argv[4], NULL, 10);
    unsigned good=0;
    unsigned bad=0;
    for (unsigned i=0;i<count;++i)
    {
        FILE* f=fopen("probe.c","w");
        if (!f) exit(4);
        const bool cond = strcmp(argv[3],"if")==0;
        if (cond) generate_if(f,i);
        else if (!strcmp(argv[3],"lex")) generate_lex(f,i);
        else if (!strcmp(argv[3],"num")) generate_num(f,i);
        else if (!strcmp(argv[3],"guard")) generate_guard(f,i);
        else if (!strcmp(argv[3],"run")) generate_run(f,i);
        else if (!strcmp(argv[3],"stack")) generate_stack(f,i);
        else if (!strcmp(argv[3],"names")) generate_names(f,i);
        else if (!strcmp(argv[3],"grid")) generate_grid(f,i);
        else if (!strcmp(argv[3],"span")) generate_span(f,i);
        else if (!strcmp(argv[3],"row")) generate_row(f,i);
        else if (!strcmp(argv[3],"flat")) generate_flat(f,i);
        else if (!strcmp(argv[3],"emit")) generate_emit(f,i);
        else if (!strcmp(argv[3],"tree")) generate_tree(f,i);
        else if (!strcmp(argv[3],"decl")) generate_decl(f,i);
        else if (!strcmp(argv[3],"logic")) generate_logic(f,i);
        else if (!strcmp(argv[3],"join")) generate_join(f,i);
        else if (!strcmp(argv[3],"def")) generate_def(f,i);
        else if (!strcmp(argv[3],"comment")) generate_comment(f,i);
        else if (!strcmp(argv[3],"literal")) generate_literal(f,i);
        else if (!strcmp(argv[3],"pair")) generate_pair(f,i);
        else if (!strcmp(argv[3],"pocket")) generate_pocket(f,i);
        else if (!strcmp(argv[3],"inread")) generate_inread(f,i);
        else if (!strcmp(argv[3],"tile")) generate_tile(f,i);
        else if (!strcmp(argv[3],"arc")) generate_arc(f,i);
        else if (!strcmp(argv[3],"stamp")) generate_stamp(f,i);
        else if (!strcmp(argv[3],"ledger")) generate_ledger(f,i);
        else if (!strcmp(argv[3],"wake")) generate_wake(f,i);
        else if (!strcmp(argv[3],"amp")) generate_amp(f,i);
        else if (!strcmp(argv[3],"eddy")) generate_eddy(f,i);
        else if (!strcmp(argv[3],"shelf")) generate_shelf(f,i);
        else if (!strcmp(argv[3],"raw")) generate_raw(f,i);
        else if (!strcmp(argv[3],"overflow")) generate_overflow(f,i);
        else if (!strcmp(argv[3],"rawbig")) generate_rawbig(f,i);
        else if (!strcmp(argv[3],"live")) generate_live(f,i);
        else if (!strcmp(argv[3],"args")) generate_args(f,i);
        else if (!strcmp(argv[3],"hull")) generate_hull(f,i);
        else if (!strcmp(argv[3],"links")) generate_links(f,i);
        else if (!strcmp(argv[3],"head")) generate_head(f,i);
        else if (!strcmp(argv[3],"truth")) generate_truth(f,i);
        else if (!strcmp(argv[3],"edge")) generate_edge(f,i);
        else generate_expr(f,i);
        if (fclose(f)!=0) exit(4);
        unlink("a.o"); unlink("b.o");
        const int a=run(argv[1],"a.o","a.err");
        const int b=run(argv[2],"b.o","b.err");
        if (a!=b || !WIFEXITED(a) || !WIFEXITED(b) || WEXITSTATUS(a)>1 || !same("a.err","b.err") || !same("a.o","b.o") || (cond && i%4==0 && a!=0))
        {
            fprintf(stderr,"case %u failed, status %x/%x\n",i,a,b);
            exit(1);
        }
        if(a==0) good++;
        else bad++;
    }
    printf("%s %u units, %u accepted %u diagnosed, all identical\n", argv[3],count,good,bad);
    return 0;
}
