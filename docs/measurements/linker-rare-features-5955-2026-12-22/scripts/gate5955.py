#!/usr/bin/env python3
# gate5955.py TIME_DIR: this PR / main on default lanes, both builds at four 16-byte offsets, one ratio a round (geometric means over the offsets).
import random,statistics as s,sys,math
print("| Input | Rounds | This PR / main | Each offset | Offsets of one build apart by up to: main, this PR |\n| --- | ---: | ---: | --- | ---: |")
for i in("hello_pie","sqlite_o","sqlite_g","raddbg"):
    r={}
    for l in list(open(f"{sys.argv[1]}/{i}.warm.h5.tsv"))[1:]:
        f=l.split("\t"); assert f[8]=="0"; r.setdefault(f[1],{})[f[0]]=float(f[2])
    r=[x for x in r.values() if len(x)==8]; P="0 16 32 48".split(); g=lambda x,b:math.exp(sum(math.log(x[b+p+"_mt"]) for p in P)/4)
    v=[g(x,"fhead")/g(x,"fmain") for x in r]; q=random.Random(5955); b=sorted(s.median(q.choices(v,k=len(v))) for _ in range(5000))
    sp=lambda b:(lambda m:max(m)/min(m)-1)([s.median(x[b+p+"_mt"] for x in r) for p in P])
    print("| %s | %d | %.3f [%.3f, %.3f] | %s | %.1f%%, %.1f%% |"%(i,len(r),s.median(v),b[125],b[4875]," ".join("%.3f"%s.median(x["fhead"+p+"_mt"]/x["fmain"+p+"_mt"] for x in r) for p in P),100*sp("fmain"),100*sp("fhead")))
