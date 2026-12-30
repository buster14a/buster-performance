#!/usr/bin/env python3
# callstmt.py NEW BASE CLANG SEED COUNT: functions of statements that begin with a call. Valid ones have to give BASE's object, all together BASE's messages.
import sys,random,subprocess,os,re
from concurrent.futures import ThreadPoolExecutor
NEW,BASE,CLANG,SEED,COUNT=sys.argv[1:6]; SEED=int(SEED); COUNT=int(COUNT); D=os.environ.get('DIR','/dev/shm/callstmt'); os.makedirs(D,exist_ok=True); OPT=os.environ.get('OPT','').split()
HEAD='''typedef struct S { int m; int a[4]; struct S* p; int (*f)(int); volatile int v; unsigned b : 5; double d; struct { int u, w; } in; } S;
typedef int (*FP)(int); typedef FP (*FF)(int); typedef int V4 __attribute__((vector_size(16))); typedef union U { int i; float f; } U;
extern int i0(void), i1(int), i2(int, long), iv(const char*, ...), i7(int, int, int, int, int, int, int); extern void v0(void), v1(int), vv(int, ...);
extern int* p0(void); extern int* p1(int*); extern S* s0(void); extern S* s1(S*, int); extern S r0(void); extern S r1(S); extern FP f0(void); extern FF ff(int); extern double d1(double); extern float fl(float); extern long double ld(void);
extern volatile int* w0(void); extern U u0(void); extern V4 x0(V4); extern __int128 q0(void); extern double _Complex c0(void); extern char h1(char); extern unsigned char h2(unsigned char); extern _Bool b1(_Bool); extern short sh(short);
extern int (*a0(void))[4]; extern int kr(); extern void nr(void) __attribute__((noreturn)); extern int g, ar[8]; extern S gs; extern S* gp; extern volatile int vi; extern FP fp; extern double gd; extern V4 gv;
static inline __attribute__((always_inline)) int ai(int x) { return x + 1; } static inline __attribute__((always_inline)) void av(int x) { g = x; } static inline int si(int x) { return x * 2; } static inline S* sp(S* x) { x->m++; return x; }
extern int ov(int) __attribute__((overloadable)); extern double ov(double) __attribute__((overloadable)); extern void* m0(unsigned long); extern const char* t0(void);
'''
def arg(r,d=0):
    return r.choice(['1','n','g','n + 1','ar[2]','gs.m','gp->m','i0()','i1(n)','vi','n ? 1 : 2','n && g','-n','sizeof(int)','ai(n)','g++','(g = n)',"'a'",'(char)n','gp->p->m','i2(n, 3)','si(4)','*p0()','n * 3 - g','d1(gd) > 1']) if d or r.random()<.9 else f'i1({arg(r,1)})'
def call(r):
    a=lambda:arg(r)
    return r.choice([lambda:('i','i0()'),lambda:('i',f'i1({a()})'),lambda:('i',f'i2({a()}, {a()})'),lambda:('i',f'iv("%d", {a()})'),lambda:('i',f'i7({", ".join(a() for _ in range(7))})'),lambda:('v','v0()'),lambda:('v',f'v1({a()})'),lambda:('v',f'vv({a()}, {a()}, gd)'),
     lambda:('p','p0()'),lambda:('p','p1(ar)'),lambda:('s','s0()'),lambda:('s',f's1(gp, {a()})'),lambda:('r','r0()'),lambda:('r','r1(gs)'),lambda:('f','f0()'),lambda:('F',f'ff({a()})'),lambda:('d',f'd1({a()})'),lambda:('d','fl(1.5f)'),lambda:('d','ld()'),
     lambda:('w','w0()'),lambda:('u','u0()'),lambda:('x','x0(gv)'),lambda:('i','q0()'),lambda:('d','c0()'),lambda:('i',f'h1({a()})'),lambda:('i',f'h2({a()})'),lambda:('i',f'b1({a()})'),lambda:('i',f'sh({a()})'),lambda:('a','a0()'),lambda:('i',f'kr({a()}, {a()})'),
     lambda:('v','nr()'),lambda:('i',f'ai({a()})'),lambda:('v',f'av({a()})'),lambda:('i',f'si({a()})'),lambda:('s','sp(gp)'),lambda:('i',f'ov({r.choice(["n","1.5","g"])})'),lambda:('m','m0(8)'),lambda:('t','t0()'),lambda:('i',f'fp({a()})'),lambda:('i',f'i1({call(r)[1]})')])()
def rest(r,k):
    a=arg(r)
    gen=['','','','','','',f', {call(r)[1]}',f' ? {call(r)[1]} : {call(r)[1]}',f' && {call(r)[1]}',f' || (g = {a})',f' + {a}',f' == {a}',', n',' = 1','++','.m','->m','[1]',f'({a})','()',f' * {a}',' ? 1 : 2','; g++',' 3',')','->x']
    own={'p':['[1] = 2','[n]++','[1] += g',' + 1','[g]','[1], n++'],'s':['->m = 1','->p->m = n','->a[1] = g','->m++','->f(1)','->f(1), n++','->v','->b = 3','->in.u = 2','->p->p->m += 1','->m ? v0() : v0()','->d = gd','->m && i0()'],
     'r':['.m','.a[1]','.p->m = 1','.f(2)','.v','.in.w','.d'],'f':['(1)','(n), g++','(1) + 2'],'F':['(1)','(1)(2)','(n)(g)'],'w':['[0]','[0] = 1','[1]++','[0] + 1'],'u':['.i','.f'],'x':['[1]',' + gv'],'a':['[0][1] = 3','[0][n]','[1]'],'t':['[0]',' + 1'],'m':[' == 0'],'i':[' < 3 && i0()',' | 1',' - 1 ? v0() : v1(2)'],'d':[' * 2',' < 1 ? v0() : v0()'],'v':[', v0()',', g = 2','']}
    return r.choice(own.get(k,['']) if r.random()<.55 else gen)
def stmt(r,d=0):
    k,c=call(r); s=c+rest(r,k)+';'; q=r.random()
    if d>2 or q<.5: return s
    if q<.56: return f'if ({arg(r)}) {stmt(r,d+1)} else {stmt(r,d+1)}'
    if q<.60: return f'while (n--) {stmt(r,d+1)}'
    if q<.63: return f'do {stmt(r,d+1)} while (g);'
    if q<.67: return f'for (int j = 0; j < n; j++) {stmt(r,d+1)}'
    if q<.71: return f'switch (n) {{ case 1: {stmt(r,d+1)} break; case 2: {stmt(r,d+1)} default: {stmt(r,d+1)} }}'
    if q<.75: return f'g = ({{ {stmt(r,d+1)} {call(r)[1]}; }});'
    if q<.78: return f'({{ {stmt(r,d+1)} }});'
    if q<.81: return f'l{r.randrange(10**6)}: {s}'
    if q<.84: return f'{{ int n = {call(r)[1]}; {s} }}'
    if q<.87: return f'(void){s}'
    if q<.90: return f'({c}){rest(r,k)};'
    return s+' '+stmt(r,d+1)
def run(c,cwd): p=subprocess.run(c,cwd=cwd,capture_output=True,timeout=120); return p.returncode,p.stdout.decode(errors='replace')+p.stderr.decode(errors='replace')
def one(no):
    r=random.Random(SEED*1000003+no); d=f'{D}/{SEED}.{no}'; os.makedirs(d,exist_ok=True); bad=[]
    L=[f'{r.choice(["void","int","S*"])} k{q}(int n{r.choice(["",", int m",", double z",", S* y"])}) {{ '+' '.join(stmt(r) for _ in range(r.randrange(1,7)))+' }' for q in range(50)]
    first=HEAD.count('\n')+1; open(d+'/a.c','w').write(HEAD+'\n'.join(L)+'\n')
    rc,out=run([CLANG,'-std=gnu17','-w','-fsyntax-only','-ferror-limit=0','a.c'],d); wrong=set(int(m.group(1))-first for m in re.finditer(r'^a\.c:(\d+):\d+: (?:fatal )?error',out,re.M))
    if any(w<0 for w in wrong): return no,['the head is wrong: '+out[:300]],0,0
    open(d+'/v.c','w').write(HEAD+'\n'.join(l if q not in wrong else '' for q,l in enumerate(L))+'\n'); res={}
    for f in 'av':
        for tag,cc in (('n',NEW),('b',BASE)):
            o=f'{d}/{f}.{tag}.o'
            if os.path.exists(o): os.unlink(o)
            c,t=run([cc]+OPT+['-c',f+'.c','-o',o],d); res[f,tag]=(c,t,open(o,'rb').read() if os.path.exists(o) else None)
    fst=lambda t:t.split('\n')[0]
    more=res['a','n']!=res['a','b'] and res['a','n'][0]==res['a','b'][0]!=0 and fst(res['a','n'][1])==fst(res['a','b'][1]) # another number of later messages
    if res['a','n']!=res['a','b'] and not more: bad.append(f'a.c differs: {res["a","n"][0]} {res["a","n"][1][:300]!r} / {res["a","b"][0]} {res["a","b"][1][:300]!r}')
    if res['v','n']!=res['v','b']: bad.append(f'v.c differs: {res["v","n"][0]} {res["v","n"][1][:200]!r} / {res["v","b"][0]} {res["v","b"][1][:200]!r}')
    elif res['v','n'][0]!=0: bad.append(f'BOTH refuse what clang takes: {res["v","n"][1][:200]!r}')
    if not bad: subprocess.run(['rm','-rf',d])
    return no,bad,len(L)-len(wrong),more
tot=val=diff=both=later=0
with ThreadPoolExecutor(int(os.environ.get('JOBS','4'))) as ex:
    for no,bad,v,m in ex.map(one,range(COUNT)):
        tot+=1; val+=v; later+=m
        if bad: both+=all(b.startswith('BOTH') for b in bad); diff+=any(not b.startswith('BOTH') for b in bad); print(f'{SEED}.{no}: '+'; '.join(bad),flush=True)
print(f'seed {SEED}: {tot} files, {val} valid functions, {diff} differ, {both} refused by both, {later} with the same first message and other later ones')
