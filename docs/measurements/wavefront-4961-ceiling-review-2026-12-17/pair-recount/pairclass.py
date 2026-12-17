import re,sys,statistics,math
for fn in sys.argv[1:]:
    cur={}
    order=[]
    for line in open(fn):
        m=re.match(r'sample round=(\d+) slot=(\d+) label=(\S+) wall_ns=(\d+)',line)
        if m:
            r,s,l,w=int(m.group(1)),int(m.group(2)),m.group(3),int(m.group(4))
            corp=l.split('_',1)[1]
            arm=l.split('_',1)[0]
            cur.setdefault(corp,{}).setdefault(r,{})[arm]=(s,w)
            if corp not in order: order.append(corp)
    print(fn)
    for corp in order:
        rounds=cur[corp]
        ratios=[]; cls={0:[],1:[]}
        for r in sorted(rounds):
            b=rounds[r]['base']; c=rounds[r]['cand']
            ratio=c[1]/b[1]
            ratios.append(ratio)
            # class: which arm ran first in the round
            cls[0 if b[0]==0 else 1].append(ratio)
        med=statistics.median(ratios)
        g0=statistics.median(cls[0]); g1=statistics.median(cls[1]) if cls[1] else float('nan')
        # drop round 0 from class 0 (follows warm-up)
        c0=[x for i,x in enumerate(cls[0]) if i>0]
        g0b=statistics.median(c0) if c0 else float('nan')
        like=math.sqrt(g0b*g1)
        bs=[rounds[r]['base'][1] for r in sorted(rounds)]; cs=[rounds[r]['cand'][1] for r in sorted(rounds)]
        # same-predecessor samples: base at slot0 in rounds>0 where base was slot1 in previous -> 'after same'
        print(f"  {corp:8s} reported median {med:.4f} | base-first rounds med {g0:.4f} (w/o r0 {g0b:.4f}) | cand-first rounds med {g1:.4f} | like-for-like geo {like:.4f}  | base med {statistics.median(bs)/1e6:.3f} cand med {statistics.median(cs)/1e6:.3f}")
