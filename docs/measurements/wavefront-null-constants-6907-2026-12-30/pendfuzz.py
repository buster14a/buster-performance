# pendfuzz.py CC OPT SEED N: `p == COND` and other places of a null pointer constant, where COND is folded, behind up to seven operands in memory that wait; clang decides
import sys,os,random,subprocess,glob
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; CC,OPT=sys.argv[1:3]; seed=int(sys.argv[3]); N=int(sys.argv[4]); W=f'{S}/t/pf{seed}'; os.makedirs(W,exist_ok=True); CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
def cond(R,n):
    q=R.random(); leaf=lambda:R.choice(['0','0','1','k','(k, 0)','(int)0','m[1]','!1','a'])
    if n==0: return leaf()
    e=lambda:cond(R,n-1) if R.random()<.5 else leaf()
    return f'(0 && {e()})' if q<.25 else f'(1 && {e()})' if q<.35 else f'({e()} || {e()})' if q<.5 else f'(0 || {e()})' if q<.6 else f'(1 ? {e()} : {e()})' if q<.8 else f'(0 ? {e()} : {e()})' if q<.95 else f'({e()} && {e()} && {e()})'
def pend(R,x):
    for _ in range(R.randint(0,7)):
        w=R.random()
        if w<.35: x=R.choice([f'm[({x}) & 1]',f'o(a, {x})',f'(*fp)({x}, *m)',f'*(m + ({x}))',f'o(*m, a + *m, {x}, 2)',f'({{ {x}; }})',f'(char)({x})',f's[{x}].a'])
        o=R.choice(['*m','m[2]','s->a','g','m[a]','a','(a * k)','m[m[0]]']); x=f'{o} {R.choice(["+","*","-","&","|","^","<","=="])} ({x})' if R.random()<.7 else f'({x}) + {o}'
    return x
def fn(k):
    R=random.Random(seed*7919+k); c=cond(R,R.randint(1,3)); u=R.choice([f'(p == {c})',f'(p != {c})',f'(p == {c})',f'(({{ int* z = {c}; z != 0; }}))',f'((q = {c}) != 0)',f'(sizeof(*(a ? {c} : p)))',f'((a ? p : {c}) == q)'])
    return f'int f{k}(int a, int k, int* m, struct S* s, int* p, int* q) {{ return {pend(R,u)}; }}'
H='struct S { int a; }; int g; int o(); int (*fp)(int, int); '
def one(k):
    u=f'{W}/{k}.c'; t=fn(k); open(u,'w').write(H+t+'\n'); r=[subprocess.run(c,capture_output=True,text=True) for c in ([CL,'-std=gnu17','-w','-Werror=int-conversion','-Werror=pointer-integer-compare','-Werror=conditional-type-mismatch','-fsyntax-only',u],[CC,'-c',u,'-o',u+'.o'],[OPT,'-O2','-c',u,'-o',u+'.p'])]
    for z in (u,u+'.o',u+'.p'):
        if os.path.exists(z): os.unlink(z)
    v=[x.returncode for x in r]; bad=[x!=0 for x in v]; return (v[0]==0,None if bad[0]==bad[1]==bad[2] else (v,t,r[0].stderr.split('\n')[0][-90:],(r[1].stderr or r[2].stderr).split('\n')[0][-90:]))
with ThreadPoolExecutor(4) as X: A=list(X.map(one,range(N)))
B=[a[1] for a in A if a[1]]; print(N,'functions, valid',sum(a[0] for a in A),'wrong',len(B)); [print(b) for b in B[:6]]
