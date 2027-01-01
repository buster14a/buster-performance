# run.py REPEATS BUILD...: user cycles, instructions and mispredictions of each program, builds interleaved, the median over repeats, the mean over placements.
import subprocess,sys,os,random,statistics as st,glob,math
os.sched_setaffinity(0,{2}); N=int(sys.argv[1]); V=sys.argv[2:]; K=sorted({f.split(".")[0] for f in glob.glob("k_*")})
R=[(p,[p]) for p in K+["collatz","lists","lru-cache","floyd"]]+[("speedtest1",["speedtest1","--testset","main","--size","20",":memory:"])]+[("lua-"+s[:-4],["lua",s]) for s in sorted(glob.glob("*.lua"))]
T={}; E="cycles:u,instructions:u,branch-misses:u"
for r in range(N):
    for n,c in R:
        for pl in range(4):
            o=V[:]; random.shuffle(o)
            for v in o:
                x=subprocess.run(["perf","stat","-x,","-e",E,"-o","ps.out","./"+c[0]+"."+v+"."+str(pl)]+c[1:],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL); assert x.returncode==0,(n,v)
                q=[float(l.split(",")[0]) for l in open("ps.out") if l[0].isdigit()]; T.setdefault((n,v,pl),[]).append(q)
m=lambda n,v,k: st.mean(st.median(q[k] for q in T[n,v,p]) for p in range(4))
g={v:[0,0,0] for v in V}; A=V[0]; cnt=0
for n,_ in R:
    print(f"{n:16} {m(n,A,0)/1e6:8.1f}M "+"  ".join(f"{v} {m(n,v,0)/m(n,A,0):.3f} (i {m(n,v,1)/m(n,A,1):.3f} m {m(n,v,2)/max(m(n,A,2),1):.2f})" for v in V[1:]))
    if not n.startswith("k_"):
        cnt+=1
        for v in V: g[v][0]+=math.log(m(n,v,0)/m(n,A,0))
print("programs' mean  "+"  ".join(f"{v} {math.exp(g[v][0]/cnt):.4f}" for v in V[1:]))
