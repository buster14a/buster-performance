import json,glob,statistics as s
R=[json.loads(l) for p in sorted(glob.glob("res13/results/var.*.jsonl")) for l in open(p)]
ks=[k for k in R[0][2] if "." in k]; md={k:s.median(d[k] for _,_,d in R) for k in ks}
print("variant  runs  total mean/p50   winners mean  stalls%   resolve.resolve mean  stalls in the other steps, mean %")
for v in("old","oldv","main","ver","new","fold","vfold","both","headw"):
    r=[d for _,x,d in R if x==v]; st=lambda k:100*s.mean(d[k]>md[k]+.7 for d in r)
    print("%-7s %5d  %.2f/%.2f  %.3f  %4.1f  %.3f  %.2f"%(v,len(r),s.mean(d["total"] for d in r),s.median(d["total"] for d in r),s.mean(d["resolve.winners"] for d in r),st("resolve.winners"),s.mean(d["resolve.resolve"] for d in r),s.mean(st(k) for k in ks if k!="resolve.winners")))
