import sys,collections,statistics as st
E=['wall_us','minflt','cycles_u','cycles_k','insns_u','insns_k']; F=['wall_us','minflt','cycles_u','bmiss_u','ic_fill_l2','itlb_walk']
D=collections.defaultdict(list)
for l in open(sys.argv[1]):
    w=l.split(); D[w[0],w[1]].append([int(w[2])/1e3]+[int(x) for x in w[3:]])
def tm(v): v=sorted(v); n=len(v)//5; return st.mean(v[n:len(v)-n])
names=sorted({k[0] for k in D}); arms=sorted({n.split('-')[0] for n in names}); ks=sorted({n.split('-')[1] for n in names})
for s,H in (('0',E),('1',F)):
    print('event set',s); T={(n,i):tm([r[i] for r in D[n,s]]) for n in names for i in range(6)}
    for i,h in enumerate(H):
        print('%-11s'%h,' '.join('%s %10.1f'%(a,st.mean(T[a+'-'+k,i] for k in ks)) for a in arms),end='')
        if i in(0,2,3): print('  |',' ; '.join(a+' '+' '.join('%.0f'%(T[a+'-'+k,i]) for k in ks) for a in arms),end='')
        print()
