# vals.py BASE PROGRAM VERSION FUNCTION: which values still cost loads and stores there, by today's block counts
import sys; S='/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0,S+'/step0')
from price import *
base,prog,ver,name=sys.argv[1:5]
exe,units,syms=load(base,prog); cost,jumps,total,*_=read_callgrind(base+'/cg.'+prog+'.1')
for u in units:
    fs=read_dump(ver+'/'+u.name+'.dump',ver+'/'+u.name+'.o')
    for g,f in zip(fs,u.fns):
        if f.name!=name: continue
        c=count_fn(f,exe,cost,jumps,K); t=collections.defaultdict(lambda:collections.Counter()); calls=collections.Counter(); regs={}
        where=collections.defaultdict(collections.Counter)
        for o in g.ops:
            if not o.n: continue
            w=o.where
            if w==-1: n=c.runs
            elif w<g.nb:
                seg=c.seg[w]; k=min(calls[w],len(seg)-1); n=seg[k] if seg and seg[k] is not None else 0
            else: e=w-g.nb; e-=g.ne if e>=g.ne else 0; n=c.edge.get(e,(0,0))[1]
            if o.cause or o.flags&0x40:
                key=CAUSE[o.cause] if o.cause else 'folded'
                if o.cause not in (TWO,FIXED,RESULT,BORROW,EDGE): t[o.val][key]+=n*(o.n if o.cause else 1); where[o.val][(w,key)]+=n
            if 0<=w<g.nb and o.op in c.CALLS: calls[w]+=1
        nh=sum(1 for v in t if v>=0)
        print(name,'blocks',g.nb,'runs',c.runs,'instructions %.2f%% of the program'%(100*c.ir[0]/total[0]),'saved registers',hex(g.saved),'slots',g.slots)
        for v,x in sorted(t.items(),key=lambda a:-sum(a[1].values()))[:int(sys.argv[5]) if len(sys.argv)>5 else 14]:
            print('  value %6d %-10s'%(v,'hz %d ty %d op %d'%g.vals[v] if v in g.vals else 'register'),{k:'%.3f%%'%(100*n/total[0]) for k,n in x.most_common()},[(a[0],a[1][:6],n) for a,n in where[v].most_common(3)])
