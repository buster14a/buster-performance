#!/usr/bin/env python3
# pads5955.py TIME_DIR: this PR / main with both builds at four 16-byte offsets: each round's ratio is the geometric mean over the offsets.
import glob,os,random,statistics as s,sys,math
print("| Input | Lanes | This PR / main, mean of four offsets | Each offset | #4871 / main |\n| --- | --- | ---: | --- | ---: |")
for i in[i for i in "hello_pie hello_static sqlite_o sqlite_g raddbg buster_self synth_o synth_g synthcpp_o synthcpp_g".split() if os.path.exists(f"{sys.argv[1]}/{i}.warm.h6.tsv")]:
    r={}
    for l in list(open(f"{sys.argv[1]}/{i}.warm.h6.tsv"))[1:]:
        f=l.split("\t"); assert f[8]=="0"; r.setdefault(f[1],{})[f[0]]=float(f[2])
    r=[x for x in r.values() if len(x)==18]
    for m in("1t","mt"):
        P="0 16 32 48".split(); g=lambda x,b:math.exp(sum(math.log(x[b+p+"_"+m]) for p in P)/4)
        v=[g(x,"fhead")/g(x,"fmain") for x in r]; q=random.Random(5955); b=sorted(s.median(q.choices(v,k=len(v))) for _ in range(5000))
        print("| %s | %s | %.3f [%.3f, %.3f] | %s | %.3f |"%(i,m,s.median(v),b[125],b[4875]," ".join("%.3f"%s.median(x["fhead"+p+"_"+m]/x["fmain"+p+"_"+m] for x in r) for p in P),s.median(x["old_"+m]/g(x,"fmain") for x in r)))
