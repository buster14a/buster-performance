# heldorder.py DRV SEED N: units of held-back functions of all kinds (static, inline, C99 inline with and without an external definition, always_inline) that name each other and are named by later ones, dead code
# and assembler text; the object has to be the same at every tile size, and the program's output clang's
import sys,os,random,subprocess,glob
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/ho{seed}'; os.makedirs(W,exist_ok=True); CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
K=['static','static inline','inline','static __attribute__((always_inline)) inline','','extern inline','__attribute__((noinline)) static']
def unit(k):
    r=random.Random(seed*100003+k); o=['int printf(const char*, ...);']; F=[]; n=r.randrange(4,14)
    ext=[]
    for i in range(n):
        if r.random()<.5: o.append(r.choice([f'static int g{i} = {i};',f'enum {{ g{i} = {i} }};',f'typedef int g{i}_t;',f'struct s{i} {{ int a; }};']))
        kind=r.choice(K); calls=' + '.join([f'{f}(a + {r.randrange(5)})' for f in r.sample(F,min(len(F),r.randrange(0,3)))]) or 'a'
        dead=f'if (0) return {r.choice(F)}(1); ' if F and r.random()<.2 else ''
        blk=f'extern int z{r.randrange(4)}; a += z{0} * 0; ' if False else ''
        o.append(f'{kind} int f{i}(int a) {{ {dead}{blk}return ({calls}) % 1009 + {i}; }}')
        if kind=='inline': ext.append(i)
        F.append(f'f{i}')
        if ext and r.random()<.6: e=ext.pop(); o.append(r.choice([f'extern inline int f{e}(int a);',f'int f{e}(int a);',f'extern int f{e}(int);']))
    for e in ext: o.append(f'extern inline int f{e}(int a);')
    if r.random()<.5: o.append('#define PAD '+'x, '*r.choice([10,60,300]))
    o.append('int main(void) { '+' '.join(f'printf("%d ", {f}({r.randrange(9)}));' for f in r.sample(F,r.randrange(1,len(F)+1)))+' return 0; }')
    return '\n'.join(o)+'\n'
def one(k):
    u=f'{W}/u{k}'; open(u+'.c','w').write(unit(k)); bad=''
    ob=[]
    for t in ([],['--tile-target','33'],['--tile-target','64'],['--tile-target','100'],['--tile-target','257']):
        p=subprocess.run([D+'/buster-cc',*t,'-w','-c',u+'.c','-o',u+'.o'],capture_output=True,text=True); ob.append(open(u+'.o','rb').read() if p.returncode==0 else p.stderr[-120:] if 'exceeds tile' not in p.stderr else None)
    ob2=[x for x in ob if x is not None]
    if any(x!=ob2[0] for x in ob2): bad='tiles'
    R=[]
    for c in ([CL,'-O1','-std=gnu17','-w'],[D+'/buster-cc','-w'],[D+'/buster-opt','-O2','-w']):
        p=subprocess.run(c+['-c',u+'.c','-o',u+'.o'],capture_output=True,text=True)
        if p.returncode: R.append('E'); continue
        subprocess.run([CL,u+'.o','-o',u+'.x'],capture_output=True); q=subprocess.run(['timeout','-s','KILL','5',u+'.x'],capture_output=True,text=True) if os.path.exists(u+'.x') else None; R.append(q and q.stdout)
        if os.path.exists(u+'.x'): os.unlink(u+'.x')
    if not R[0]==R[1]==R[2]: bad+=' value '+str(R)[:120]
    if os.path.exists(u+'.o'): os.unlink(u+'.o')
    if not bad: os.unlink(u+'.c')
    return bad
with ThreadPoolExecutor(4) as X: A=list(X.map(one,range(N)))
B=[(i,a) for i,a in enumerate(A) if a]; print(N,'units, wrong',len(B)); [print(b) for b in B[:4]]
