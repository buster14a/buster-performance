#!/usr/bin/env python3
# shared.py DIR...: buster_self on one lane into one shared output file: this PR / main, as gate.py.
import csv,math,random,statistics as st,sys
P="0 16 32 48".split(); a=[]; h=[]; g=lambda x:math.exp(sum(math.log(x["fhead"+p]/x["fmain"+p]) for p in P)/4)
for d in sys.argv[1:]:
    r={}
    for f in csv.DictReader(open(d+"/buster_self.shared.tsv"),delimiter="\t"):
        assert f["status"]=="0"; r.setdefault(f["round"],{})[f["name"]]=float(f["wall_us"])
    r=[x for x in r.values() if len(x)==8]; a+=r; h.append(st.median(map(g,r)))
v=list(map(g,a)); q=random.Random(5987); b=sorted(st.median(q.choices(v,k=len(v))) for _ in range(4000))
print("| buster_self | one | %d | %d | %.4f [%.4f, %.4f] | %s | %s |"%(len(h),len(a),st.median(v),b[100],b[3900]," ".join("%.4f"%x for x in h)," ".join("%.3f"%st.median(x["fhead"+p]/x["fmain"+p] for x in a) for p in P)))
for n in sorted(a[0]): print("  ",n,"%.2f ms"%(st.median(x[n] for x in a)/1000))
