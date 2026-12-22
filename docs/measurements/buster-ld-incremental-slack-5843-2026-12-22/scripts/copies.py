import sys,statistics as st,collections
for p in sys.argv[1:]:
    d=collections.defaultdict(list)
    for l in open(p):
        c=l.split("\t")
        if c[0]!="name": d[c[0]].append(float(c[2])/1000)
    print(p.split("/")[-1]," ".join(f"{k}:{st.median(v):.3f}" for k,v in sorted(d.items())))
