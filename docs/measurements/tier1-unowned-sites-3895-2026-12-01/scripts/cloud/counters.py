import sys,gzip,statistics,collections,math
# counters.py RUNS [BASE]: per revision and script, the median over a cell's runs, then the mean over orders of
# 100 ln(rev / base) for cycles, instructions, L1 instruction-cache misses and branch misses; and the base's levels.
f=sys.argv[1]; base=sys.argv[2] if len(sys.argv)>2 else 'base'
cells=collections.defaultdict(list)
for ln in (gzip.open(f,'rt') if f.endswith('.gz') else open(f)):
    p=ln.split()
    if len(p)<6 or p[5]!='status=0': continue
    kv=dict(x.split('=') for x in p[6:])
    cells[p[3],p[4],int(p[1])].append(kv)
revs=sorted({k[0] for k in cells}); scripts=['calls','tables','strings','arithmetic','closures']; orders=sorted({k[2] for k in cells})
metrics=['cycles','instructions','L1-icache-load-misses','branch-misses']
med=lambda r,s,o,m: statistics.median(float(x[m]) for x in cells[r,s,o])
print('base medians over orders (M):', ' '.join('%s: cyc %.1f ic %.2f br %.2f'%(s,statistics.median(med(base,s,o,'cycles') for o in orders)/1e6,statistics.median(med(base,s,o,'L1-icache-load-misses') for o in orders)/1e6,statistics.median(med(base,s,o,'branch-misses') for o in orders)/1e6) for s in scripts))
for r in revs:
    if r==base: continue
    for m in metrics:
        row=[]
        for s in scripts+['all']:
            ss=scripts if s=='all' else [s]
            d=[100*math.log(sum(med(r,x,o,m) for x in ss)/sum(med(base,x,o,m) for x in ss)) for o in orders]
            mu=statistics.mean(d); se=statistics.stdev(d)/math.sqrt(len(d))
            row.append('%s %+.2f±%.2f'%(s,mu,2.04*se))
        print('%-6s %-22s'%(r,m),'  '.join(row))
