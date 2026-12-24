import subprocess,sys,os,random
d='/dev/shm/nm'; os.makedirs(d,exist_ok=True)
def build(n):
    A='A'*(n-1)+'x'; B='A'*(n-1)+'y'; D='d'*(n//2)+'$'+'d'*(n-n//2-2)+'1'; E=D[:-1]+'2'
    M='M'*(n-1)+'1'; N='M'*(n-1)+'2'; F='F'*(n-1)+'1'; G='F'*(n-1)+'2'
    lo='l'*(n-1)+'1'; l2='l'*(n-1)+'2'; h=n//2
    s=f'''#include "n.h"
int printf(const char*, ...);
int {A} = 1; int {B} = 2; static int {D} = 3, {E} = 4;
#define {M} 5
#define {N} 6
#define {F}(q) ((q) + 1)
#define {G}(q) ((q) + 2)
#define P_(a,b) a##b
#define P(a,b) P_(a,b)
#define Q(a,b) a##b
#define S_(x) #x
#define S(x) S_(x)
#define V(...) #__VA_ARGS__
struct s {{ int {A}; int {B}; }};
enum {{ E{A} = 7, E{B} = 8 }};
typedef char T{A}; typedef long T{B};
#ifdef {M}
int a1 = 1;
#else
int a1 = 0;
#endif
#undef {N}
#if defined {N} || !defined({M}) || {M} != 5
int a2 = 0;
#else
int a2 = 1;
#endif
#define {N} 6
int f{A}(int {A}, int {B}) {{ return {A} * 10 + {B}; }}
int f{B}(int {B}, int {A}) {{ return {A} * 10 + {B}; }}
int main(void)
{{
    struct s v = {{ .{B} = 9, .{A} = 10 }};
    printf("%d %d %d %d %d %d\\n", {A}, {B}, {D}, {E}, {M}, {N});
    printf("%d %d %d %d %d %d\\n", {F}(1), {G}(1), v.{A}, v.{B}, E{A}, E{B});
    printf("%d %d %d %d\\n", (int)sizeof(T{A}), (int)sizeof(T{B}), a1, a2);
    printf("%d %d %d\\n", f{A}(1, 2), f{B}(1, 2), h{A} + 10 * h{B});
    printf("%d %d %d %d\\n", P({A[:h]}, {A[h:]}), Q({B[:h]}, {B[h:]}), P({M[:h]},{M[h:]}), Q({D[:h]},{D[h:]}));
    printf("%s %s %s\\n", S({A}), V({A}, {B} + 1, "{A}", '{chr(92)}'', L"a{chr(92)}"b"), S({M}));
    printf("%s\\n", S(P({A[:h]}, {A[h:]}) {F}({M})));
    printf("%d %d\\n", (int)sizeof(V("{A}")), (int)sizeof(Q(u8, "{A}")));
    printf("%d\\n", (int)sizeof(Q(L, "{A}")));
    goto {lo};
{l2}: printf("two\\n"); return 0;
{lo}: printf("one\\n"); goto {l2};
}}
'''
    open(d+'/m.c','w').write(s)
    open(d+'/n.h','w').write(f'#ifndef G{M}\n#define G{M}\nstatic int h{A} = 1; static int h{B} = 2;\n#endif\n#ifndef G{N}\n#else\nerror\n#endif\n')
def run(cmd):
    r=subprocess.run(cmd,cwd=d,capture_output=True,text=True); return r
bad=0; tot=0
sizes=[int(x) for x in sys.argv[1].split(',')] 
for n in sizes:
    build(n)
    c=run(['clang','-w','m.c','-o','ref'])
    want=run(['./ref']).stdout if c.returncode==0 else 'refused '+c.stderr[:200]
    for drv in sys.argv[2:]:
        for fl in ([],['-O2']) if ('opt' in drv or 'san' in drv) else ([],):
            tot+=1
            r=run([drv,'-w',*fl,'-c','m.c','-o','o.o'])
            got=r.stderr[:160] if r.returncode else ''
            if not got:
                l=run(['clang','o.o','-o','o']); got=run(['./o']).stdout if l.returncode==0 else 'link '+l.stderr[:200]
            if got!=want:
                bad+=1
                i=next((k for k,(x,y) in enumerate(zip(got,want)) if x!=y),min(len(got),len(want)))
                print(n,os.path.basename(drv),fl,'DIFF at',i,repr(got[max(0,i-20):i+80]),'|',repr(want[max(0,i-20):i+60]))
print(tot,'compiles,',bad,'wrong')
