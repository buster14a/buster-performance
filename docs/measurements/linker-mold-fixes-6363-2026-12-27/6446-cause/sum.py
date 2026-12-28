import sys,collections,statistics as st
d=collections.defaultdict(list)
for l in open(sys.argv[1]):
    w=l.split()
    if len(w)==6 and w[5].replace(".","").isdigit(): d[w[1],w[2],w[4],w[3],w[0]].append(float(w[5]))
arms=["main"]+[a for a in dict.fromkeys(k[1] for k in d) if a!="main"]; reps=sorted({k[4] for k in d},key=int); places=sorted({k[3] for k in d})
evs=[e for e in dict.fromkeys(k[2] for k in d) if e!="duration_time"]
for l in dict.fromkeys(k[0] for k in d):
    print("==",l,"repeats",len(reps))
    for e in evs:
        out=[]
        for a in arms:
            r=[]
            for n in reps:
                try: r.append(st.mean(d[l,a,e,p,n][0] for p in places)/st.mean(d[l,"main",e,p,n][0] for p in places))
                except (IndexError,ZeroDivisionError): pass
            m=st.mean(r) if r else 0; s=st.stdev(r)/len(r)**.5 if len(r)>1 else 0
            out.append(f"{a} {m:.4f}±{1.96*s:.4f}" if a!="main" else f"main {st.mean(d[l,a,e,p,n][0] for p in places for n in reps if d[l,a,e,p,n]):,.0f}")
        print(f"  {e:17s}"," | ".join(out))
