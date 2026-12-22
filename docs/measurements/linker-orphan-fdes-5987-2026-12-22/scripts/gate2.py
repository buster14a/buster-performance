#!/usr/bin/env python3
# gate2.py DIR: the two default-lane rows of three holds, every hold's rounds together: this PR / main, one ratio a round.
import csv,math,random,statistics as st,sys
P="0 16 32 48".split()
print("| Input | Lanes | Holds | Rounds | This PR / main | Each hold | Each offset |\n| --- | --- | ---: | ---: | ---: | --- | --- |")
for i,m,hs in(("synth_o","mt",("final","final2","final3")),("synthcpp_o","mt",("final","final2","final3"))):
    a=[];h=[]
    for d in hs:
        r={}
        for f in csv.DictReader(open("%s/%s/%s.%s.tsv"%(sys.argv[1],d,i,m)),delimiter="\t"):
            assert f["status"]=="0"; r.setdefault(f["round"],{})[f["name"]]=float(f["wall_us"])
        r=[x for x in r.values() if len(x)==8]; a+=r
        h.append(st.median(math.exp(sum(math.log(x["fhead"+p]/x["fmain"+p]) for p in P)/4) for x in r))
    v=[math.exp(sum(math.log(x["fhead"+p]/x["fmain"+p]) for p in P)/4) for x in a]
    q=random.Random(5987); b=sorted(st.median(q.choices(v,k=len(v))) for _ in range(4000))
    print("| %s | %s | %d | %d | %.4f [%.4f, %.4f] | %s | %s |"%(i,"one" if m=="1t" else "default",len(hs),len(a),st.median(v),b[100],b[3900]," ".join("%.4f"%x for x in h)," ".join("%.3f"%st.median(x["fhead"+p]/x["fmain"+p] for x in a) for p in P)))
