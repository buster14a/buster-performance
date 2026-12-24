import sys,collections,statistics as st
T=collections.defaultdict(list)
for l in open(sys.argv[1]):
    c,a,r,s,*v=l.split(); assert s=='0',l
    if r!='w': T[(c,)+tuple(a.split('-'))].append([int(x) for x in v[:3]])
for c in ('sq','lu','rb','lk'):
    for i,n in enumerate(('cycles','insns','bmiss')):
        P=sorted({int(k[2]) for k in T if k[0]==c}); m=lambda a,p: st.median(x[i] for x in T[(c,a,str(p))]); b=[m('base',p) for p in P]; h=[m('head',p) for p in P]
        q=[y/x for x,y in zip(b,h)]; print(f'{c} {n:7} base {st.mean(b)/1e6:9.4f} M  head {st.mean(h)/1e6:9.4f} M  mean {st.mean(h)/st.mean(b):.4f}  by placement',' '.join(f'{x:.4f}' for x in q),f' spread of base {max(b)/min(b)-1:.2%} head {max(h)/min(h)-1:.2%}')
