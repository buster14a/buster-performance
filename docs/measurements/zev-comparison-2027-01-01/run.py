import subprocess,time,json,hashlib,os,sys,statistics as st,random
E=sys.argv[1]; rounds=int(sys.argv[2]); core=int(sys.argv[3]); out=sys.argv[4]
progs=sys.argv[5].split(',') if len(sys.argv)>5 and sys.argv[5] else "collatz floyd lists loop lru-cache mandelbrot n-queens quicksort sha256 sieve trees vecsum".split()
vers=sys.argv[6].split(',') if len(sys.argv)>6 else "zev bo bo3 bc gcc gcc3 cl2 cl3 cl3nv".split()
exp=json.load(open(E+"/expected.json"))
os.sched_setaffinity(0,{core})
T={p:{v:[] for v in vers} for p in progs}; bad=set()
for r in range(rounds+1):
    for p in progs:
        o=vers[:]; random.Random(r*100+len(p)).shuffle(o)
        for v in o:
            t=time.perf_counter_ns(); x=subprocess.run([f"{E}/{p}.{v}"],capture_output=True,stdin=subprocess.DEVNULL); d=(time.perf_counter_ns()-t)/1e6
            if x.returncode or hashlib.sha256(x.stdout.strip()).hexdigest()!=exp[p]["sha256"]: bad.add((p,v,x.returncode))
            if r: T[p][v].append(d)
print("bad:",bad)
print(f"{'case':11}"+"".join(f"{v:>9}" for v in vers))
tot={v:0 for v in vers}; lg={v:0 for v in vers}
import math
for p in progs:
    m={v:min(T[p][v]) for v in vers}
    for v in vers: tot[v]+=m[v]; lg[v]+=math.log(m[v])
    print(f"{p:11}"+"".join(f"{m[v]:9.1f}" for v in vers))
print(f"{'total':11}"+"".join(f"{tot[v]:9.1f}" for v in vers))
print(f"{'geomean':11}"+"".join(f"{math.exp(lg[v]/len(progs)):9.1f}" for v in vers))
json.dump(T,open(out,"w"))
