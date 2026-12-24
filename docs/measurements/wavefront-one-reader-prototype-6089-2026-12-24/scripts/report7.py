import sys,statistics as st,collections,re
r=collections.defaultdict(list); m=collections.defaultdict(list); bad=0; h=collections.defaultdict(set)
for f in sys.argv[1:]:
    pad=re.search(r'p(\d+)\.',f.split('/')[-1]).group(1)
    for l in open(f):
        w=l.split()
        if not w or w[0] not in('run','miss'): continue
        if w[4]!='0': bad+=1; continue
        h[w[1],w[2]].add(w[-1]); (r if w[0]=='run' else m)[w[1],pad,w[2]].append([float(x) for x in w[5:-1]])
print('failed runs',bad,'| objects',{c:sorted({x for (d,a),s in h.items() if d==c and a!='old' for x in s}) for c in {k[0] for k in h}})
med=lambda rows,i: st.median(x[i] for x in rows)
pads=sorted({k[1] for k in r},key=int)
for c in ('sq','rad'):
    arms=[a for a in ('base','ctl','proto','end','nochk','nocode','old') if (c,pads[0],a) in r]
    if not arms: continue
    print(f"\n{'sqlite3.c' if c=='sq' else 'raddbg_main.c'}, {len(pads)} placement(s), medians of {len(r[c,pads[0],arms[0]])} runs, M cycles (K for misses)")
    print(f"{'build':8s} {'user':>8s} {'kernel':>7s} {'both':>8s} {'to base':>8s} {'%':>6s}  {'M insns':>8s} {'K bmiss':>8s} {'K L1I':>7s} {'K opc':>7s}   both, at each placement")
    val=lambda a,i,p: med(r[c,p,a],i); mean=lambda f: sum(f(p) for p in pads)/len(pads)
    b=mean(lambda p: st.median(x[0]+x[3] for x in r[c,p,'base']))
    for a in arms:
        both=[st.median(x[0]+x[3] for x in r[c,p,a]) for p in pads]; t=sum(both)/len(both)
        mi=[mean(lambda p: med(m[c,p,a],i)) if (c,pads[0],a) in m else 0 for i in (0,1)]
        print(f"{a:8s} {mean(lambda p: val(a,0,p))/1e6:8.2f} {mean(lambda p: val(a,3,p))/1e6:7.2f} {t/1e6:8.2f} {(t-b)/1e6:+8.2f} {100*(t-b)/b:+6.2f}  {mean(lambda p: val(a,1,p))/1e6:8.1f} {mean(lambda p: val(a,2,p))/1e3:8.0f} {mi[0]/1e3:7.0f} {mi[1]/1e3:7.0f}   {' '.join(f'{x/1e6:.2f}' for x in both)}")
