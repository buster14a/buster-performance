# condfuzz.py DRV SEED N: conditions of ?:, ||, &&, !, casts and constants, as values and in statements, in static functions that are expanded. --opt-verify and clang's results.
import sys,os,random,subprocess,concurrent.futures as F,glob
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/cf{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]; M=40
def leaf(r):
    return r.choice(['0','1','2','(int)1','(int)0','(char)1','(unsigned)0','(_Bool)2','(long)1','+1','-1','~0','(1 + 0)','(2 - 2)','!0','!1','(int)0.0','(int)1.0','(0, 1)','sizeof(int)','k','a','b','c','i','u','l','p','x','x','i','(int)l','(char)k','(_Bool)a','(long)c','E','({ 1; })','({ a; })','({ (int)0; })','(x = 0)','(x = i)','(x = 1)'])
def ex(r,n):
    if n==0: return leaf(r)
    q=r.random(); e=lambda: ex(r,r.randint(0,n-1))
    if q<.34: return f'({e()} ? {e()} : {e()})'
    if q<.52: return f'({e()} || {e()})'
    if q<.70: return f'({e()} && {e()})'
    if q<.78: return f'!{par(e())}'
    if q<.83: return f'({e()} != 0)'
    if q<.87: return f'({e()} == 0)'
    if q<.90: return f'({e()} ?: {e()})'
    if q<.93: return f'(int){par(e())}'
    if q<.95: return f'({e()}, {e()})'
    if q<.97: return f'({{ {e()}; }})'
    return leaf(r)
def par(e): return '('+e+')'
PRE='#include <stdio.h>\nenum { E = 1 };\nint k, a, b = 1; char c; unsigned u = 7; long l; char* p; double d;\n'
def unit(n):
    r=random.Random(seed*1000003+n); u=f'{W}/v{n}.c'; f=[]
    for j in range(M):
        # nothing that is written is read elsewhere in the expression
        e=ex(r,r.randint(1,4))
        k=r.randrange(6); q=r.choice(['static int','static inline int','static __attribute__((always_inline)) inline int','__attribute__((noinline)) static int','static long'])
        if '(x =' in e and k in (2,5): k=0
        body=[f'return !!({e});',f'if ({e}) x += 2; else x -= 3; return x;',f'int y = 0; while ({e}) {{ if (++y > 2) break; }} return x + y;',f'return ({e}) ? 5 : 6;',f'int y = ({e}) != 0; return y ? x : 9;',f'do {{ x++; if (x > 6) break; }} while ({e}); return x;'][k]
        f.append(f'{q} f{j}(int i) {{ int x = i; {body} }}\n')
    m='int main(void) { for (int t = 0; t < 8; t++) { k = t & 1; a = t & 2; b = t & 4; c = (char)(t & 1); l = t & 2; p = t & 4 ? &c : 0; d = t & 1;\n'+''.join(f'printf("%d %d\\n", (int)f{j}(0), (int)f{j}(3));\n' for j in range(M))+'} }\n'
    open(u,'w').write(PRE+''.join(f)+m); o=[]
    for d,a in ((CL,['-O0','-std=gnu17']),(D+'/buster-cc',[]),(D+'/buster-opt',['-O2','--opt-verify'])):
        x=subprocess.run([d,*a,'-w','-c',u,'-o',u+'.o'],capture_output=True,text=True)
        if x.returncode: o.append('refused '+x.stderr[:160]); continue
        subprocess.run([CL,u+'.o','-o',u+'.x','-no-pie']); 
        try: o.append(subprocess.run(['timeout','-s','KILL','2',u+'.x'],capture_output=True,text=True).stdout)
        except Exception as z: o.append('time')
    if len(set(o))==1 or o[0].startswith('refused'):
        for z in ('.o','.x',''): 
            if os.path.exists(u+z): os.unlink(u+z)
        return None
    return (n,o)
with F.ThreadPoolExecutor(5) as X: R=[x for x in X.map(unit,range(N)) if x]
print(N,'units of',M,'functions;',len(R),'differ')
for n,o in R[:12]:
    l=[q.split('\n') for q in o]; w=[(i%M,i//M,*[m[i] if i<len(m) else '?' for m in l]) for i in range(len(l[0])) if len({m[i] if i<len(m) else '?' for m in l})>1]
    print(n,w[:2] if not any(q.startswith('refused') for q in o) else [q[:200] for q in o if q.startswith('refused')])
