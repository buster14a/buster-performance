#!/usr/bin/env python3
"""Tables from time.sh's outputs. usage: report.py DIRECTORY (with text-PAD.txt, index-PAD.txt, tiny.txt and pages.txt)"""
import glob,os,statistics as st,sys
D=sys.argv[1]
# tokens of X0's units (X0's text/tokens.tsv) and rows of the index (tokens and declarations equal clang's)
T={'containers':371722,'regex':354100,'ranges':398487,'fmt':314821,'llvm':597689,'pugixml':297361,'APInt':412291,'SourceMgr':386189,'json':574744,'Instructions':730448,'AsmWriter':744532,'LoopInfo':790845,'Verifier':980184,'ScalarEvolution':935330,'SimplifyCFG':927306,'GVN':891185,'ValueTracking':895531}
ROWS={'containers':6439,'regex':5841,'ranges':6271,'fmt':6989,'llvm':8804,'pugixml':6840,'APInt':7894,'SourceMgr':6828,'json':9357,'Instructions':11281,'AsmWriter':10984,'LoopInfo':10803,'Verifier':19541,'ScalarEvolution':12381,'SimplifyCFG':13453,'GVN':12725,'ValueTracking':17853}
def read(p):
    d={}; cur=None
    for l in open(p):
        if l.startswith('= '): cur=tuple(l.split()[1:3]); d[cur]={}
        elif cur and l[0]!='#' and ',' in l:
            f=l.strip().split(','); d[cur][f[2]]=float(f[0])
            assert float(f[5 if f[3].endswith('%') else 4])>=99.5,(p,l) # the counter ran all the time
    return d
pads=sorted(int(os.path.basename(p)[5:-4]) for p in glob.glob(D+'/text-*.txt'))
text={n:read(f'{D}/text-{n}.txt') for n in pads}
med=lambda f: st.median(f(n) for n in pads)
print(f'## Text: whole processes, medians of {len(pads)} placements\n')
print('| Unit | Tokens | X1, user cycles a token | X0\'s prototype | X1, instructions a token | X1, mispredicts a token | X1, kernel M cycles | X0 | X1, page faults | X0 |')
print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for u in T:
    v=lambda b,k,u=u: med(lambda n: text[n][u,b][k])
    print(f'| {u} | {T[u]:,} | {v("x1","cycles:u")/T[u]:.1f} | {v("x0","cycles:u")/T[u]:.1f} | {v("x1","instructions:u")/T[u]:.1f} | {v("x1","branch-misses:u")/T[u]:.3f} | {v("x1","cycles:k")/1e6:.1f} | {v("x0","cycles:k")/1e6:.1f} | {v("x1","page-faults"):.0f} | {v("x0","page-faults"):.0f} |')
N=sum(T.values()); tot=lambda n,b,k: sum(text[n][u,b][k] for u in T)
print(f'| **All** | {N:,} | **{med(lambda n: tot(n,"x1","cycles:u"))/N:.1f}** | {med(lambda n: tot(n,"x0","cycles:u"))/N:.1f} | {med(lambda n: tot(n,"x1","instructions:u"))/N:.1f} | {med(lambda n: tot(n,"x1","branch-misses:u"))/N:.3f} | {med(lambda n: tot(n,"x1","cycles:k"))/1e6:.1f} | {med(lambda n: tot(n,"x0","cycles:k"))/1e6:.1f} | {med(lambda n: tot(n,"x1","page-faults")):.0f} | {med(lambda n: tot(n,"x0","page-faults")):.0f} |')
print('\nBy placement, X1\'s user cycles a token over all units:',', '.join(f'{n}: {tot(n,"x1","cycles:u")/N:.2f}' for n in pads))
print('X0\'s prototype:',', '.join(f'{n}: {tot(n,"x0","cycles:u")/N:.2f}' for n in pads))
print('User and kernel cycles of a process at 5.46 GHz, ms:',', '.join(f'{u} {med(lambda n,u=u: text[n][u,"x1"]["cycles:u"]+text[n][u,"x1"]["cycles:k"])/5.46e6:.1f}' for u in T))
idx={n:read(f'{D}/index-{n}.txt') for n in pads if os.path.exists(f'{D}/index-{n}.txt')}
if idx:
    P=sorted(idx); m=lambda f: st.median(f(n) for n in P)
    print(f'\n## Index: --index less --text, medians of {len(P)} placements\n')
    print('| Unit | Rows | User M cycles | A row: cycles | instructions | mispredicts | Kernel M cycles |'); print('| --- | ---: | ---: | ---: | ---: | ---: | ---: |')
    d=lambda n,u,k: idx[n][u,'index'][k]-idx[n][u,'text'][k]
    for u in T: print(f'| {u} | {ROWS[u]:,} | {m(lambda n: d(n,u,"cycles:u"))/1e6:.2f} | {m(lambda n: d(n,u,"cycles:u"))/ROWS[u]:.0f} | {m(lambda n: d(n,u,"instructions:u"))/ROWS[u]:.0f} | {m(lambda n: d(n,u,"branch-misses:u"))/ROWS[u]:.1f} | {m(lambda n: d(n,u,"cycles:k"))/1e6:.2f} |')
    R=sum(ROWS.values()); s=lambda k: m(lambda n: sum(d(n,u,k) for u in T))
    print(f'| **All** | {R:,} | {s("cycles:u")/1e6:.1f} | **{s("cycles:u")/R:.0f}** | {s("instructions:u")/R:.0f} | {s("branch-misses:u")/R:.1f} | {s("cycles:k")/1e6:.1f} |')
if os.path.exists(D+'/tiny.txt'):
    t=read(D+'/tiny.txt'); print('\n## Small units: 200 runs each\n'); print('| Unit | Mode | User K cycles | Kernel K cycles | Page faults | Both at 5.46 GHz, ms |'); print('| --- | --- | ---: | ---: | ---: | ---: |')
    for (u,mode),v in t.items(): print(f'| {u} | {mode} | {v["cycles:u"]/1e3:.0f} | {v["cycles:k"]/1e3:.0f} | {v["page-faults"]:.0f} | {(v["cycles:u"]+v["cycles:k"])/5.46e6:.3f} |')
if os.path.exists(D+'/pages.txt'): print('\n## 2 MiB pages\n\n```'); print(open(D+'/pages.txt').read().rstrip()); print('```')
