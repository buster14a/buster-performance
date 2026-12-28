import sys; sys.path.insert(0,'/trial/mod4')
from analyse import *
pos={m:i for i,m in enumerate(order)}
# names that test files define and other test files use; and what each of those names itself uses, transitively within the tests
use=collections.defaultdict(set)   # (file,name) -> set of (file,name) it uses
for (f,k,n),us in uses.items():
    for uf,un in us:
        use[(uf,un)].add((f,n))
shared=collections.defaultdict(set)
for (f,k,n),us in uses.items():
    if areaof.get(home(f,n))!='tests': continue
    for uf,un in us:
        if uf!=f and areaof.get(home(uf,un))=='tests': shared[(f,n)].add(uf)
def needs(x,seen):
    if x in seen: return set()
    seen.add(x); r=set()
    for (f,n) in use.get(x,()):
        m=home(f,n)
        if areaof.get(m)=='linker': r.add(m)
        elif areaof.get(m)=='tests': r|=needs((f,n),seen)
    return r
byfile=collections.defaultdict(list)
for x,us in shared.items(): byfile[x[0]].append((x[1],len(us),sorted(needs(x,set()),key=lambda m:pos[m])))
for f in sorted(byfile):
    if 'linker' not in f: continue
    print(f.replace('src/',''),len(byfile[f]))
    for n,c,ms in sorted(byfile[f],key=lambda x:-x[1])[:40]:
        print('   %-46s by %2d  needs: %s'%(n,c,' '.join(ms)))
