#!/usr/bin/env python3
# deal.py INPUT HOLD SECONDS: main and head at four offsets, one lane and default lanes; every round shuffles the builds and
# deals the output files out anew, so that no build keeps one file's pages. Wall time from spawn to exit.
import os,random,sys,time,json
T=os.path.expanduser("~/buster-fast-bench/6033-claude"); i,h,secs=sys.argv[1],int(sys.argv[2]),float(sys.argv[3])
L=[l.rstrip("\n").split("\t") for l in open(f"{T}/lists/{i}.h6.list")]; L=[x for x in L if x[0][0]=="f"]; os.chdir(T)
D=f"/dev/shm/6033-claude/deal.{i}"; os.makedirs(D,exist_ok=True); nul=os.open("/dev/null",os.O_RDWR); f=open(f"results/v.{i}.{h}.jsonl","w")
rnd=random.Random(6033*h); allc=sorted(os.sched_getaffinity(0)); end=time.time()+secs; r=-1
O=[f"{D}/o{k}" for k in range(8)]
while time.time()<end:
    r+=1
    for m in rnd.sample(["1t","mt"],2):
        c=[x for x in L if x[0].endswith(m)]; rnd.shuffle(c); o=O[:]; rnd.shuffle(o)
        for x,out in zip(c,o):
            a=x[3:]; a[0]=a[0].replace("/bin/f","/binv/f"); a[a.index("-o")+1]=out; os.sched_setaffinity(0,{2} if m=="1t" else allc)
            t=time.perf_counter(); p=os.posix_spawn(a[0],a,os.environ,file_actions=[(os.POSIX_SPAWN_DUP2,nul,0),(os.POSIX_SPAWN_DUP2,nul,1),(os.POSIX_SPAWN_DUP2,nul,2)]); _,st=os.waitpid(p,0); t=time.perf_counter()-t
            assert st==0,(x[0],st)
            if r: f.write(json.dumps([r,m,x[0][:-3],out[-1],t*1e3])+"\n")
            time.sleep(.004)
print("rounds",r)
