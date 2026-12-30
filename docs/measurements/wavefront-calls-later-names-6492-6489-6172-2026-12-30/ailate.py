# ailate.py DRV SEED N: always_inline bodies in one unit whose names are declared in front of them, behind them or are members, locals and parameters, nested, with many late names around them; run against clang
import sys,os,random,subprocess,glob
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/alate{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
def unit(k):
    r=random.Random(seed*100003+k); o=['int printf(const char*, ...);']; seen=[]; fns=[]; n=r.choice([6,14,30]); pad=r.choice([0,3,40,300]); names=[f'n{i}' for i in range(12)]; r.shuffle(names); left=names[:]; pc=0
    o.append('struct M { int '+', '.join(names[:6])+'; };')
    bad=r.choice([0,0,.02,.08]); later=None
    for i in range(n):
        if r.random()<.2 and i+1<n and not later: later=f'f{i+1}'; o.append(f'static int {later}(int a);')
        elif later==f'f{i}': later=None
        for _ in range(r.randrange(0,pad+1)): o.append(f'static int p{pc} = {pc};' if r.random()<.6 else f'enum {{ p{pc} = {pc} }};'); pc+=1
        if left and r.random()<.7:
            x=left.pop(); v=r.randrange(1,99); q=r.randrange(4)
            o.append([f'static int {x} = {v};',f'enum {{ {x} = {v} }};',f'static int {x}[2] = {{ {v}, 3 }};',f'extern int {x}; int {x} = {v};'][q]); seen.append((x,q==2))
        def term():
            c=r.randrange(8)
            if left and r.random()<bad: return r.choice(left)
            if later and r.random()<.25: return f'{later}(a)'
            if c<3 and seen: x,a=r.choice(seen); return f'{x}[a & 1]' if a else x
            if c<5 and fns: return f'{r.choice(fns)}(a + {r.randrange(9)})'
            if c==5: return f'm.{r.choice(names[:6])}'
            if c==6 and pc: return f'p{r.randrange(pc)}'
            return 'a'
        loc=r.choice(names) if r.random()<.5 else None
        # a local with the name of an object that may be declared behind the function
        body='struct M m = { a, 1, 2, 3, 4, 5 }; int s = a; '
        b1=' '.join(f's = (s * 3 + {term()}) % 10007;' for _ in range(r.randrange(1,4)))
        b2=f'{{ int {loc} = s; s += {loc} * 2; }}' if loc else ''
        kind='static' if False else r.choice(['static inline __attribute__((always_inline))']*3+['static','static inline','__attribute__((noinline)) static'])
        o.append(f'{kind} int f{i}(int a) {{ {body}{b1} {b2} return s; }}'); fns.append(f'f{i}')
    o.append('int main(void) { '+' '.join(f'printf("%d ", {f}({r.randrange(50)}));' for f in fns)+' return 0; }')
    return '\n'.join(o)+'\n'
def one(k):
    u=f'{W}/u{k}'; open(u+'.c','w').write(unit(k)); R=[]
    for c in ([CL,'-O1','-std=gnu17','-w'],[D+'/buster-cc','-w'],[D+'/buster-opt','-O2','-w']):
        p=subprocess.run(c+['-c',u+'.c','-o',u+'.o'],capture_output=True,text=True)
        if p.returncode: R.append("E"); continue
        subprocess.run([CL,u+'.o','-o',u+'.x']); q=subprocess.run(['timeout','-s','KILL','5',u+'.x'],capture_output=True,text=True); R.append((q.returncode,q.stdout)); 
    for z in ('.o','.x'):
        if os.path.exists(u+z): os.unlink(u+z)
    ok=R[0]==R[1]==R[2]
    if ok: os.unlink(u+'.c')
    return ok,isinstance(R[0],str),k,R
with ThreadPoolExecutor(4) as X: A=list(X.map(one,range(N)))
B=[a for a in A if not a[0]]; print(N,'units, refused by clang',sum(a[1] for a in A),'wrong',len(B)); [print(b[2],str(b[3])[:300]) for b in B[:4]]
