# latebatch.py DRV SEED N: batches of units with common headers that have inline functions, names behind them and guards; each object is that of the unit alone, and each refusal, too
import sys,os,random,subprocess
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3])
def one(k):
    R=random.Random(seed*1000003+k); W=f'{S}/t/lb{seed}/{k}'; os.makedirs(W,exist_ok=True)
    H=[]
    for h in range(R.randint(1,3)):
        L=[f'#ifndef H{h}',f'#define H{h}']; late=R.random()<.15
        for i in range(R.randint(2,40)):
            x=f'h{h}_{i}'; q=R.random(); p=R.choice([f'h{h}_{j}' for j in range(i)] or ['0'])
            L.append(f'enum {{ E{x} = {i} }};' if q<.2 else f'typedef int T{x};' if q<.35 else f'extern int v{x};' if q<.45 else f'int f{x}(int);' if q<.6 else f'struct S{x} {{ int a; }};' if q<.7 else f'static inline {"__attribute__((always_inline)) " if R.random()<.5 else ""}int g{x}(int p) {{ int E{x}_l = p; return E{x}_l + {"Elate"+str(h) if late and R.random()<.3 else "1"}; }}')
        L.append(f'enum {{ Elate{h} = 5 }};'); L.append('#endif'); open(f'{W}/h{h}.h','w').write('\n'.join(L)+'\n'); H.append(L)
    U=[]
    for u in range(R.randint(2,6)):
        T=[f'#include "h{h}.h"' for h in range(len(H)) if R.random()<.8]
        inc=[int(t[11]) for t in T]; g=[l.split('int g')[1].split('(')[0] for h in inc for l in H[h] if 'int g' in l]
        for i in range(R.randint(1,6)): T.append(f'{R.choice(["int","static int","static inline int"])} u{u}_{i}(int p) {{ return p{"".join(" + g"+x+"(p)" for x in R.sample(g,min(len(g),2)))}; }}'); T.append(f'enum {{ U{u}_{i} = {i} }};')
        if R.random()<.1: T.append(f'int w{u}(int p) {{ return Z{u}; }} enum {{ Z{u} }};')
        T.append(f'int all{u}(int q) {{ return q'+''.join(f' + u{u}_{i}(q)' for i in range(sum('u%d_'%u in t for t in T)))+''.join(' + g'+x+'(q)' for x in g)+'; }'); open(f'{W}/u{u}.c','w').write('\n'.join(T)+'\n'); U.append(f'u{u}.c')
    alone={}
    for u in U:
        r=subprocess.run([D+'/buster-cc','-w','-c',u,'-o','x.o'],cwd=W,capture_output=True); alone[u]=open(W+'/x.o','rb').read() if r.returncode==0 else None
        c=subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',u],cwd=W,capture_output=True).returncode
        if (c==0)!=(r.returncode==0): return ('CLANG',k,u,c,r.stderr[:100])
    good=[u for u in U if alone[u] is not None]
    for u in good:
        if os.path.exists(f'{W}/{u[:-1]}o'): os.unlink(f'{W}/{u[:-1]}o')
    if good:
        r=subprocess.run([D+'/buster-cc','-w','--lanes','1','-c',*good],cwd=W,capture_output=True)
        if r.returncode: return ('BATCH',k,r.stderr[:150])
        for u in good:
            if open(f'{W}/{u[:-1]}o','rb').read()!=alone[u]: return ('DIFFERS',k,u)
    for b in [u for u in U if alone[u] is None][:2]:
        r=subprocess.run([D+'/buster-cc','-w','--lanes','1','-c',*good,b],cwd=W,capture_output=True)
        if r.returncode==0: return ('ACCEPTED IN A BATCH',k,b)
    return None
with ThreadPoolExecutor(4) as X: A=[a for a in X.map(one,range(N)) if a]
print(N,'batches; wrong',len(A)); [print(a) for a in A[:8]]
