import collections,re,fnmatch,sys
S='/trial/mod4/'
mods={}; order=[]; moves=[]; area=None; areaof={}
for l in open(S+'table.txt'):
    w=l.split()
    if not w or w[0].startswith('#'): continue
    if w[0]=='area': area=w[1]
    elif w[0]=='module':
        order.append(w[1]); areaof[w[1]]=area
        for f in w[2:]: mods[f]=w[1]
    elif w[0]=='moves':
        for n in w[3:]: moves.append((w[1],w[2],n))
def home(f,n):
    m=mods.get(f)
    for x,g,p in moves:
        if g==f and fnmatch.fnmatchcase(n,p): m=x
    return m
defs={}; 
for l in open(S+'raw.txt'):
    w=l.split()
    if len(w)==8: defs.setdefault((w[1],w[7]),set()).add((w[4],w[5],w[6],w[2]))
uses=collections.defaultdict(set)
for l in open(S+'raw.txt'):
    w=l.split()
    if len(w)==12: uses[(w[5],w[7],w[8])].add((w[1],w[4]))
if __name__=='__main__':
    tab=collections.defaultdict(collections.Counter)
    for (f,k,n),us in uses.items():
        m=home(f,n)
        if areaof.get(m)!='linker': continue
        um=set(); other=False; sib=False; test=False; bench=False
        for uf,un in us:
            x=home(uf,un)
            if x==m:
                if uf!=f: sib=True
            elif areaof.get(x)=='tests':
                if 'benchmark' in uf: bench=True
                else: test=True
            elif x: other=True
        lv='others' if other else 'siblings' if sib else 'tests' if test else 'benchmarks' if bench else 'private'
        tab[m][(lv,k)]+=1
    kinds=['function','inline','table','variable','macro','type','enumerator','field']
    for lv in ('others','siblings','tests','benchmarks'):
        print('==',lv); tot=collections.Counter()
        for m in order:
            if areaof[m]!='linker': continue
            c={k:tab[m][(lv,k)] for k in set(k for (_,k) in tab[m])}
            print('  %-10s'%m,' '.join('%s %d'%(k,v) for k,v in sorted(c.items()) if v)); tot.update(c)
        print('  total',dict(tot))
