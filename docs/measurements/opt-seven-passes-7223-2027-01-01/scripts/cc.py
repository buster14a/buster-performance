# cc.py REPEATS BUILD...: cycles and instructions of compiling sqlite3.c and shell.c, builds interleaved, medians.
import subprocess,sys,os,random,statistics as st
os.sched_setaffinity(0,{2}); N=int(sys.argv[1]); V=sys.argv[2:]; T={}
U={"sqlite3":["-DSQLITE_THREADSAFE=0","-DSQLITE_OMIT_LOAD_EXTENSION","-Iin","in/sqlite3.c"],"shell":["-Iin","in/shell.c"]}
for r in range(N):
    for u,a in U.items():
        o=V[:]; random.shuffle(o)
        for v in o:
            x=subprocess.run(["perf","stat","-x,","-e","cycles:u,instructions:u,branch-misses:u,cycles:k","-o","ps.out","./"+v,"--wf-opt","-O2","-w","-c",*a,"-o","/dev/shm/claude-cc.o"],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL); assert x.returncode==0,(u,v)
            T.setdefault((u,v),[]).append([float(l.split(",")[0]) for l in open("ps.out") if l[0].isdigit()])
m=lambda u,v,k: st.median(q[k] for q in T[u,v]); tot=lambda u,v: st.median(q[0]+q[3] for q in T[u,v])
for u in U:
    b=V[0]; print(f"{u:8} {tot(u,b)/1e6:.1f}M cycles, {m(u,b,1)/1e6:.0f}M insns  "+"  ".join(f"{v} {tot(u,v)/tot(u,b):.4f} (user {m(u,v,0)/m(u,b,0):.4f} i {m(u,v,1)/m(u,b,1):.4f} m {m(u,v,2)/m(u,b,2):.3f} sys {m(u,v,3)/m(u,b,3):.3f})" for v in V[1:]))
os.remove("/dev/shm/claude-cc.o")
