# specdecl.py CC OPT N?: function specifiers and storage classes x declarators, at file scope and in a block; clang decides
import sys,subprocess,os,glob,itertools
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; CC,OPT=sys.argv[1:3]; W=S+'/t/spd'; os.makedirs(W,exist_ok=True); CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
D=['f(int x)','(f)(int x)','((f))(int x)','*f(int x)','*(f)(int x)','**(f)(int x)','*((f))(int x)','(*f(int x))(void)','(*(f)(int x))(void)','(*(f(int x)))(void)','((*f(int x))(void))','* const (f)(int x)','__attribute__((unused)) (f)(int x)','*(__attribute__((unused)) f)(int x)','(*f)(int x)','(*(f))(int x)','((*f))(int x)','*(*f)(int x)','(*f[2])(int x)','f','(f)','((f))','*f','*(f)','(*f)','(*(f))','f[2]','(f)[2]','*(f)[2]','(*f)[2]','(*(f)[2])(int x)']
P=['static inline','inline','extern inline','_Noreturn','static _Noreturn','inline _Noreturn','_Thread_local','static _Thread_local','extern _Thread_local','extern','static','register','auto','']
T=['int','T','FN','void']
rows=[]
for p,t in itertools.product(P,T):
    for a,b in itertools.product(['x','*x','(*x)','x[2]','x = 0','*x = 0, *y','h(void)','(h)(int a, int b)','(*x)(int a, int b)','*(h)(void)','x[2] = { 1, 2 }','*x = (void*)(0, 0)','h(void) __attribute__((unused))','x __attribute__((unused))','(*x)(void) = 0'],['y','*g(int)','g(int)','(g)(int)','*(g)(int)','(*g)(int)','y = 3','*y[2]']):
        rows.append(f'typedef long T; typedef int FN(int); {p} {t} {a}, {b};'); rows.append(f'typedef long T; typedef int FN(int); void b(void) {{ {p} {t} {a}, {b}; }}')
    for k in ['f(a, b) int a, b; { return 0; }','(f)(a, b) int a, b; { return 0; }','*f(a, b) int a, *b; { return 0; }','f(a) int (*a)(int, int); { return 0; } int z, w;','f(int a) { return 0; } int z, w;']: rows.append(f'typedef long T; typedef int FN(int); {p} {t} {k}')
for p,t,d in itertools.product(P,T,D):
    for e in (';',' { __builtin_unreachable(); }',' asm("r12");',', g;'):
        rows.append(f'typedef long T; typedef int FN(int); {p} {t} {d}{e}')
        if '{' not in e: rows.append(f'typedef long T; typedef int FN(int); void b(void) {{ {p} {t} {d}{e} }}')
def one(k):
    u=f'{W}/{k}.c'; open(u,'w').write(rows[k]+'\n'); r=[subprocess.run(c,capture_output=True,text=True) for c in ([CL,'-std=gnu17','-w','-fsyntax-only',u],[CC,'-w','-c',u,'-o',u+'.o'],[OPT,'-O2','-w','-c',u,'-o',u+'.p'])]
    for z in (u,u+'.o',u+'.p'):
        if os.path.exists(z): os.unlink(z)
    v=[x.returncode!=0 for x in r]; return None if v[0]==v[1]==v[2] else (v,rows[k][len('typedef long T; typedef int FN(int); '):],r[0].stderr.split('error: ')[-1].split('\n')[0][:80],(r[1].stderr or r[2].stderr).split('error: ')[-1].split('\n')[0][:80])
with ThreadPoolExecutor(4) as X: A=[a for a in X.map(one,range(len(rows))) if a]
import collections
print(len(rows),'units; false refusals',sum(not a[0][0] for a in A),'accepted wrongly',sum(a[0][0] for a in A)); c=collections.Counter((tuple(a[0]),a[2] or a[3]) for a in A)
for k,n in c.most_common(14): print(n,k,next(a[1] for a in A if (tuple(a[0]),a[2] or a[3])==k))
