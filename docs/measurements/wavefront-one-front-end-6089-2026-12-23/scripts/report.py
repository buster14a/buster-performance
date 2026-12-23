import sys,statistics as st,collections
r=collections.defaultdict(list); m=collections.defaultdict(list); bad=0; h=set()
for l in open(sys.argv[1]):
    f=l.split()
    if not f or f[0] not in('run','miss'): continue
    if f[3]!='0': bad+=1; continue
    h.add(f[-1]); (r if f[0]=='run' else m)[f[1]].append([float(x) for x in f[4:-1]])
print('failed runs',bad,'objects',h); tok=547629
med=lambda rows,i: st.median(x[i] for x in rows)
print(f"{'arm':12s} runs  M cyc:u  M insns:u  K bmiss:u  M cyc:k   lowest and highest cyc:u")
for a in r: print(f"{a:12s} {len(r[a]):4d} {med(r[a],0)/1e6:8.2f} {med(r[a],1)/1e6:10.2f} {med(r[a],2)/1e3:10.1f} {med(r[a],3)/1e6:8.2f}   {min(x[0] for x in r[a])/1e6:.2f} to {max(x[0] for x in r[a])/1e6:.2f}")
for b in ('main','base'):
    d=[[med(r[f'{b}.{p}'],i)-med(r[f'{b}nf.{p}'],i) for i in range(4)] for p in('p0','p1')]
    for p,x in zip(('p0','p1'),d): print(f"{b} {p}: the first lowering is {x[0]/1e6:.2f} M cyc:u ({100*x[0]/med(r[f'{b}.{p}'],0):.1f}%), {x[1]/1e6:.2f} M insns ({x[1]/tok:.0f} a token), {x[2]/1e3:.0f} K mispredicts ({x[2]/tok:.2f} a token), IPC {x[1]/x[0]:.2f}, {x[3]/1e6:.2f} M cyc:k")
    print(f"{b}: mean {sum(x[0] for x in d)/2e6:.2f} M cyc:u, {sum(x[1] for x in d)/2e6:.2f} M insns, {sum(x[2] for x in d)/2e3:.0f} K mispredicts, {sum(x[3] for x in d)/2e6:.2f} M cyc:k")
if m:
    for a in m: print(f"{a:12s} L1I misses {med(m[a],0)/1e3:8.0f} K, op-cache misses {med(m[a],1)/1e3:8.0f} K")
