import sys,math,collections
def two(sets):
    n=len(sets[0]); g=n//5; h=n-2*g; mid=0; kept=[0]*n
    for v in sets:
        s=sorted(v); mid+=sum(s[g:n-g])/h/len(sets)
        for i,x in enumerate(v): kept[i]+=min(max(x,s[g]),s[n-g-1])/len(sets)
    mw=sum(kept)/n; return mid,1.96*math.sqrt(sum((x-mw)**2 for x in kept)/(n-1))*math.sqrt(n)/h
for i,arms in enumerate(("mhm","mhh","mhmh")):
    R=collections.defaultdict(dict)
    for f in sys.argv[1:]:
        for l in open("%s.%d.txt"%(f,i)):
            x=[int(v) for v in l.split()]
            if len(x)==9 and all(x[5:]): R[(f,x[0])][x[2]]=(math.log(x[3]),math.log(x[5]+x[6]),math.log(x[5]),x[7],x[8])
    R=[r for r in R.values() if len(r)==4*len(arms)]; m=[k for k,a in enumerate(arms) if a=="m"]; h=[k for k,a in enumerate(arms) if a=="h"]
    print("a round of",{"m":"main","h":"head"}.items() and " ".join({"m":"main","h":"head"}[a] for a in arms),"-",len(R),"rounds")
    for k,n in enumerate(("wall","cycles","user cycles","user instr","user mispredicts")):
        A=[[sum(r[a*4+p][k] for p in range(4))/4 for a in range(len(arms))] for r in R]
        mid,e=two([[r[y]-r[x] for r in A] for x in m for y in h])
        print("   head against main  %-17s"%n,"%+.2f%% ±%.2f"%(100*mid,100*e) if k<3 else "%+.0f ±%.0f"%(mid,e), "" if k<3 else "  of %.0f"%two([[r[x] for r in A] for x in m])[0])
