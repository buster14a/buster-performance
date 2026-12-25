# gapsdiff.py FILE A:B...: arm A against arm B, paired by seed, in % of today's user cycles, with the standard error of the mean
import collections,statistics as st,math,sys
D=collections.defaultdict(list)
for l in open(sys.argv[1]):
    p=l.split()
    if p and p[0][0]!='#': D[(p[0],p[1],p[9])].append(int(p[4]))
L=['lua.arithmetic','lua.calls','lua.closures','lua.strings','lua.tables']; seeds=sorted({k[2] for k in D},key=int)
for x in sys.argv[2:]:
    a,b=x.split(':'); out=[]
    for q in (L,['st'],['rad'],['link']):
        f=lambda y,s:sum(st.mean(D[(p,y,s)]) for p in q)
        r=[100*(f(a,s)-f(b,s))/f('T',s) for s in seeds if all(D[(p,y,s)] for p in q for y in (a,b,'T'))]
        out.append('%+.1f ±%.1f'%(st.mean(r),st.stdev(r)/math.sqrt(len(r))))
    print('| `%s` against `%s` | %s |'%(a,b,' | '.join(out)))
