import sys,re,statistics,collections,glob,os
# gwsum.py GATE BASE HEAD: each row's median ns per FDE by BASE and HEAD over the placements' rounds, the range of
# HEAD/BASE over the same placement and round, and the range of the placements' medians' ratios.
gate,base,head=sys.argv[1:4]
places=["","s64","s448","s1024","s2560"]
def load(name):
    d={}
    for f in sorted(glob.glob(f"{gate}/{name}-*.txt")):
        r=int(re.search(r"-(\d+)\.txt$",f).group(1))
        for line in open(f):
            m=re.match(r"\s+(.*?)\s+([\d.]+) ns per FDE",line)
            if m: d.setdefault(re.sub(r"\s+"," ",m.group(1)),{})[r]=float(m.group(2))
    return d
B={p:load(base+p) for p in places}; H={p:load(head+p) for p in places}
rows=list(B[""].keys())
worst=0; above=0
for k in rows:
    pairs=[]; meds=[]
    bs=[]; hs=[]
    for p in places:
        if k not in B[p] or k not in H[p]: continue
        rs=sorted(set(B[p][k])&set(H[p][k]))
        pairs+=[H[p][k][r]/B[p][k][r] for r in rs]
        bs+=[B[p][k][r] for r in rs]; hs+=[H[p][k][r] for r in rs]
        meds.append(statistics.median([H[p][k][r] for r in rs])/statistics.median([B[p][k][r] for r in rs]))
    flag=" <<" if max(meds)>1.0 else (" <" if max(pairs)>1.0 else "")
    above+= max(meds)>1.0
    print(f"{k[:96]:96s} {statistics.median(bs):8.3f} {statistics.median(hs):8.3f}  pairs {min(pairs):.3f}-{max(pairs):.3f}  placements {min(meds):.3f}-{max(meds):.3f} n={len(pairs)}{flag}")
print(f"rows {len(rows)}, with a placement's median above 1: {above}")
