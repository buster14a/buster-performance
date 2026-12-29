import sys,collections,statistics as st
d=collections.defaultdict(lambda:collections.defaultdict(list))
for l in open(sys.argv[1]):
    a,r,e,v=l.split(); 
    try: d[e][a].append(float(v))
    except ValueError: pass
arms=sorted({a.rsplit('-',1)[0] for e in d for a in d[e]}); P=sorted({a.rsplit('-',1)[1] for e in d for a in d[e]},key=lambda p:int(p[1:]))
N=float(sys.argv[2]) if len(sys.argv)>2 else 60.
for e in d:
    b=[st.median(d[e]['base-'+p])/N for p in P]
    for a in arms:
        if a=='base': continue
        h=[st.median(d[e][a+'-'+p])/N for p in P]
        print(f'{e:16s} base {st.mean(b):12.1f}  {a} {st.mean(h):12.1f}  {st.mean(h)-st.mean(b):+9.1f}  {st.mean(h)/st.mean(b):.4f}  by placement',' '.join(f'{y/x:.4f}' for x,y in zip(b,h)))
