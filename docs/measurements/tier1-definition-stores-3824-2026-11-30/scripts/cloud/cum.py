import sys
from collections import Counter, defaultdict
# cum.py BASEDIR HEADDIR: per program, the tags' totals in each and the functions whose spills (S, L) or edge traffic rose
def load(d,files):
    t=Counter(); f=defaultdict(Counter); total=0
    for p in files:
        for ln in open(f'{d}/{p}.tsv'):
            l=ln.rstrip('\n').split('\t')
            if l[0]=='#total': total+=int(l[1]); continue
            if len(l)==4 and not l[0].startswith('#'):
                t[l[1]]+=int(l[3]); f[l[0]][l[1]]+=int(l[3])
    return t,f,total
EDGE='ehxTtUu'
for name,files in [('speedtest1',['st']),('lua5',['calls','tables','strings','arithmetic','closures'])]:
    bt,bf,btot=load(sys.argv[1],files); ht,hf,htot=load(sys.argv[2],files)
    print(f'== {name}: total {btot/1e6:.2f} M -> {htot/1e6:.2f} M')
    for k in EDGE+'SLCR':
        print(f'  {k}: {bt[k]/1e6:9.3f} M -> {ht[k]/1e6:9.3f} M  ({(ht[k]-bt[k])/1e6:+.3f})')
    be=sum(bt[k] for k in EDGE); he=sum(ht[k] for k in EDGE)
    print(f'  edge e+h+x+T+t+U+u: {be/1e6:.3f} M -> {he/1e6:.3f} M; spills S+L: {(bt["S"]+bt["L"])/1e6:.3f} M -> {(ht["S"]+ht["L"])/1e6:.3f} M')
    rows=[]
    for fn in set(bf)|set(hf):
        dS=hf[fn]['S']-bf[fn]['S']; dL=hf[fn]['L']-bf[fn]['L']; dE=sum(hf[fn][k]-bf[fn][k] for k in EDGE)
        if dS>0 or dL>0 or dE>0: rows.append((dS+dL+max(dE,0),fn,dS,dL,dE))
    rows.sort(reverse=True)
    print(f'  functions with more spills or edge traffic: {len(rows)}')
    for r in rows[:int(sys.argv[3]) if len(sys.argv)>3 else 15]:
        print(f'    {r[1]:32s} S{r[2]:+d} L{r[3]:+d} edge{r[4]:+d}')
