# genfuzz.py DRV SEED N: _Generic with faults in any association, no match, duplicates, defaults, nested, as a value, a constant, an initializer and unevaluated; against clang
import sys,os,random,subprocess,glob,re
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/gf{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]; R=random.Random(seed)
PRE='enum { E0 = 5, E1 }; struct S { int a; char c; unsigned v : 3; }; union U { int i; float f; }; struct Q; typedef int T; typedef double D2; extern int gi; extern int* gp; extern struct S gs; extern union U gu; extern double gd; extern char gc; extern const int gk; int h0(void); int h1(int); void hv(void); extern struct Q* gq; extern int ga[4]; extern int gaa[2][3];\n'
CT=['int','char','double','int*','char*','struct S','struct S*','unsigned','long','float','short','int (*)[3]','int (*)(int)','int (*)(void)','void*','union U','const int*','struct Q*','T','D2','signed char','long long','signed int','int**','int (*)[4]','int (*)[]','_Bool','unsigned char','const int','long double','T*','struct S**','int (*)()']
KEY=['0','gi','gc','(char)1','gd','gp','ga','gs','&gs','gu','&gaa[1]','gaa','h1','h0','1u','1L','1.0f','(short)2','"abc"','&gi','(void*)0','&gk','gk','gq','&ga','(T)1','!gd','gs.a','&gs.a','&gp',"'a'",'1ll','(_Bool)1','+gc','&gs.c','gs.c']
OK=['1','2','gi','E0','gs.a','h0()','h1(3)','sizeof(struct S)','(gi, 2)','ga[1]','*gp','(int)gd','({ int y = 2; y; })','sizeof(enum { L%d = 3 })','(int)sizeof ga','gi ? 1 : 2','((struct S){ 1, 2 }).a','_Generic(gc, char: 1, default: 2)','_Generic(gd, int: 3, double: 4)','-gi','E1 + 1','(gs).a']
BAD=['missing','gs.nope','h0(1)','h1()','gs + 1','gd % 2','ga[gd]','*gi','sizeof(struct Q)','gq->x','(struct S)1','_Generic(gc, int: 1)','_Generic(gc, char: 1, char: 2)','_Generic(gc, char: 1, default: nope)','gs ? 1 : 2','!gs','-gp','gi()','gp + gp','~gd','gs.a.b','gi ? gs : 1','h1(gs)','sizeof(int[-1])','({ int y = nope; y; })','gi->a','(int)gs']
def assoc(bad):
    e=R.choice(BAD) if bad else R.choice(OK); return e%R.randrange(10**6) if '%d' in e else e
def gen(k):
    global_bad=R.random()<.5; n=R.randint(1,6); ts=R.sample(CT,n) if R.random()<.75 else [R.choice(CT) for _ in range(n)]
    ks=[t for t in ts]; items=[(t,) for t in ts]
    if R.random()<.65: items.insert(R.randrange(len(items)+1),('default',))
    b=R.randrange(len(items)) if global_bad else -1
    if R.random()<.05: items.append(('default',))
    L=[f'{t[0]}: {assoc(i==b)}' for i,t in enumerate(items)]
    key=R.choice(KEY); return f'_Generic({key}, {", ".join(L)})'
def fn(k):
    g=gen(k); c=R.choice([f'return (int)({g});',f'return (int)sizeof({g});',f'int x = (int)({g}); return x;',f'{g}; return 0;',f'if (gi) return (int)({g}); return 1;',f'__typeof__({g}) x; (void)x; return 0;',f'return 1 + ({g}) * 2;',f'return gi ? (int)({g}) : 2;',f'return h1({g});',f'int a[] = {{ {g}, 2 }}; return a[0];',f'(void)({g}); return 0;',f'return 0 && ({g});'])
    if R.random()<.2 and not re.search(r'L\d+ =',g): return R.choice([f'enum {{ V{k} = {g} }};',f'_Static_assert({g} || 1, "");',f'int w{k} = {g};',f'struct W{k} {{ char c[({g}) + 1]; }};',f'static int z{k}[] = {{ {g} }}; int f{k}(void) {{ return z{k}[0]; }}'])
    return f'int f{k}(void) {{ {c} }}'
def run(d,f): return subprocess.run([D+'/'+d[0],*d[1:],'-w','-c',f,'-o',f+'.o'],capture_output=True,text=True)
def batch(b):
    F=B[b]; u=f'{W}/a{b}.c'; open(u,'w').write(PRE+'\n'.join(F)+'\n')
    r=subprocess.run([CL,'-w','-std=gnu17','-fsyntax-only','-ferror-limit=0',u],capture_output=True,text=True)
    if r.returncode not in (0,1): return [('clang died',b)],0,0
    bad={}
    for m in re.finditer(r'^\S+:(\d+):\d+: (?:fatal )?error: (.*)$',r.stderr,re.M): bad.setdefault(int(m[1])-2,[]).append(m[2])
    good=[x for i,x in enumerate(F) if i not in bad]; wr=[(x,bad[i][0]) for i,x in enumerate(F) if i in bad]; out=[]
    for d in (['buster-cc'],['buster-opt','-O2']):
        g=f'{W}/g{b}.c'; open(g,'w').write(PRE+'\n'.join(good)+'\n'); r=run(d,g)
        if r.returncode:
            for x in good:
                h=f'{W}/h{b}.c'; open(h,'w').write(PRE+x+'\n'); r=run(d,h)
                if r.returncode: out.append(('REFUSES '+d[0],x,r.stderr.split('\n')[0][-110:]))
        for x,m in wr:
            h=f'{W}/h{b}.c'; open(h,'w').write(PRE+x+'\n'); r=run(d,h)
            if r.returncode==0: out.append(('ACCEPTS '+d[0],x,m[:90]))
            elif r.returncode!=1: out.append(('DIED '+d[0],x,str(r.returncode)))
    return out,len(good),len(wr)
B=[[fn(b*100+k) for k in range(100)] for b in range((N+99)//100)]
with ThreadPoolExecutor(4) as X: A=list(X.map(batch,range(len(B))))
O=[x for a in A for x in a[0]]; print('good',sum(a[1] for a in A),'bad',sum(a[2] for a in A),'wrong',len(O),{k:sum(x[0]==k for x in O) for k in {x[0] for x in O}})
for x in O[:int(sys.argv[4]) if len(sys.argv)>4 else 8]: print(*x,sep=' | ')
