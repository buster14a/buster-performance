#!/usr/bin/env python3
# convfuzz.py NEW BASE CLANG SEED COUNT [WORKDIR]: files of functions that each convert one value without a cast. clang says which lines are invalid.
# The valid ones have to give BASE's object, all of them together BASE's messages and exit code, and no line that clang takes is refused.
import sys,random,subprocess,os,re
from concurrent.futures import ThreadPoolExecutor
NEW,BASE,CLANG,SEED,COUNT=sys.argv[1:6]; SEED=int(SEED); COUNT=int(COUNT); D=sys.argv[6] if len(sys.argv)>6 else '/dev/shm/convfuzz'
os.makedirs(D,exist_ok=True)
HEAD='''typedef struct S { int m; char* c; struct S* next; void* v; double d; unsigned char b; int (*fn)(int); long l[3]; } S;
typedef struct T { int m; long n; } T;
typedef enum E { E0, E1, E2 } E;
typedef enum F { F0 = 5, F1 = -1 } F;
typedef int V4 __attribute__((vector_size(16)));
typedef unsigned U4 __attribute__((vector_size(16)));
typedef int (*FP)(int);
typedef void (*VP)(void);
typedef int A3[3];
typedef int (*PA)[3];
typedef FP *FPP; typedef FPP *FPPP; typedef _Bool (*BF)(); typedef BF *BFP; typedef BFP *BFPP; typedef short (*SF)(S); typedef SF *SFP; typedef PA *PPA; typedef PPA *PPPA; typedef char (*const CF)(void); typedef CF *CFP;
typedef unsigned long size_t;
'''
TYPES=['int','unsigned','char','signed char','unsigned char','short','unsigned short','long','unsigned long','_Bool','E','F','float','double','long double','__int128',
 'int*','unsigned*','char*','signed char*','unsigned char*','const char*','void*','const void*','S*','T*','const S*','int**','void**','char**','FP','VP','PA','E*','F*','long*','unsigned long*','double*','_Bool*',
 'S','T','V4','U4','double _Complex','short*','V4*','volatile int*','int* volatile','_Atomic int','int* _Atomic','struct Q*','struct R*','size_t','FPP','FPPP','BFP','BFPP','SFP','PPA','PPPA','CFP','const FPP','BF*','PA**','unsigned char (**)(int)' if False else 'BF']
name=lambda i:'t%d'%i
def head():
    s=HEAD
    for i,t in enumerate(TYPES):
        s+=f'extern {t} g{i};\nextern {t} f{i}(void);\nextern {t}* p{i};\nextern int c{i}({t} x);\nextern int (*q{i})({t} x);\nstruct M{i} {{ int a; {t} m; int b; }};\nextern struct M{i} s{i};\nextern struct M{i}* r{i};\n'
    s+='extern int ar[3]; extern char ca[8]; extern unsigned char ua[8]; extern S sa[4]; extern int fi(int); extern void fv(void); extern long fl(long);\nextern int n; extern double dd;\n'
    return s
HEADTEXT=head()
def value(r,i,depth=0):
    """an expression of type TYPES[i], or a constant or designator"""
    k=r.randrange(20)
    if k<4: return f'g{i}'
    if k<6: return f'x{i}' # a parameter or local
    if k==6: return f'f{i}()'
    if k==7: return f's{i}.m'
    if k==8: return f'r{i}->m'
    if k==9: return f'*p{i}'
    if k==10: return f'p{i}[n]'
    if k==11: return f'(n, g{i})'
    if k==12: return f'(n ? g{i} : *p{i})'
    if k==13: return f'(g{i} = *p{i})'
    if k==14: return f'(({TYPES[i]})g{i})' if TYPES[i] not in ('S','T') else f'g{i}'
    return r.choice(['0','1','((void*)0)','0L','0.0','1.5f',"'a'",'"str"','L"wide"','u"c16"','&n','&ar','ar','ar + 1','ca','ua','&ca','&ar[1]','&sa[1]','sa','fi','&fi','*fi','fv','&fv','fl','(1 - 1)','(char)0','(int)0.0','E0','F1','-1','(void*)n',
        '(int*)0','&g%d'%i,'&s%d.m'%i,'&r%d->m'%i,'p%d'%i,'p%d + 1'%i,'n','dd','(long)0','0u','(0)','(_Bool)0','sizeof(int)','""','("s")','&"str"','n == 1','!n','(void)0','fv()','"abc" + 1','(const char*)0','(E)0','nullf()' if False else '0x0','\'\\0\''])
def place(r,i):
    """the text of a function's body that converts V, @, to the type I"""
    T=TYPES[i]; loc=r.choice([f'g{i}',f'x{i}',f's{i}.m',f'r{i}->m',f'*p{i}',f'p{i}[n]',f'p{i}[2]',f'x{i}',f'x{i}',f'(x{i})'])
    return r.choice([f'{loc} = @;',f'{loc} = @;',f'{loc} = @;',f'{T} y = @; h(&y);',f'{T} y = @, z = @; h(&y); h(&z);',f'{T} y = {{ @ }}; h(&y);',f'{T} y; y = @; h(&y);',f'q{i}(@);',f'c{i}(@);',f'n = q{i}(@) + 1;',
      f'n = c{i}(@) * q{i}(@);',f'n = (({loc} = @) , 1);',f'if (({loc} = @, n)) n = 1;',f'{T} y[2] = {{ @, @ }}; h(y);',f'struct M{i} y = {{ 1, @, 2 }}; h(&y);',f'struct M{i} y = {{ .m = @ }}; h(&y);',f'h(&({T}){{ @ }});',f'h(&(struct M{i}){{ 1, @ }});',
      f'n = sizeof({loc} = @);',f'n = sizeof(q{i}(@));',f'n = sizeof(c{i}(@));',f'g{i} = {loc} = @;',f'for ({loc} = @; n; n--) {loc} = @;',f'while (n--) {{ {loc} = @; }}',f'n ? ({loc} = @, 0) : 1;',f'{T} y = @; {T} z = @; h(&y); h(&z);',
      f'({loc} = @), n++;',f'n = n + (({loc} = @), n) * 3;',f'switch (n) {{ case 1: {loc} = @; break; default: q{i}(@); }}',f'__typeof__({loc} = @) y; h(&y);',f'n = ({{ {loc} = @; 1; }});',f'static {T} y = @; h(&y);',f'static {T} y[] = {{ @, @ }}; h(y);',f'static struct M{i} y = {{ 1, @ }}; h(&y);',
      f'n = ca[ar[n] + (({loc} = @), 1)];',f'{loc} = @; {loc} = @;'])
def line(r,no):
    i=r.randrange(len(TYPES)); j=i if r.random()<.45 else r.randrange(len(TYPES)); k=r.random()
    P=TYPES[i]; params=[f'{TYPES[a]} x{a}' for a in dict.fromkeys([i,j])]; r.shuffle(params)
    reg='register ' if False else ''
    body=place(r,i); parts=body.split('@'); s=parts[0]
    for q in parts[1:]: s+=value(r,j if r.random()<.8 else i)+q
    if k<.12: return f'{P} k{no}({", ".join(params)}) {{ return {value(r,j)}; }}'
    if k<.17: return f'static inline {P} j{no}({", ".join(params)}) {{ return {value(r,j)}; }} void k{no}({", ".join(params)}) {{ (void)j{no}({", ".join("x%d"%a for a in ([i,j] if False else [int(p.split(" x")[-1]) for p in params]))}); }}'
    if k<.20: return f'static {P} o{no} = {value(r,j)}; void* k{no}(void) {{ return (void*)&o{no}; }}'
    return f'void k{no}({", ".join(params)}) {{ {s} }}'
def run(c,cwd): 
    p=subprocess.run(c,cwd=cwd,capture_output=True,timeout=120); return p.returncode,p.stdout.decode(errors='replace')+p.stderr.decode(errors='replace')
def one(no):
    r=random.Random(SEED*1000003+no); d=f'{D}/{SEED}.{no}'; os.makedirs(d,exist_ok=True); bad=[]
    opts=os.environ['OPTS'].split() if 'OPTS' in os.environ else r.choice([[],[],[],['-Wno-int-conversion'],['-Wno-incompatible-pointer-types'],['-Wno-incompatible-function-pointer-types']])
    N=60; L=[line(r,q) for q in range(N)]
    if r.random()<.15:
        for q in range(0,N,7): L[q]=r.choice(['#pragma GCC diagnostic push','#pragma GCC diagnostic pop','#pragma GCC diagnostic ignored "-Wint-conversion"','#pragma GCC diagnostic error "-Wincompatible-pointer-types"','#pragma clang diagnostic ignored "-Wincompatible-pointer-types"','#pragma GCC diagnostic warning "-Wint-conversion"'])
    base=HEADTEXT+'extern void h();\n'; first=base.count('\n')+1
    open(d+'/a.c','w').write(base+'\n'.join(L)+'\n')
    rc,out=run([CLANG,'-std=gnu17','-w','-fsyntax-only','-ferror-limit=0']+opts+['a.c'],d)
    wrong=set(int(m.group(1))-first for m in re.finditer(r'^a\.c:(\d+):\d+: (?:fatal )?error',out,re.M))
    if any(w<0 for w in wrong): return no,['the head is wrong: '+out[:300]],0,0
    V=[l if q not in wrong else '' for q,l in enumerate(L)]; open(d+'/v.c','w').write(base+'\n'.join(V)+'\n')
    res={}
    for f in 'av':
        for tag,cc in (('n',NEW),('b',BASE)):
            o=f'{d}/{f}.{tag}.o'
            if os.path.exists(o): os.unlink(o)
            c,t=run([cc]+os.environ.get('OPT','').split()+['-c',f+'.c','-o',o]+opts,d); res[f,tag]=(c,t,open(o,'rb').read() if os.path.exists(o) else None)
    if res['a','n'][:2]!=res['a','b'][:2]: bad.append(f'messages of a.c differ: {res["a","n"][0]} {res["a","n"][1][:200]!r} / {res["a","b"][0]} {res["a","b"][1][:200]!r}')
    if res['v','n']!=res['v','b']: bad.append(f'v.c differs: {res["v","n"][0]} {res["v","n"][1][:200]!r} / {res["v","b"][0]} {res["v","b"][1][:200]!r}')
    if not bad: subprocess.run(['rm','-rf',d])
    return no,bad,len(L)-len(wrong),res['v','b'][0]!=0
tot=val=ref=diff=0
with ThreadPoolExecutor(int(os.environ.get('JOBS','4'))) as ex:
    for no,bad,v,refused in ex.map(one,range(COUNT)):
        tot+=1; val+=v; ref+=refused
        if bad: diff+=1; print(f'{SEED}.{no}: '+'; '.join(bad),flush=True)
print(f'seed {SEED}: {tot} files, {val} valid lines, {ref} files whose valid lines BASE refuses, {diff} differ')
