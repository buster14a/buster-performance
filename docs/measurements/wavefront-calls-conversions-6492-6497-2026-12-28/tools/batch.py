import os,sys,random,subprocess,glob,shutil
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
W=S+'/pbatch'; shutil.rmtree(W,ignore_errors=True); os.makedirs(W); os.chdir(W); r=random.Random(seed)
H={'begin.h':'#pragma GCC diagnostic push\n#pragma GCC diagnostic ignored "-Wint-conversion"\n','end.h':'#pragma GCC diagnostic pop\n','push.h':'#pragma GCC diagnostic push\nint pushed(void);\n','ign.h':'#ifndef I\n#define I\n#pragma GCC diagnostic ignored "-Wint-conversion"\nint ign(void);\n#endif\n',
 'inner.h':'#include "begin.h"\nstatic inline int* hi(long i) { return i; }\n#include "end.h"\n','bal.h':'#ifndef B\n#define B\n#pragma GCC diagnostic push\n#pragma GCC diagnostic ignored "-Wpedantic"\nextern int bal;\nstruct Bal { int a; char b; };\n#pragma GCC diagnostic pop\n#endif\n','once.h':'#pragma once\n#pragma GCC diagnostic push\n#pragma GCC diagnostic ignored "-Wincompatible-pointer-types"\nstatic inline int* on(float* p) { return p; }\n#pragma GCC diagnostic pop\ntypedef int On;\n','err.h':'#pragma GCC diagnostic error "-Weverything"\n','std.h':'#include <stddef.h>\n#include <string.h>\n#include "bal.h"\n'}
for k,v in H.items(): open(k,'w').write(v)
n=60; pre=r.sample(sorted(H),3)
for i in range(n):
    t=[]
    if r.random()<.7: t+=[f'#include "{h}"' for h in pre[:r.randint(1,3)]]
    for j in range(r.randint(1,7)):
        k=r.random()
        if k<.55: t.append(f'#include "{r.choice(sorted(H))}"')
        elif k<.8: t.append(f'int* f{j}(long i) {{ return {r.choice(["i","0","0"])}; }}')
        else: t.append(f'int* g{j}(float* p) {{ return {r.choice(["p","0","0"])}; }}')
    # a header without a guard may come twice
    s='\n'.join(t)+'\n'
    seen=set(); out=[]
    for l in t:
        if 'inner.h' in l or 'push.h' in l:
            if l in seen: continue
            seen.add(l)
        out.append(l)
    open(f'u{i}.c','w').write('\n'.join(out)+'\n')
U=[f'u{i}.c' for i in range(n)]
want=[subprocess.run([CL,'-w','-fsyntax-only',u],capture_output=True).returncode!=0 for u in U]
bad=0
import hashlib
def h(u):
    o=u[:-1]+'o'; x=hashlib.md5(open(o,'rb').read()).hexdigest() if os.path.exists(o) else None
    if x: os.remove(o)
    return x
good=[u for u,w in zip(U,want) if not w]; wrong=[u for u,w in zip(U,want) if w]
for drv in (['buster-cc'],['buster-opt','-O2']):
    c=[D+'/'+drv[0],*drv[1:],'-w','-c']; alone={}
    for u,w in zip(U,want):
        rc=subprocess.run([*c,u],capture_output=True).returncode; alone[u]=h(u)
        if (rc!=0)!=w: bad+=1; print(drv[0],u,'alone',rc,'clang',w)
    for lanes in (['--lanes','1'],['--lanes','4'],[]):
        for rep in range(3):
            o=good*1; r.shuffle(o); q=subprocess.run([*c,*lanes,*o],capture_output=True,text=True); g={u:h(u) for u in good}
            d=[u for u in good if g[u]!=alone[u]]
            if q.returncode or d: bad+=1; print(drv[0],'batch',lanes,q.returncode,d[:5],q.stderr[-200:])
        for u in wrong:
            o=r.sample(good,min(8,len(good)))+[u]; r.shuffle(o); q=subprocess.run([*c,*lanes,*o],capture_output=True,text=True); [h(x) for x in o]
            if q.returncode==0 or u+':' not in q.stderr or any(x+':' in q.stderr for x in o if x!=u): bad+=1; print(drv[0],'batch with',u,lanes,q.returncode,q.stderr[-200:])
print('seed',seed,len(wrong),'of',n,'refused by clang;',bad,'wrong')
