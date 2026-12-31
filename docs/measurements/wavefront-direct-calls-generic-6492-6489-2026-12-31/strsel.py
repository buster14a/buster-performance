# strsel.py DRV SEED N: nested `_Generic` and `__builtin_choose_expr` around strings and numbers in initializers, whose parts declare enumerators that others name. Refused or run, against clang
import random,subprocess,os,sys,glob,concurrent.futures as F
S=os.environ['S']; D=f'{S}/{sys.argv[1]}'; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/ss{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
def ce(r): # a constant condition
    return r.choice(['0','1','K','L','M','K == 0','(int)sizeof(enum { L = %d }) - 4'%r.randint(0,1),'sizeof(enum { M = 1 }) == 4','!L','K + 0'])
def num(r,d):
    o=r.random()
    if o<.4: return f'sizeof(enum {{ {r.choice("KLM")} = {r.randint(0,1)} }})'
    if o<.5: return r.choice(['K','L','M'])
    return sel(r,d-1,num) if d>0 and o<.65 else str(r.randint(1,9))
n=[0]
def st(r,d):
    if d<=0 or r.random()<.25: n[0]+=1; return '"%s"'%('abcdefghijklmnopqrstuvwxyz'[n[0]%26]*r.randint(1,3))
    o=r.random()
    if o<.12: return f'({st(r,d-1)})'
    if o<.2: return f'__extension__ {st(r,d-1)}'
    return sel(r,d,st)
def sel(r,d,f):
    a=f(r,d-1); b=(num if r.random()<.15 else f)(r,d-1)
    if r.random()<.55: 
        c=ce(r); return f'__builtin_choose_expr({c}, {a}, {b})' if r.random()<.5 else f'__builtin_choose_expr({c}, {b}, {a})'
    t=r.choice(['0','(char (*)[%s + 1])0'%r.choice(['K','L','1','0'])]); m='int' if t=='0' else 'char (*)[2]'
    x=[f'{m}: {a}',f'default: {b}']; r.random()<.5 and x.reverse()
    if r.random()<.3: x.insert(r.randint(0,2),f'float: {num(r,0)}')
    return f'_Generic({t}, {", ".join(x)})'
def one(k):
    r=random.Random(seed*1000003+k); v=lambda: (st if r.random()<.95 else num)(r,3)
    out=r.choice(['enum { K = 0, L = 1, M = 0 };','enum { K = 1, L = 0, M = 1 };','enum { K = 1, L = 1, M = 0 };']*3+['enum { M = 1 };',''])
    B=[]; P=[]
    for i in range(2):
        e=v(); c=r.choice([f'char a{i}[4] = {{ {e} }};',f'char a{i}[] = {e};',f'static char a{i}[2][4] = {{ {e}, "q" }};',f'char a{i}[] = {{ {e} }};',f'int a{i}[2] = {{ {num(r,3)}, {num(r,1)} }};'])
        B.append('{ '+c+f' for (unsigned i = 0; i < sizeof a{i}; i++) h = h * 31 + ((unsigned char*)a{i})[i]; }}')
    g=v() if r.random()<.2 else st(r,0); G=r.choice([f'char g[4] = {{ {g} }};',f'char g[] = {g};',f'char g[2][4] = {{ {g}, "z" }};'])
    t=f'int printf(const char*, ...);\n{out}\n{G}\nint main(void) {{ unsigned h = 0; {" ".join(B)} for (unsigned i = 0; i < sizeof g; i++) h = h * 31 + ((unsigned char*)g)[i]; printf("%u\\n", h); return 0; }}\n'
    u=f'{W}/{k}.c'; open(u,'w').write(t); q=lambda c: subprocess.run(['timeout','-s','KILL','20',*c],capture_output=True,text=True)
    def go(c):
        if q([*c,'-w','-c',u,'-o',u+'.o']).returncode: return 'refused'
        return 'link' if q([CL,u+'.o','-o',u+'.x']).returncode else q([u+'.x']).stdout.strip()
    R=[go([CL,'-std=gnu17']),go([D+'/buster-cc']),go([D+'/buster-opt','-O2'])]
    for x in glob.glob(u+'*'): os.remove(x)
    return (R,t)
with F.ThreadPoolExecutor(4) as X: R=list(X.map(one,range(N)))
bad=[x for x in R if len(set(x[0]))>1]
print(N,'units, refused by clang',sum(x[0][0]=='refused' for x in R),'differ',len(bad))
for x in bad[:6]: print(x[0],x[1])
