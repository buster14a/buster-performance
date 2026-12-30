# callchange.py DRV: a call, and what the file or the block declares between it and the time when -O0 checks it (behind some functions or at the unit's end); clang decides
import sys,os,subprocess,glob,itertools
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; D=S+'/'+sys.argv[1]; W=S+'/t/cch'; os.makedirs(W,exist_ok=True); CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
PRE=['int f(int* p);','int f();','int f(struct T* p);','struct T; int f(struct T* p);','struct T { int m; }; int f(struct T t);','int f(int a[]);','int f(int (*a)[]);','int f(int (*a)[3]);','int f(int, ...);','int f(enum E { E0 } e);','int f(void (*h)(int));','int f(_Bool b);','typedef int* P; int f(P p);','int f(const int* p);','int f(int** p);','static int f(int* p);','int f(void* p);','int f(void (*h)());']
BLK=['','int f(char* p); ','struct T; ','struct T { char c; }; struct T bt; ','typedef double P; ','int (*f)(double) = 0; (void)f; ','extern int f(); ','enum { E0 = 0 }; ']
CALL=['f(ip)','f(0)','f(dp)','f(tp)','f(*tp)','f(&f)','f(g)','f(&arr3)','f(&arr4)','f(arr3)','f(d)','f("s")','f(f(ip))','f(({ f(ip); }))','f(1 ? ip : 0)','f((ip, 0))','f(cip)','f(&ip)','f(sizeof f(ip))','f(_Generic(ip, int*: ip, default: 0))']
AFT=['','int f(int* p);','struct T { int m; };','int f(int (*a)[3]);','struct T { int m; }; struct T gt; int k(void) { return f(ip); }','int f(double);','typedef double Q;','int k(int x) { struct T { char z[9]; } u; return x; } '*1,'#pragma pack(1)\nstruct U { int m; };']
G='extern int* ip; extern double* dp; extern double d; extern struct T* tp; void g(int); extern int arr3[3]; extern int arr4[4]; extern const int* cip; '
rows=[(p,b,c,a) for p,b,c,a in itertools.product(PRE,BLK,CALL,AFT) if (hash((p,b,c,a))%2==0 or 1)]
def src(t,i): p,b,c,a=t; return f'{p}\n{G if "struct T" in p else "struct T; "+G}\nint u{i}(void) {{ {b}return {c}; }}\n{a}\n'
def one(i):
    u=f'{W}/{i}.c'; open(u,'w').write(src(rows[i],i)); r=[subprocess.run(c+['-w','-c',u,'-o',u+'.o'],capture_output=True,text=True) for c in ([CL,'-std=gnu17'],[D+'/buster-cc'],[D+'/buster-opt','-O2'])]
    v=[x.returncode for x in r]; os.unlink(u)
    if os.path.exists(u+'.o'): os.unlink(u+'.o')
    return (v[0]!=0,None if (v[0]!=0)==(v[1]!=0)==(v[2]!=0) else (v,rows[i],r[0].stderr.split('error: ')[-1][:90],(r[1].stderr or r[2].stderr).split('error: ')[-1][:90]))
import random
R=list(range(len(rows))); random.Random(7).shuffle(R); R=R[:int(sys.argv[2])] if len(sys.argv)>2 else R
with ThreadPoolExecutor(4) as X: A=list(X.map(one,R))
B=[a[1] for a in A if a[1]]; print(len(R),'of',len(rows),'units, refused by clang',sum(a[0] for a in A),'differ',len(B)); [print(b) for b in B[:14]]
