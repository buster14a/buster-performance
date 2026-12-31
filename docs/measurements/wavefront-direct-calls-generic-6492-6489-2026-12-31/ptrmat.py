# ptrmat.py DRV: every pair of 30 pointer types in 11 contexts, accepted or refused, against clang (qualifiers and signs aside, which only warn)
import subprocess,os,sys,glob,itertools,concurrent.futures as F
S=os.environ['S']; D=f'{S}/{sys.argv[1]}'; W=f'{S}/t/pm'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
PRE='struct S { int a; }; union U { int a; }; enum E { E0 }; typedef int V __attribute__((vector_size(16)));'
T=['void *@','char *@','short *@','int *@','long *@','_Bool *@','float *@','double *@','long double *@','__int128 *@','struct S *@','union U *@','V *@',
 'void **@','char **@','short **@','int **@','_Bool **@','float **@','struct S **@','void ***@','char ***@','int ***@',
 'int (*@)(void)','int (**@)(void)','int (***@)(void)','int *(*@)(void)','void (*@)(int)','int (*@)[3]','int (**@)[3]','int (*@)[4]','char *(*@)[3]']
d=lambda t,n: t.replace('@',n)
C={'assign':lambda a,b:f'void f({d(a,"x")}, {d(b,"y")}) {{ x = y; }}','init':lambda a,b:f'void f({d(b,"y")}) {{ {d(a,"x")} = y; (void)x; }}',
 'return':lambda a,b:f'{d(a,"f("+d(b,"y")+")")} {{ return y; }}','call':lambda a,b:f'void g({d(a,"")}); void f({d(b,"y")}) {{ g(y); }}',
 'call7':lambda a,b:f'void g(int,int,int,int,int,int,{d(a,"")}); void f({d(b,"y")}) {{ g(1,2,3,4,5,6,y); }}',
 'sixth':lambda a,b:f'void g(int,int,int,int,int,{d(a,"")},...); void f({d(b,"y")}) {{ g(1,2,3,4,5,y,1); }}',
 'pointer':lambda a,b:f'void f({d(b,"y")}, void (*g)({d(a,"")})) {{ g(y); }}','inline':lambda a,b:f'static inline __attribute__((always_inline)) void g({d(a,"x")}) {{ (void)x; }} void f({d(b,"y")}) {{ g(y); }}',
 'global':lambda a,b:f'extern {d(b.replace("*@","@",1) if "(" not in b else "int *@","y")}; {d(a,"x")} = &y;',
 'member':lambda a,b:f'struct M {{ {d(a,"m")}; }}; void f(struct M* s, {d(b,"y")}) {{ s->m = y; struct M t = {{ y }}; (void)t; }}',
 'load':lambda a,b:f'extern {d(b,"y")}; {d(a,"f(void)")} {{ {d(a,"x")} = y; return y; }}'}
def one(k):
    c,a,b=k; t=PRE+'\n'+C[c](a,b)+'\n'; u=f'{W}/{abs(hash(k))}.c'; open(u,'w').write(t)
    q=lambda z: subprocess.run(['timeout','-s','KILL','20',*z],capture_output=True,text=True)
    r=q([CL,'-std=gnu17','-w','-fsyntax-only','-Werror=incompatible-pointer-types',u]).returncode!=0
    v=[q([f'{D}/{x}',*(['-O2'] if x=='buster-opt' else []),'-w','-c',u,'-o',f'{u}.{x}.o']).returncode for x in ('buster-cc','buster-opt')]
    for x in glob.glob(u+'*'): os.remove(x)
    return (k,r,v,t)
K=list(itertools.product(C,T,T))
with F.ThreadPoolExecutor(4) as X: R=list(X.map(one,K))
bad=[x for x in R if any((y!=0)!=x[1] or y not in (0,1) for y in x[2])]
print(len(K),'units, refused by clang',sum(x[1] for x in R),'differ',len(bad))
from collections import Counter
print(Counter((x[0][0],'accepts' if x[1] else 'refuses') for x in bad))
for x in bad[:14]: print(x[1],x[2],x[3].split('\n')[1])
