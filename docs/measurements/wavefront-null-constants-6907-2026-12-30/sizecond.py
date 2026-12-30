# sizecond.py CC OPT: conditions of sizes and alignments of types and objects as null pointer constants; clang decides
import sys,subprocess,os,glob,itertools
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; CC,OPT=sys.argv[1:3]; W=S+'/t/szc'; os.makedirs(W,exist_ok=True); CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
T=['T','T *','A','V','V *','PV','struct S','struct S *','union U','enum E','int','unsigned long','long double','float *','struct S **','int[3]','int[n]','int (*)[n]','const T','void *','int (*)(int)','__typeof__(n)','x','*q','a','v','s.m','(int)n','T[2]','struct { int z; }','__int128','_Bool','const struct S','volatile int *']
F=['p = %s > 8 ? 0 : 0','p = (((8)) > (%s) ? (0) : (%s) - (%s))','p = 1 ? 0 : (int)%s','p = %s && 0','p = 0 && %s','p = (n, 0) ? 0 : %s','p = 1 ? 0 : %s + n','p = !%s','p = 1 ? 0 : %s ? n : 1','p = 0 * %s || 0 ? 1 : 0','q = 1 ? 0 : %s','p = (0, %s - %s)','p = 1 ? 0 : 1 / %s']
rows=[]
for t in T:
    for k in ('sizeof','_Alignof'):
        if k=='_Alignof' and t in ('x','*q','a','v','s.m','(int)n'): continue
        for f in F:
            for pad in (0,40): rows.append('typedef int T; typedef int A[3]; struct S { int m; }; union U { char c; }; enum E { E0 }; int* p; int* q; '+f'void f(int n) {{ typedef int V[n]; typedef V* PV; int a[3]; V v; struct S s; int x; '+'x = 1; '*pad+f.replace('%s',f'{k}({t})')+'; }')
def one(i):
    u=f'{W}/{i}.c'; open(u,'w').write(rows[i]+'\n'); r=[subprocess.run(c,capture_output=True,text=True) for c in ([CL,'-std=gnu17','-w','-fsyntax-only',u],[CC,'-w','-c',u,'-o',u+'.o'],[OPT,'-O2','-w','-c',u,'-o',u+'.p'])]
    for z in (u,u+'.o',u+'.p'):
        if os.path.exists(z): os.unlink(z)
    v=[x.returncode!=0 for x in r]; return (v[0],None if v[0]==v[1]==v[2] else (v,rows[i][-90:],r[0].stderr.split('error: ')[-1][:80],(r[1].stderr or r[2].stderr).split('error: ')[-1][:80]))
with ThreadPoolExecutor(4) as X: A=list(X.map(one,range(len(rows))))
B=[a[1] for a in A if a[1]]; print(len(rows),'functions, refused',sum(a[0] for a in A),'wrong',len(B)); [print(b) for b in B[:8]]
