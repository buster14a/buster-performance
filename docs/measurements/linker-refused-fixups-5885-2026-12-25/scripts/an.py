import sys,math,collections
arms=["main","head","main2","oldmain","oldhead"]
ev=[["cyc_u","cyc_k","ins_u","ins_k","brmiss_uk"],["cyc_u","cyc_k","L2miss_code","L2miss_data","brmiss_u"],["cyc_u","cyc_k","itlb_walk","dtlb_walk","itlb_l2hit"]]
T=collections.defaultdict(lambda: collections.defaultdict(dict)) # metric -> round -> run -> value
for f in sys.argv[1:]:
    for l in open(f):
        x=[int(v) for v in l.split()]
        if len(x)!=10: continue
        r=(f,x[0]); T["wall_us"][r][x[2]]=x[3]/1000; T["minflt"][r][x[2]]=x[4]
        for n,v in zip(ev[x[1]],x[5:]): T[n][r][x[2]]=v
        T["cyc_all"][r][x[2]]=x[5]+x[6]
def two(sets):
    n=len(sets[0]); g=n//5; h=n-2*g; mid=0; kept=[0]*n
    for v in sets:
        s=sorted(v); mid+=sum(s[g:n-g])/h/len(sets)
        for i,x in enumerate(v): kept[i]+=min(max(x,s[g]),s[n-g-1])/len(sets)
    mw=sum(kept)/n
    return mid,1.96*math.sqrt(sum((x-mw)**2 for x in kept)/(n-1))*math.sqrt(n)/h
def tm(v):
    v=sorted(v); n=len(v); g=n//5; h=n-2*g; m=sum(v[g:n-g])/h
    w=[min(max(a,v[g]),v[n-g-1]) for a in v]; mw=sum(w)/n
    return m,1.96*math.sqrt(sum((a-mw)**2 for a in w)/(n-1))/((h/n)*math.sqrt(n))
print("%-12s %5s"%("metric","n"),*("%10s"%a for a in arms),"  head-main          oldhead-oldmain    oldmain-main      main2-main")
for n in ["wall_us","cyc_all","cyc_u","cyc_k","ins_u","ins_k","brmiss_uk","brmiss_u","L2miss_code","L2miss_data","itlb_walk","dtlb_walk","itlb_l2hit","minflt"]:
    R=[[sum(r[a*4+p] for p in range(4))/4 for a in range(5)] for r in T[n].values() if len(r)==20]
    if not R: continue
    d=lambda *f:"%+9.1f ±%-7.1f"%two([[g(r) for r in R] for g in f])
    print("%-12s %5d"%(n,len(R)),*("%10.1f"%tm([r[a] for r in R])[0] for a in range(5)),d(lambda r:r[1]-r[0],lambda r:r[1]-r[2]),d(lambda r:r[4]-r[3]),d(lambda r:r[3]-r[0],lambda r:r[3]-r[2]),d(lambda r:r[2]-r[0]))
