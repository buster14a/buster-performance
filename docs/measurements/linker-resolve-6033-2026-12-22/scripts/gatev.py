#!/usr/bin/env python3
# gatev.py RESULTS_DIR: this PR / main from dealv.py's rounds: a round's ratio is the geometric mean over the four offsets; bootstrap 95% of the median, and of the mean.
import json,math,random,statistics as s,glob,sys
gm=lambda a:math.exp(s.mean(map(math.log,a))); P=(0,16,32,48)
print("| Input | Lanes | Rounds | This PR / main, median | mean | Each offset |\n| --- | --- | ---: | ---: | ---: | --- |"); T={"1t":[],"mt":[]}
for i in "hello_pie hello_static sqlite_o sqlite_g raddbg buster_self synth_o synth_g synthcpp_o synthcpp_g".split():
    for m in("1t","mt"):
        A=[]
        for p in sorted(glob.glob(f"{sys.argv[1]}/v.{i}.*.jsonl")):
            r={}
            for l in open(p):
                a,mm,b,o,t=json.loads(l)
                if mm==m: r.setdefault(a,{})[b]=t
            A+=[x for x in r.values() if len(x)==8]
        v=[gm(x[f"fhead{n}"] for n in P)/gm(x[f"fmain{n}"] for n in P) for x in A]; q=random.Random(1); S=[q.choices(v,k=len(v)) for _ in range(4000)]
        a=sorted(map(s.median,S)); b=sorted(map(s.fmean,S)); T[m].append(s.median(v))
        print("| %s | %s | %d | %.3f [%.3f, %.3f] | %.3f [%.3f, %.3f] | %s |%s"%(i,m,len(v),s.median(v),a[100],a[3900],s.fmean(v),b[100],b[3900]," ".join("%.3f"%s.median(x[f"fhead{n}"]/x[f"fmain{n}"] for x in A) for n in P)," <-- OVER" if a[3900]>1.01 else ""))
print({m:round(gm(v),4) for m,v in T.items()})
