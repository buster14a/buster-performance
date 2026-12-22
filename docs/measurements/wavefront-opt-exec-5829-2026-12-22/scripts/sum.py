import sys,collections,statistics as st
D=collections.defaultdict(list)
for l in open(sys.argv[1]):
    f=l.split()
    if len(f)<8 or not f[1].isdigit(): continue
    p,o,a,r,c,i,b,s=f[:8]
    assert s=='0',l
    D[(p,a,o)].append((int(c),int(i),int(b)))
arms=[]
for k in D:
    if k[1] not in arms: arms.append(k[1])
arms.sort(key=lambda a:['o0','opt','fold','cl0','cl2'].index(a) if a in ['o0','opt','fold','cl0','cl2'] else 9)
progs=['st','arithmetic','calls','closures','strings','tables']
def m(p,a,j,o=None): return st.median([st.median([x[j] for x in D[(p,a,q)]]) for q in ('0','1','2')]) if o is None else st.median([x[j] for x in D[(p,a,o)]])
for p in progs:
    print(p.ljust(11),'  '.join(f"{a}: {m(p,a,0)/1e6:8.1f}Mc ({m(p,a,0)/m(p,arms[0],0):.3f}) {m(p,a,1)/1e6:8.1f}Mi {m(p,a,2)/1e3:7.0f}k" for a in arms))
for j,n in ((0,'cycles'),(1,'insns'),(2,'miss')):
    print('lua sum',n,'  '.join(f"{a}: {sum(m(p,a,j) for p in progs[1:])/1e6:8.1f}M ({sum(m(p,a,j) for p in progs[1:])/sum(m(p,arms[0],j) for p in progs[1:]):.3f})" for a in arms))
print('orders st', '  '.join(f"{a}: "+' '.join(f"{m('st',a,0,o)/1e6:.0f}" for o in '012') for a in arms))
