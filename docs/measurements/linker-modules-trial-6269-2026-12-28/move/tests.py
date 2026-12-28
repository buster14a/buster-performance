import sys; sys.path.insert(0,'/trial/mod4')
from analyse import *
pos={m:i for i,m in enumerate(order)}
T=collections.defaultdict(lambda:collections.defaultdict(set)); TT=collections.defaultdict(lambda:collections.defaultdict(set))
for (f,k,n),us in uses.items():
    m=home(f,n)
    for uf,un in us:
        x=home(uf,un)
        if areaof.get(x)=='tests' and uf!=f:
            if areaof.get(m)=='tests': TT[uf][f].add(n)
            else: T[uf][m].add(n)
for uf in sorted(T,key=lambda f:(max((pos[m] for m in T[f] if areaof[m]=='linker'),default=-1),f)):
    ms=sorted((m for m in T[uf] if areaof[m]=='linker'),key=lambda m:pos[m])
    late=ms[-1] if ms else '-'
    print('%-44s %-9s %s | tests: %s'%(uf.replace('src/',''),late,' '.join('%s:%d'%(m,len(T[uf][m])) for m in ms),' '.join('%s:%d'%(g.split('/')[-1],len(v)) for g,v in sorted(TT[uf].items()))))
