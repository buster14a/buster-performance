# factfit.py FILES...: medians per arm, then a least-squares fit of the parts A..F and the rest against main's placements
import sys,statistics as st,collections
R=collections.defaultdict(list)
for f in sys.argv[1:]:
    for l in open(f):
        c,a,r,*v=l.split()
        if len(v)==5: R[c,a].append([float(x) for x in v])
names=['cyc:u','cyc:k','insn','bmiss','L1Imiss']
try:
    import numpy as np
except ImportError: np=None
for c in ('sqlite','lua','musl'):
    arms=sorted({a for x,a in R if x==c}); med={a:[st.median(v[i] for v in R[c,a]) for i in range(5)] for a in arms}
    main=[a for a in arms if a[0]=='m']; m=[st.mean(med[a][i] for a in main) for i in range(5)]
    print(f'== {c}: main',' '.join(f'{n} {x/1e6:.3f}M' for n,x in zip(names,m)),'placements sd %.2f%%'%(100*st.pstdev(med[a][0] for a in main)/m[0]))
    fa=[a for a in arms if a[0]=='a']
    for i in (0,1,2,3,4):
        full={}
        for k,p in enumerate('ABCDEF'):
            inn=[med[a][i] for a in fa if a[k+1]=='0']; out=[med[a][i] for a in fa if a[k+1]=='1']; full[p]=st.mean(inn)-st.mean(out)
        mean=st.mean(med[a][i] for a in fa); tot=mean+sum(full.values())/2; none=mean-sum(full.values())/2
        d=100/m[0] if i in (0,1) else 100/m[i]
        print(f'  {names[i]:8} all {d*(tot-m[i]):+.2f}%  rest {d*(none-m[i]):+.2f}%  '+'  '.join(f'{p} {d*x:+.2f}' for p,x in full.items()))
