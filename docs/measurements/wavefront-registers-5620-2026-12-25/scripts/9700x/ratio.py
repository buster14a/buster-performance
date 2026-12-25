# ratio.py FILE...: each arm's median user cycles (and user + kernel) against arm T's, by program, over all placements given
import sys, collections, statistics as st
D=collections.defaultdict(list); arms=[]
for fi,f in enumerate(sys.argv[1:]):
    for l in open(f):
        p=l.split()
        if not p or p[0]=='#': continue
        prog,a,r,s=p[:4]; assert s=='0',l
        if a not in arms: arms.append(a)
        if int(r)>0: D[(prog,a,fi)].append(tuple(map(int,p[4:8]))+(p[8],))
progs=sorted({k[0] for k in D}); nf=len(sys.argv)-1
def med(prog,a,k,fi): return st.median(x[k] if k!=9 else x[0]+x[1] for x in D[(prog,a,fi)])
print('%-14s %9s'%('user cycles','T, M'),*['%8s'%a for a in arms if a!='T'],'   (each placement)')
lua=[p for p in progs if p.startswith('lua')]
for k,name in ((0,'user cycles'),(2,'instructions'),(3,'mispredicts')):
    if k: print(name)
    for p in progs+['Lua, all five']:
        ps=lua if p.startswith('Lua') else [p]; base=[sum(med(q,'T',k,fi) for q in ps) for fi in range(nf)]; row=[]
        for a in arms:
            if a=='T': continue
            r=[sum(med(q,a,k,fi) for q in ps)/base[fi]-1 for fi in range(nf)]; row.append((sum(r)/nf,r))
        print('%-14s %9.1f'%(p,sum(base)/nf/1e6),*['%+7.2f%%'%(100*m) for m,_ in row],'' if nf==1 or k else '  '+' | '.join(' '.join('%+.1f'%(100*x) for x in r) for _,r in row))
out=collections.defaultdict(set)
for (p,a,fi),v in D.items(): out[p].update(x[4] for x in v)
print('outputs the same:',all(len(v)==1 for p,v in out.items() if p not in('link',)),{p:len(v) for p,v in out.items() if len(v)>1})
