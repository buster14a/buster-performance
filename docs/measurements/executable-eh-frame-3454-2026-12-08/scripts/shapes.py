import sys,re,statistics,glob,collections
# shapes.py GATE BASE HEAD [PLACES]: per shape and pass, the range over the sizes of HEAD/BASE, each the ratio of the
# medians over the gate's rounds (and placements, with PLACES=1), and the sizes at the range's ends.
gate,base,head=sys.argv[1:4]
places=["","s64","s448","s1024","s2560"] if len(sys.argv)>4 else [""]
short={"a CIE and its FDEs":"plain","two CIEs, half the FDEs with an LSDA":"half","two CIEs, an FDE in 16 with an LSDA":"few","a CIE with a personality, every FDE with an LSDA":"all","a CIE with a personality, two FDEs in three with an LSDA":"some","two CIEs, no LSDA":"two"}
def load(name):
    d=collections.defaultdict(list)
    for p in places:
        for f in sorted(glob.glob(f"{gate}/{name}{p}-[0-9]*.txt")):
            for line in open(f):
                m=re.match(r"\s+unwind shapes, (.*?)\s+(\d+) FDEs an atom, (\w+)\s+([\d.]+) ns per FDE",line)
                if m: d[(short[m.group(1)],int(m.group(2)),m.group(3))].append(float(m.group(4)))
    return d
B=load(base); H=load(head)
out=collections.defaultdict(list)
for k in B:
    if k in H:
        shape,size,way=k
        walked = shape!="plain" and not (size==1 and shape in ("half","few","two"))
        out[(shape if walked or shape=="plain" else shape+" (1 FDE: plain)",way)].append((statistics.median(H[k])/statistics.median(B[k]),size))
for (shape,way),v in out.items():
    lo=min(v); hi=max(v)
    print(f"{shape:22s} {way:8s} {lo[0]:.3f} (at {lo[1]}) to {hi[0]:.3f} (at {hi[1]})")
