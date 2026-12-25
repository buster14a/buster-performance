# copies.py BASE VERSION PROGRAM...: the copies in front of two-address operations, by the operation that follows
import sys; S='/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0,S+'/step0')
from price import *
rev={v:k[8:] for k,v in K.items() if k.startswith('WF_MOP2')}
base,ver=sys.argv[1:3]
for prog in sys.argv[3:]:
    exe,units,syms=load(base,prog); cost,jumps,total,*_=read_callgrind(base+'/cg.'+prog+'.1'); t=collections.Counter(); al=0; ex={}
    for u in units:
        for g,f in zip(read_dump(ver+'/'+u.name+'.dump',ver+'/'+u.name+'.o'),u.fns):
            c=count_fn(f,exe,cost,jumps,K)
            if not c.ir[0]: continue
            calls=collections.Counter()
            for i,o in enumerate(g.ops):
                w=o.where
                if not 0<=w<g.nb or not o.n: continue
                seg=c.seg[w]; k=min(calls[w],len(seg)-1); n=(seg[k] or 0) if seg else 0
                if o.op in c.CALLS: calls[w]+=1
                if o.cause==TWO:
                    j=i+1
                    while j<len(g.ops) and not g.ops[j].n: j+=1
                    q=g.ops[j]; text=q.text[-1][1].split()[0]; key=rev.get(q.vop,q.vop); t[key]+=n; ex.setdefault(key,(o.text[0][1],q.text[-1][1]))
    s=sum(t.values()); print('%-15s %.2f%%'%(prog,100*s/total[0]),[(k,'%.2f'%(100*n/total[0]),ex[k]) for k,n in t.most_common(7)])
