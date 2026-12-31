# Four archived sweeps of a program against itself: the ratio of each cell, and each place in the round against the others.
# python3 self-sweeps.py DIR, with DIR/1 to DIR/4 the directories that README.md names, their raw samples unpacked
import re,glob,os,sys,statistics as st,math
root=sys.argv[1]+"/"; arms=["main","head","head-again","main-again"]
allp=[];byc={}
for a in "1234":
    m={}
    for l in open(root+a+"/manifest"):
        q=l.split()
        if len(q)==2 and q[1].startswith(("base/","head/")): m[q[1]]=q[0]
    same=all(m[k]==m["head"+k[4:]] for k in m if k.startswith("base/"))
    cells=[]; again=[]
    for f in sorted(glob.glob(root+a+"/**/*.raw",recursive=True)):
        s={}
        for l in open(f):
            g=re.match(r"sample round=(\d+) slot=(\d+) label=(\S+) .*?state=self wall_ns=(\d+).* copy=(\d+)",l)
            if g: s.setdefault((g[3],int(g[5])),[]).append(int(g[4]))
        cp=max(k[1] for k in s)+1; me=[sum(st.median(s[(x,c)]) for c in range(cp))/cp for x in arms]
        r=(me[1]+me[2])/(me[0]+me[3]); n=os.path.basename(f)[:-4]
        if cp==4 or "again" in n: again.append((n,r)); continue
        mean=sum(me)/4; dev=[100*(x/mean-1) for x in me]; cells.append((n,r)); allp.append(dev); byc.setdefault(n.split("-",1)[1]+(" -O2" if a=="2" else ""),[]).append((100*(r-1),dev))
    rs=[r for _,r in cells]; print(a,"same programs",same,"cells",len(cells),f"mean {100*(st.mean(rs)-1):+.4f}% range {min(rs):.5f}-{max(rs):.5f} over 1.01: {[c for c in cells if c[1]>1.01]} again {again}")
n=len(allp); print("positions, mean of",n,"cells:",[f"{st.mean(d[i] for d in allp):+.3f}% ±{1.96*st.stdev([d[i] for d in allp])/math.sqrt(n):.3f}" for i in range(4)])
x=[(d[1]+d[2]-d[0]-d[3])/2 for d in allp]; print(f"middle against ends: {st.mean(x):+.3f}% ±{1.96*st.stdev(x)/math.sqrt(n):.3f}, scatter of a cell {st.stdev(x):.2f}%")
print("per corpus, middle against ends, mean ± 95%:"); 
for c,v in sorted(byc.items()):
    y=[q[0] for q in v]; k=len(y); t={8:2.365,24:2.069,32:2.04}.get(k,2.1); print(f"  {c:14} {k:3} {st.mean(y):+.3f} ±{t*st.stdev(y)/math.sqrt(k):.3f}")
for r,p in ((1.012,(1.007,1,1,1)),(1.012,(1.0035,1,1,1.0035)),(1.0105,(1.0035,1,1,1.0035)),(1.008,(1,1.007,1,1))): print(r,p,f"reads {r*(p[1]+p[2])/(p[0]+p[3]):.6f} control {p[3]/p[0]:.6f}; one set each order {(r*(p[1]+p[2])+r*(p[0]+p[3]))/((p[0]+p[3])+(p[1]+p[2])):.6f}")
