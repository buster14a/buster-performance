#!/usr/bin/env python3
# allowbatch.py NEW BASE SEED COUNT: batches of files with headers that have `#pragma GCC diagnostic` and conversions without a cast in inline
# functions, tables and macros. Each file's message and object in a batch has to be the one of the file alone and BASE's.
import sys,random,subprocess,os,re
from concurrent.futures import ThreadPoolExecutor
NEW,BASE,SEED,COUNT=sys.argv[1:5]; SEED=int(SEED); COUNT=int(COUNT); D=os.environ.get('DIR','/dev/shm/allowbatch'); os.makedirs(D,exist_ok=True)
W=['"-Wint-conversion"','"-Wincompatible-pointer-types"','"-Wincompatible-function-pointer-types"','"-Weverything"','"-Wconversion"','"-Wunused"','"-Wall"','"-Wint" "-conversion"']
def prag(r):
    k=r.randrange(12); v=r.choice(['GCC','GCC','clang'])
    if k<3: return f'#pragma {v} diagnostic push'
    if k<6: return f'#pragma {v} diagnostic pop'
    if k<9: return f'#pragma {v} diagnostic {r.choice(["ignored","ignored","warning"])} {r.choice(W)}'
    if k<10: return f'#pragma {v} diagnostic {r.choice(["error","fatal"])} {r.choice(W)}'
    if k<11: return f'_Pragma("GCC diagnostic {r.choice(["push","pop"])}")'
    return f'#pragma {r.choice(["pack(push, 1)","pack(pop)","pack(2)","pack()","weak wk","STDC FP_CONTRACT OFF"])}'
def conv(r,n):
    """a declaration NAME n that converts, or not"""
    t=r.choice(['int*','char*','long','int','FP','void*','unsigned*','const char*'])
    fits={'int*':['0','&g','(void*)8','(unsigned*)0','1 - 1'],'char*':['0','"s"','(void*)8'],'long':['5','0','1 - 1'],'int':['5','0'],'FP':['fi','0','&fi'],'void*':['0','&g','"s"','(unsigned*)0'],'unsigned*':['0','&g','(void*)8'],'const char*':['"s"','0']}
    src=r.choice(fits[t]) if r.random()<ODD else r.choice(['5','(void*)8','&g','fi','0','(unsigned*)0','"s"','x','1 - 1'])
    return r.choice([lambda:f'static inline {t} {n}(int x) {{ return {src}; }}',lambda:f'static inline {t} {n}(int x) {{ {t} y = {src}; return y; }}',lambda:f'static inline void {n}(int x) {{ {t} y; y = {src}; h(&y); }}',lambda:f'extern {t} {n}(int);',
        lambda:f'static {t} {n}(int x) {{ {t} y = {src}; return y; }}',lambda:f'typedef struct {n}_s {{ char c; {t} m; }} {n}_t; static inline int {n}(int x) {{ {n}_t y = {{ 1, {src} }}; h(&y); return sizeof(y); }}',
        lambda:f'static {t} {n}_v = {src if src!="x" else "0"}; static inline {t} {n}(int x) {{ return {n}_v; }}',lambda:f'#define {n}(a) (*({t}*)&g2)',lambda:f'static inline __attribute__((always_inline)) {t} {n}(int x) {{ return {src}; }}',
        lambda:f'extern int {n}_f({t}); static inline int {n}(int x) {{ int (*q)({t}) = {n}_f; return q({src}); }}'])()
PRE='typedef int (*FP)(int); extern int g, fi(int); extern long g2; extern void h();\n'
def header(r,hn,others):
    L=[f'#ifndef H{hn}\n#define H{hn}'] if r.random()<.8 else ['#pragma once'] if r.random()<.5 else []
    names=[]
    if r.random()<.4 and others: L.append(f'#include "h{r.choice(others)}.h"')
    for q in range(r.randrange(2,9)):
        if r.random()<.3: L.append(prag(r))
        n=f'n{hn}_{q}'; names.append(n); L.append(conv(r,n))
        if r.random()<.05: L.append(f'#ifdef SW{r.randrange(3)}\n{prag(r)}\n#endif')
    if r.random()<.35: L.insert(1 if L and L[0][0]=='#' else 0,'#pragma GCC diagnostic push\n#pragma GCC diagnostic ignored "-Weverything"'); L.append('#pragma GCC diagnostic pop')
    if L and L[0].startswith('#ifndef'): L.append('#endif')
    return '\n'.join(L)+'\n',names
def run(c,cwd): p=subprocess.run(c,cwd=cwd,capture_output=True,timeout=120); return p.returncode,p.stdout.decode(errors='replace')+p.stderr.decode(errors='replace')
def rd(p): return open(p,'rb').read() if os.path.exists(p) else None
def one(no):
    global ODD
    r=random.Random(SEED*1000003+no); ODD=.9; d=f'{D}/{SEED}.{no}'; subprocess.run(['rm','-rf',d]); os.makedirs(d); bad=[]
    NH=r.randrange(2,6); names={}
    for q in range(NH):
        t,names[q]=header(r,q,list(range(q))); open(f'{d}/h{q}.h','w').write(t)
    NF=r.randrange(2,9); files=[]
    for f in range(NF):
        L=[]
        if r.random()<.3: L.append(f'#define SW{r.randrange(3)}')
        L.append(PRE.strip())
        use=[]
        for q in r.sample(range(NH),r.randrange(1,NH+1)):
            if r.random()<.25: L.append(prag(r))
            L.append(f'#include "h{q}.h"'); use+=names[q]
            if r.random()<.2: L.append(prag(r))
        for q in range(r.randrange(1,5)):
            if r.random()<.2: L.append(prag(r))
            L.append(f'void u{f}_{q}(int x) {{ '+' '.join(r.choice([f'h({n}(x));',f'(void){n}(x);',f'void* p{n} = &p{n}; h(p{n}); (void){n}(2);']) for n in r.sample(use,min(len(use),r.randrange(1,4))))+' }')
            if r.random()<.3: L.append(conv(r,f'o{f}_{q}'))
        files.append(f'f{f}.c'); open(f'{d}/f{f}.c','w').write('\n'.join(L)+'\n')
    opt=r.choice([[],[],[],[],['-Wno-int-conversion'],['-Wno-incompatible-pointer-types'],['-Wno-everything'],['-w']])
    alone={}
    for f in files:
        for tag,cc in (('n',NEW),('b',BASE)):
            o=f'{d}/{f}.{tag}.o'; c,t=run([cc]+opt+['-c',f,'-o',o],d); alone[f,tag]=(c,t,rd(o))
        if alone[f,'n']!=alone[f,'b']: bad.append(f'{f} alone: {alone[f,"n"][:2]} / {alone[f,"b"][:2]}')
    good=[f for f in files if alone[f,'b'][0]==0]; orders=[files,files[::-1],good*2 if len(good)>1 else files]
    for k,o in enumerate(orders):
        o=list(dict.fromkeys(o)) if k<2 else o
        if k==2: o=good; 
        if len(o)<2: continue
        r.shuffle(o) if k==2 else None
        res={}
        for tag,cc in (('n',NEW),('b',BASE)):
            w=f'{d}/{tag}{k}'; os.makedirs(w); c,t=run([cc]+opt+['-c']+[f'../{f}' for f in o],w); res[tag]=(c,t.replace('../',''),{f:rd(f'{w}/{f[:-2]}.o') for f in o})
        if res['n'][:2]!=res['b'][:2]: bad.append(f'batch {k} says {res["n"][:2]} / {res["b"][:2]}')
        for f in o:
            if res['n'][2][f]!=res['b'][2][f]: bad.append(f'batch {k}: {f} differs from BASE in the batch')
            if res['n'][2][f] is not None and res['n'][2][f]!=alone[f,'n'][2]: bad.append(f'batch {k}: {f} differs from the file alone (BASE {"too" if res["b"][2][f]!=alone[f,"b"][2] else "not"})')
    if not bad: subprocess.run(['rm','-rf',d])
    return no,bad,len(files),len(good)
tot=nf=ng=diff=0
with ThreadPoolExecutor(int(os.environ.get('JOBS','4'))) as ex:
    for no,bad,a,b in ex.map(one,range(COUNT)):
        tot+=1; nf+=a; ng+=b
        if bad: diff+=1; print(f'{SEED}.{no}: '+'; '.join(bad)[:1500],flush=True)
print(f'seed {SEED}: {tot} batches, {nf} files, {ng} of them valid, {diff} differ')
