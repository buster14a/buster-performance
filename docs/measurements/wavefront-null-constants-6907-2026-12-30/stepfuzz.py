# stepfuzz.py DRV SEED N: null pointers from doubtful zeros in the parts of loops, in their bodies, behind them and in statement expressions. Accepted or refused, against clang.
import random,subprocess,os,sys,glob,concurrent.futures as F
S=os.environ['S']; D=f'{S}/{sys.argv[1]}'; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/sf{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
Z=['0','(0)','0','(i, 0)','((i, 0))','(0, 0)','(i && 0)','(0 && 1)','({ i; 0; })','(i ? 0 : 0)','(1 ? 0 : 1)','E0','(E0, E0)','sizeof(int) - 4','(n->next = 0, 0)','(0, n->next = 0)','(0, p)','(void*)(i, 0)','(void*)0']
def z(r): return r.choice(Z) if r.random()<.1 else r.choice(['0','(0)'])
def ex(r,d):
    o=r.random()
    if o<.3: return f'{r.choice(["p","n->next","first"])} = {z(r)}'
    if o<.42: return f'i += {r.choice(["1","(i, 0)","(0, 1)","(i && 0)"])}'
    if o<.5: return f'(first = last = n), (n->next = {z(r)})'
    if o<.6 and d: return f'{ex(r,d-1)}, {ex(r,d-1)}'
    if o<.7 and d: return f'({{ {st(r,d-1)} {r.choice(["0","i","p = "+z(r)])}; }})'
    if o<.8: return f'first == 0 ? (first = n, (n->next = {z(r)})) : (last = n, (n->next = {z(r)}))'
    if o<.9: return f'g(1), {r.choice(["0","(0)","i"])}'
    return f'i = (p == {r.choice(["0","(0)"])})'
def st(r,d):
    o=r.random()
    if o<.45 and d: return f'for ({r.choice(["int k = (g(1), 0)","i = 0","int* q = "+z(r)+", k = 0" if 0 else "int k = 0",ex(r,0)])}; !i; {ex(r,d-1)}) {{ {st(r,d-1)} }} {st(r,0)}'
    if o<.55 and d: return f'if ({ex(r,d-1)}) {st(r,d-1)} else {st(r,0)}'
    if o<.62: return f'{{ int* q = {z(r)}; p = q; }}'
    if o<.68 and d: return f'{{ {st(r,d-1)} {st(r,d-1)} }}'
    return ex(r,d)+';'
PRE='enum { E0 }; struct N { struct N* next; }; extern struct N *first, *last; void g(int);\n'
def one(k):
    r=random.Random(seed*1000003+k); t=PRE+f'int* f(int* p, struct N* n, int i) {{ {st(r,3)} {st(r,2)} return p; }}\n'; u=f'{W}/{k}.c'; open(u,'w').write(t)
    q=lambda c: subprocess.run(['timeout','-s','KILL','20',*c],capture_output=True,text=True)
    c=q([CL,'-std=gnu17','-w','-fsyntax-only','-Werror=int-conversion','-Werror=incompatible-pointer-types',u]).returncode!=0
    v=[]
    for d in ('buster-cc','buster-opt'):
        x=q([f'{D}/{d}',*(['-O2'] if d=='buster-opt' else []),'-w','-c',u,'-o',f'{u}.{d}.o']); v.append(x.returncode)
    for x in glob.glob(u+'*'): os.remove(x)
    return (c,v,t)
with F.ThreadPoolExecutor(5) as X: R=list(X.map(one,range(N)))
bad=[x for x in R if any((y!=0)!=x[0] or y not in (0,1) for y in x[1])]
print(N,'functions, refused by clang',sum(x[0] for x in R),'differ',len(bad))
for x in bad[:12]: print(x[0],x[1],x[2].split('\n')[1])
