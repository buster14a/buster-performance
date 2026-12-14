import sys,re,statistics,collections
gate=sys.argv[1]; base=sys.argv[2]; heads=sys.argv[3:]
import glob
def load(name):
    d=collections.defaultdict(list)
    for f in sorted(glob.glob(f"{gate}/{name}-*.txt")):
        for line in open(f):
            m=re.match(r"\s+(.*?)\s+([\d.]+) ns per FDE",line)
            if m: d[re.sub(r"\s+"," ",m.group(1))].append(float(m.group(2)))
    return d
b=load(base)
hs={h:load(h) for h in heads}
for k in b:
    row=f"{k[:95]:95s} {statistics.median(b[k]):8.3f}"
    for h in heads:
        if k in hs[h]:
            r=[x/y for x,y in zip(hs[h][k],b[k])]
            row+=f" | {statistics.median(hs[h][k]):8.3f} {min(r):.3f}-{max(r):.3f}{' <<' if max(r)>1.0 else ''}"
    print(row)
