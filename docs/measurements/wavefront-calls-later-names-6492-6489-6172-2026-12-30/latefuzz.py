# latefuzz.py DRV BASE SEED N: units whose functions use names that the file declares in front of them or behind them; clang decides, and a valid unit has BASE's object
import sys,os,random,subprocess,glob
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; D=S+'/'+sys.argv[1]; BA=S+'/'+sys.argv[2]; seed=int(sys.argv[3]); N=int(sys.argv[4]); W=f'{S}/t/lf{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
for x in (1,2,3): open(f'{W}/e{x}.c','w').write('\n')
def unit(k):
    R=random.Random(seed*1000003+k); n=R.choice([4,8,12,30,80]); ents=[]; pad=R.random()<.05
    for i in range(n):
        ents.append((R.choice(['enum','typedef','proto','fn','fn','fn','static','static','inline','inline','ai','var','extern','struct','tag','etag','knr','protostatic']),i))
    late=R.random()<.5; slot=R.randrange(n); out=[]; decl=[]; allnames=[]
    def name(e): return f'{e[0][0:2]}{e[1]}'
    def use(e):
        x=name(e); t=e[0]
        return {'enum':f'E{x}','typedef':f'(int)sizeof(T{x})','proto':f'{x}(1)','fn':f'{x}(1)','static':f'{x}(1)','inline':f'{x}(1)','ai':f'{x}(1)','var':x,'extern':x,'struct':f'(int)sizeof(struct S{x})','tag':f'(int)sizeof(struct S{x}*)','etag':f'(int)L{x}','knr':f'{x}(1)','protostatic':f'{x}(1)'}[t]
    def body(i):
        early=[e for e in ents[:i]]; later=[e for e in ents[i+1:]]; u=[]
        for _ in range(R.randint(0,3)):
            if early: u.append(use(R.choice(early)))
        loc=''
        if later and R.random()<.25:   # a local, a parameter's, a member's or a label's name that the file declares later: valid
            x=R.choice(later); m={'enum':f'E{name(x)}','typedef':f'T{name(x)}','etag':f'L{name(x)}'}.get(x[0],name(x)); q=R.random()
            loc=f' int {m} = p; p += {m};' if q<.4 else f' struct {{ int {m}; }} s = {{ p }}; p += s.{m};' if q<.6 else f' goto {m}; {m}: p++;' if q<.8 else f' {{ enum {{ {m} = 3 }}; p += {m}; }}' if q<.9 else (f' extern int {name(x)}(int); p += {name(x)}(2);' if x[0] in ('proto','fn','knr') else '')
        if late and i>=slot and later and not body.done: body.done=True; u.append(use(R.choice(later)))
        return '{'+loc+' return '+' + '.join(['p']+u)+'; }'
    body.done=False
    for i,e in enumerate(ents):
        x=name(e); t=e[0]
        out.append({'enum':lambda: f'enum {{ E{x} = {i} }};','typedef':lambda: f'typedef {R.choice(["int","long","char*"])} T{x};','proto':lambda: f'int {x}(int);'+(f' int {x}(int p) {body(i)}' if R.random()<.3 else ''),
          'fn':lambda: f'int {x}(int p) {body(i)}','static':lambda: f'static int {x}(int p) {body(i)}','inline':lambda: f'static inline int {x}(int p) {body(i)}','ai':lambda: f'static inline __attribute__((always_inline)) int {x}(int p) {body(i)}',
          'var':lambda: f'int {x};','extern':lambda: f'extern int {x};','struct':lambda: f'struct S{x} {{ int a; }};','tag':lambda: f'struct S{x};','etag':lambda: f'enum N{x} {{ L{x} }};','knr':lambda: f'int {x}(p) int p; {body(i)}','protostatic':lambda: f'static int {x}(int);'}[t]())
        if t=='protostatic': out.append(f'static int {x}(int p) {{ return p; }}')
    if pad: out.append(' '.join(f'enum {{ X{k}_{q} }};' for q in range(900)))
    # every function is used, so that none is only held back
    fn=[name(e)+'(q)' for e in ents if e[0] in ('fn','static','inline','ai','knr','protostatic')]; out.append('int all(int q) { return '+' + '.join(['q']+fn)+'; }')
    u=f'{W}/u{k}.c'; txt=(' ' if R.random()<.5 else '\n').join(out)+'\n'
    if R.random()<.4:   # a unity unit, which holds plain static functions back as well
        cut=R.randrange(len(out)); txt='#include "e1.c"\n#include "e2.c"\n'+'\n'.join(out[:cut])+'\n#include "e3.c"\n'+'\n'.join(out[cut:])+'\n'
    open(u,'w').write(txt)
    c=subprocess.run([CL,'-std=gnu17','-w','-fsyntax-only',u],capture_output=True,text=True); r=subprocess.run([D+'/buster-cc','-w','-c',u,'-o',u+'.o'],capture_output=True,text=True)
    res=None
    if (c.returncode!=0)!=(r.returncode!=0): res=('REFUSES' if c.returncode==0 else 'ACCEPTS',k,(r.stderr or c.stderr).split('\n')[0][-130:])
    elif c.returncode==0:
        b=subprocess.run([BA+'/buster-cc','-w','-c',u,'-o',u+'.b'],capture_output=True)
        if b.returncode==0 and open(u+'.o','rb').read()!=open(u+'.b','rb').read(): res=('OBJECT',k,'')
    for z in ('.o','.b'):
        if os.path.exists(u+z): os.unlink(u+z)
    if res is None: os.unlink(u)
    return c.returncode==0,res
with ThreadPoolExecutor(4) as X: A=list(X.map(unit,range(N)))
import collections
print(N,'units, valid',sum(a[0] for a in A),collections.Counter(a[1][0] for a in A if a[1]))
for a in [a[1] for a in A if a[1]][:int(sys.argv[5]) if len(sys.argv)>5 else 6]: print(a)
