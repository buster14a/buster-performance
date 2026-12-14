import collections,sys,bisect
nm=[]
for l in open("nm.txt"):
    p=l.split()
    if len(p)==4: nm.append((int(p[0],16),int(p[1],16),p[3]))
nm.sort()
starts=[a for a,_,_ in nm]
def sym(a):
    i=bisect.bisect_right(starts,a)-1
    if i>=0 and a<nm[i][0]+nm[i][1]: return nm[i][2]
    return None
def load(fn):
    ips=[int(x,16) for x in open(fn).read().split()]
    # binary is PIE: runtime addr = base + vaddr; find base from low 12 bits consistency: use min-based heuristic
    return ips
for fn,label in (("m2/cyc-ips.txt","cycles"),("m2/ic-ips.txt","L1I refills"),("m2/br-ips.txt","mispredicts")):
    ips=load(fn)
    user=[x for x in ips if x<0x7f0000000000 and x>0x500000000000]  # PIE text mapping
    base=min(user)&~0xfff
    # find base so that most ips land in .text [0x3000,0x6bd70): try candidates
    best=None
    for cand in range(base-0x80000, base+0x1000, 0x1000):
        n=sum(1 for x in user if 0x3000<=x-cand<0x6bd70)
        if best is None or n>best[0]: best=(n,cand)
    base=best[1]
    lines=collections.Counter((x-base)>>6 for x in user if 0x3000<=x-base<0x6bd70)
    tot=sum(lines.values())
    acc=0;n=0;marks={}
    for ln,c in lines.most_common():
        acc+=c;n+=1
        for t in (50,80,90,95,99):
            if t not in marks and acc>=tot*t/100: marks[t]=n
    print("%-12s samples=%d in-text=%d distinct 64B lines=%d (%.0f KB); lines for 50/80/90/95/99%%: %s -> KB: %s"%(label,len(ips),tot,len(lines),len(lines)*64/1024,[marks[t] for t in (50,80,90,95,99)],["%.0f"%(marks[t]*64/1024) for t in (50,80,90,95,99)]))
    if label=="cycles":
        # footprint split: back end (lower/encode files) vs front
        pass
