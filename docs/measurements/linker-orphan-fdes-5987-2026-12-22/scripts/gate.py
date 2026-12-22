#!/usr/bin/env python3
# gate.py RESULTS: this PR / main, one ratio a round (the geometric mean over four 16-byte offsets), median and a bootstrap's 95% interval.
import csv,math,random,statistics as st,sys
P="0 16 32 48".split()
print("| Input | Lanes | Rounds | main, ms | This PR / main | Each offset |\n| --- | --- | ---: | ---: | ---: | --- |")
for i in("synth_o","synthcpp_o","buster_self","hello_static"):
    for m in("1t","mt"):
        r={}
        for f in csv.DictReader(open("%s/%s.%s.tsv"%(sys.argv[1],i,m)),delimiter="\t"):
            assert f["status"]=="0"; r.setdefault(f["round"],{})[f["name"]]=float(f["wall_us"])
        r=[x for x in r.values() if len(x)==8]
        v=[math.exp(sum(math.log(x["fhead"+p]/x["fmain"+p]) for p in P)/4) for x in r]
        q=random.Random(5987); b=sorted(st.median(q.choices(v,k=len(v))) for _ in range(4000))
        print("| %s | %s | %d | %.2f | %.4f [%.4f, %.4f] | %s |"%(i,"one" if m=="1t" else "default",len(r),st.median(x["fmain"+p] for x in r for p in P)/1000,st.median(v),b[100],b[3900]," ".join("%.3f"%st.median(x["fhead"+p]/x["fmain"+p] for x in r) for p in P)))
