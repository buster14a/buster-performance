#!/usr/bin/env python3
# tables.py: every table of the record's page, from the results. Usage: tables.py RESULTS_DIR > tables.md (sections begin with "@@NAME")
import sys,re,math,collections,statistics as st,subprocess
R=sys.argv[1].rstrip('/')+'/'; med=st.median
def rd(f):
    try: return [l.split() for l in open(R+f) if l[0]!='#' and l.strip()]
    except FileNotFoundError: return []
def out(n): print('@@'+n)
P=['st','arithmetic','calls','closures','strings','tables','rad']; PN={'st':'speedtest1','rad':'`radbin`'}; pn=lambda p: PN.get(p,'`%s`'%p)
A=['o0','opt','be','bei','bec','cl2','cl3']; AN=['`-O0`','**ours**','`be`','`bei`','`bec`','clang -O2','clang -O3']
D=collections.defaultdict(list)
for f in ['st.%d.txt'%i for i in range(3)]+['lua.%d.txt'%i for i in range(3)]+['rad.%d.txt'%i for i in range(3)]:
    for x in rd(f):
        assert x[4]=='0',x; D[(x[0],x[2],x[1])].append([int(v) for v in x[5:9]])
m=lambda p,a,j: med(med(r[j] for r in v) for (q,b,o),v in D.items() if q==p and b==a)
S1=P[:-1]; gm=lambda f: math.exp(sum(math.log(f(p)) for p in S1)/len(S1))
out('RUNTIME'); print('| | '+' | '.join(AN)+' |\n| --- |'+' ---: |'*7)
for p in P: print('| %s | '%pn(p)+' | '.join('%s (%.2f)'%('{:,.1f}'.format(m(p,a,0)/1e6),m(p,a,0)/m(p,'cl2',0)) for a in A)+' |')
print('| **geomean without `radbin`** | '+' | '.join('**%.3f**'%gm(lambda p: m(p,a,0)/m(p,'cl2',0)) for a in A)+' |')
print('\nInstructions, millions:\n\n| | '+' | '.join(AN)+' |\n| --- |'+' ---: |'*7)
for p in P: print('| %s | '%pn(p)+' | '.join('{:,.0f}'.format(m(p,a,1)/1e6) for a in A)+' |')
print('\nMispredicted branches, thousands:\n\n| | '+' | '.join(AN)+' |\n| --- |'+' ---: |'*7)
for p in P: print('| %s | '%pn(p)+' | '.join('{:,.0f}'.format(m(p,a,2)/1e3) for a in A)+' |')
sp=max(((max(v)-min(v))/min(v),p,a) for p in P for a in A for v in [[med(r[0] for r in D[(p,a,o)]) for o in '012']]); print('\nThe largest spread between placements of one arm is %.1f%% (%s, `%s`).'%(100*sp[0],pn(sp[1]),sp[2]))
# failed store forwarding
F=collections.defaultdict(list)
for x in rd('r2.stlf.txt'): F[(x[0],x[1])].append([int(v) for v in x[4:8]] if x[3]=='0' else None)
if F:
    out('STLF'); f=lambda p,a,j: med(v[j] for v in F[(p,a)])
    print('| Loads that conflict with an earlier store, millions | `-O0` | **ours** | clang -O2 |\n| --- | ---: | ---: | ---: |')
    for p in P: print('| %s | %.1f | %.1f | %.1f |'%(pn(p),*(f(p,a,2)/1e6 for a in('o0','opt','cl2'))))
    print('\nThe ten-line reproducer (`src/stlf.c`, 200 M calls):\n\n| | M cycles | M instructions | M conflicting loads |\n| --- | ---: | ---: | ---: |')
    for a,n in (('wf-cc','`-O0`'),('wf-opt','ours'),('opt-main5','ours, `main` at `dbf45891b`'),('clang','clang -O2')): print('| %s | %s | %s | %.1f |'%(n,'{:,.0f}'.format(f('repro',a,0)/1e6),'{:,.0f}'.format(f('repro',a,1)/1e6),f('repro',a,2)/1e6))
# headroom
H=collections.defaultdict(list)
for x in rd('head.txt'): assert x[4]=='0',x; H[(x[0],x[2],x[1])].append(int(x[5]))
if H:
    out('HEAD'); h=lambda p,a: med(med(v) for (q,b,o),v in H.items() if q==p and b==a); B=['cl2','lto','pgo','both']
    print('| M cycles, over clang -O2 | clang -O2 | with LTO | with a profile | with both |\n| --- | ---: | ---: | ---: | ---: |')
    for p in S1: print('| %s | '%pn(p)+' | '.join('%s (%.3f)'%('{:,.1f}'.format(h(p,a)/1e6),h(p,a)/h(p,'cl2')) for a in B)+' |')
    print('| **geomean** | '+' | '.join('**%.3f**'%gm(lambda p: h(p,a)/h(p,'cl2')) for a in B)+' |')
# tiny files
T=collections.defaultdict(list)
for x in rd('tiny.txt'): T[(x[0],x[1])].append([float(v) for v in x[3:7]])
if T:
    out('TINY'); print('| | user, M cycles | kernel, M cycles | page faults | ms |\n| --- | ---: | ---: | ---: | ---: |')
    for (u,d),n in ((('one','cc'),'`-O0`, one small function'),(('one','opt'),'ours, one small function'),(('empty','cc'),'`-O0`, `int x;`'),(('empty','opt'),'ours, `int x;`')): v=T[(u,d)]; print('| %s | %.2f | %.2f | %d | %.2f |'%(n,med(x[0] for x in v)/1e6,med(x[1] for x in v)/1e6,med(x[2] for x in v),med(x[3] for x in v)))
# forge
G=collections.defaultdict(list)
for x in rd('sb.broad.txt'):
    if len(x)==4: G[(x[0],x[1])].append(float(x[3]))
if G:
    out('FORGE'); B=[('forge','Forge -O2'),('ours','**ours**'),('base','`-O0`'),('llvm','clang -O2'),('cl3','clang -O3')]; K=list(dict.fromkeys(k for k,_ in G)); print('| | '+' | '.join(n for _,n in B)+' |\n| --- |'+' ---: |'*5)
    g=lambda k,a: med(G[(k,a)])
    for k in K: print('| `%s` | '%k+' | '.join('%.2f'%g(k,a) for a,_ in B)+' |')
    J=[k for k in K if k not in('memory4','memory_sum')]; ge=lambda a,b,ks: math.exp(sum(math.log(g(k,a)/g(k,b)) for k in ks)/len(ks))
    print('| **geomean over clang -O2, without `memory4` and `memory_sum`** | '+' | '.join('**%.2f**'%ge(a,'llvm',J) for a,_ in B)+' |'); print('\nOurs over Forge, without those two: %.2f. `memory4` and `memory_sum` say little: the harness, like Forge\'s own, stores one element just before the call, and clang and Forge then load it together with its neighbour, which stalls as in buster#6086.'%ge('ours','forge',J))
# loops, both rounds
L=collections.defaultdict(lambda: collections.defaultdict(list)); GR={}
for f in ('al.0.txt','r2.al1.txt','r2.al2.txt'):
    for x in rd(f):
        if len(x)==10: L[(x[0],x[3])][x[1]].append(float(x[8])); GR[x[3]]=x[4]
lm=lambda a,k: med(med(v) for v in L[(a,k)].values()); LA=[('o0','`-O0`'),('opt','ours'),('optz','ours, znver5'),('cl3','clang -O3'),('cl3z','clang -O3, znver5')]
if L:
    out('LOOPS'); gg=lambda a,ks,r: math.exp(sum(math.log(lm(a,k)/lm(r,k)) for k in ks)/len(ks))
    print('Geomean of the time an element, over clang `-O3 -march=znver5`:\n\n| | '+' | '.join(n for _,n in LA)+' |\n| --- |'+' ---: |'*5)
    for g,t in (('core19','19 core loops'),('core_f64','3 `double` loops'),('scalar_ctrl','6 that hardly vectorize')): ks=[k for k in GR if GR[k]==g]; print('| %s | '%t+' | '.join('%.2f'%gg(a,ks,'cl3z') for a,_ in LA)+' |')
    ks=[k for k in GR if GR[k]=='core19']; print('\nOver clang `-O3` for x86-64, our 19 core loops take %.2f, and `-O0` %.2f.'%(gg('opt',ks,'cl3'),gg('o0',ks,'cl3')))
Q=collections.defaultdict(lambda: collections.defaultdict(list))
for x in rd('t2.0.txt'):
    if len(x)==9: Q[(x[0],x[3])][x[1]].append(float(x[7])/int(x[6])*1e6)
qm=lambda a,c: med(med(v) for v in Q[(a,c)].values())
if Q:
    print('\nT1 to T5, microseconds a call:\n\n| | ours, znver5 | clang -O3, znver5 | by hand | ours / by hand | clang / by hand |\n| --- | ---: | ---: | ---: | ---: | ---: |')
    for c in dict.fromkeys(k[1] for k in Q): print('| `%s` | %s | %s | %s | %.1f | %.1f |'%(c,*('{:,.3f}'.format(qm(a,c)) for a in('optz','cl3z','hand')),qm('optz',c)/qm('hand',c),qm('cl3z',c)/qm('hand',c)))
# scoreboard loops
Z=collections.defaultdict(list)
for f in ('sb.al.txt','r2.sbal1.txt','r2.sbal2.txt'):
    for x in rd(f):
        if len(x)==9: Z[(x[0].replace('.al.0','').replace('.al',''),x[2])].append(float(x[7]))
if Z:
    z=lambda a,k: med(Z[(a,k)]); best=lambda k,f: min((z('ispc%d.%s'%(w,f),k),w) for w in(16,32,64)); I=[k for k in dict.fromkeys(k for _,k in Z) if GR.get(k)=='core19' or k=='daxpy_f64']
    out('SCORE'); print('Nanoseconds an element. `restrict` gives clang the promise that an ISPC `foreach` makes. ISPC is at its best width for each loop.\n\n| | ours, znver5 | clang -O3 | with `restrict` | ISPC, fused | ISPC, not fused | MLIR |\n| --- | ---: | ---: | ---: | ---: | ---: | ---: |')
    for k in I: print('| `%s` | %.4f | %.4f | %.4f | %.4f (x%d) | %.4f (x%d) | %s |'%(k,z('optz',k),z('clang.fma',k),z('clangr.fma',k),*best(k,'fma'),*best(k,'nofma'),'%.4f'%z('mlir',k) if k in('stencil3_u8','dot_i16') else ''))
    C=[k for k in I if GR.get(k)=='core19']; q=lambda f: math.exp(sum(math.log(f(k)/z('clang.fma',k)) for k in C)/len(C))
    print('| **geomean of the 19, over clang -O3** | **%.2f** | **1.00** | **%.2f** | **%.2f** | **%.2f** | |'%(q(lambda k: z('optz',k)),q(lambda k: z('clangr.fma',k)),q(lambda k: best(k,'fma')[0]),q(lambda k: best(k,'nofma')[0])))
    print('\nAt one width for all loops ISPC takes %s.'%', '.join('%.2f at x%d'%(q(lambda k: z('ispc%d.fma'%w,k)),w) for w in(16,32,64)))
Y=collections.defaultdict(list)
for x in rd('sb.t2.txt'):
    if len(x)==8: Y[(x[0].replace('.t2.0','').replace('.t2',''),x[2])].append(float(x[6])/int(x[5])*1e6)
if Y:
    y=lambda a,c: med(Y[(a,c)]); print('\nT1 to T4, microseconds a call:\n\n| | ours, znver5 | clang -O3 | ISPC x16 | x32 | x64 | MLIR | by hand |\n| --- |'+' ---: |'*7)
    for c in dict.fromkeys(k[1] for k in Y):
        if not c.startswith('t5'): print('| `%s` | '%c+' | '.join(('{:,.3f}'.format(y(a,c)) if a!='mlir' or c in('t1_matmul_f32_480','t1_fir_f32_taps64') else '') for a in('optz','cl3z','ispc16','ispc32','ispc64','mlir','hand'))+' |')
