# zerofuzz.py DRV SEED N: random expressions of constants, `,`, `&&`, `||`, `?:`, casts and statement expressions. As values: both drivers against clang, run. As pointers: accepted or refused.
import random,subprocess,os,sys,glob,concurrent.futures as F
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/zf{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
def leaf(r,ice):
    c=['0','0','0','1','2','0u','1u','E0','E1','(0)','sizeof(char) - 1','(char)0','3 - 3','0L','(int)0.0','_Alignof(char) - 1','(unsigned char)256']
    return r.choice(c) if ice or r.random()<.7 else r.choice(['i','k','u','s.b','a[1]','c'])
def ex(r,d,ice):
    if d<=0 or r.random()<.12: return leaf(r,ice)
    o=r.random(); e=lambda: ex(r,d-1,ice)
    if o<.12 and not ice: return f'({e()}, {e()})'
    if o<.2 and not ice: return f'({{ {r.choice(["","i; ","unsigned z = 1u; ","; "])}{e()}; }})'
    if o<.36: return f'({e()} && {e()})'
    if o<.48: return f'({e()} || {e()})'
    if o<.68: return f'({e()} ? {e()} : {e()})'
    if o<.74: return f'({e()} {r.choice("+-*&|^")} (unsigned)({e()}))'
    if o<.8: return f'({e()} {r.choice(["==","!=","<",">="])} {e()})'
    if o<.86: return r.choice(['!','~','- (unsigned)','+'])+f'({e()})'
    if o<.94: return r.choice(['(int)','(char)','(unsigned)','(long)','(unsigned char)','(_Bool)'])+f'({e()})'
    if o<.97 and not ice: return r.choice(['(s.b = %s)','(k = %s)','(c = %s)'])%e()
    return '__extension__ '+f'({e()})'
PRE='#include <stdio.h>\nenum { E0, E1 }; struct S { int b : 3; int c; } s; static int k, a[4] = { 0, 1, 2, 3 }; static char c; static unsigned u = 7;\n'
def run(c): return subprocess.run(c,capture_output=True,text=True,timeout=60)
def values(n):
    r=random.Random(seed*1000003+n); u=f'{W}/v{n}.c'
    # an expression that writes has its own variables read back afterwards
    f=[]
    for j in range(60):
        e=ex(r,4,False)
        while any(w in e for w in ('k =','c =','s.b =')) and sum(e.count(w) for w in ('k','c =','s.b','c)'))>1: e=ex(r,4,False)
        f.append(f'static unsigned long f{j}(int i) {{ return (unsigned long)({e}); }}\n')
    open(u,'w').write(PRE+''.join(f)+'int main(void) { '+' '.join(f'printf("%lu %lu\\n", f{j}(0), f{j}(3));' for j in range(60))+' }\n')
    out=[]
    for d,o in ((CL,['-O0']),(D+'/buster-cc',[]),(D+'/buster-opt',['-O2'])):
        x=run([d,*o,'-std=gnu17','-w','-c',u,'-o',u+'.o']) if d==CL else run([d,*o,'-w','-c',u,'-o',u+'.o'])
        if x.returncode: out.append('refused '+x.stderr[:200]); continue
        run([CL,u+'.o','-o',u+'.x','-no-pie']); out.append(run([u+'.x']).stdout)
    return ('V',n,out) if len(set(out))>1 else None
def pointer(n):
    r=random.Random(seed*7000003+n); u=f'{W}/p{n}.c'; e=ex(r,r.choice([1,2,2,3]),r.random()<.5)
    pl=r.choice(['p = %s;','int* q = %s; (void)q;','f(%s);','return %s;','struct { int* m; } z = { %s }; (void)z;','p = i ? p : p; p = (%s);','(void)sizeof(p = %s);','static int* q = %s; (void)q;','int* w[2]; w[i] = %s;'])%e
    open(u,'w').write(PRE.split('\n',1)[1]+'extern int* p; int f(int*); '+('int*' if pl.startswith('return') else 'void')+' t(int i) { '+pl+' }\n')
    out=[min(1,run([CL,'-std=gnu17','-w','-fsyntax-only',u]).returncode)]
    for d,o in (('buster-cc',[]),('buster-opt',['-O2'])): out.append(run([f'{D}/{d}',*o,'-w','-c',u,'-o',u+'.o']).returncode)
    return ('P',pl,out) if len(set(out))>1 else None
with F.ThreadPoolExecutor(5) as X:
    R=[x for x in X.map(values,range(N))]+[x for x in X.map(pointer,range(N*30))]
B=[x for x in R if x]; print(len(R),'units,',len(B),'differ')
for x in B[:14]:
    if x[0]=='P': print(x[1][:200],x[2])
    else:
        l=[o.split('\n') for o in x[2]]; print('V',x[1],[(i,*[m[i] if i<len(m) else '?' for m in l]) for i in range(len(l[0])) if len({m[i] if i<len(m) else '?' for m in l})>1][:3], [o[:120] for o in x[2] if o.startswith('refused')][:2])
