# weights.py BASE OUT: each block's counted runs, for WF_PROTO_WEIGHTS, from BASE's callgrind runs (Lua's five scripts added up, each scaled to the same length)
import sys; S='/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0,S+'/step0')
from check import *
base,out=sys.argv[1:3]; os.makedirs(out,exist_ok=True); W={}
for prog in ['lua.arithmetic','lua.calls','lua.closures','lua.strings','lua.tables','st','rad','link']:
    exe,units,syms=load(base,prog); cost,jumps,total,*_=read_callgrind(base+'/cg.'+prog+'.1'); scale=1e9/total[0]
    for u in units:
        for f in u.fns:
            c=count_fn(f,exe,cost,jumps,K)
            if not c.ir[0]: continue
            w=W.setdefault((u.name,f.ordinal),[0.0]*f.nb)
            for b in f.order:
                n=c.seg[b][0] if c.seg[b] else sum(c.edge.get(e,(0,0))[1] for e in c.blk_in.get(b,[]))
                w[b]+=n*scale
units=sorted({u for u,_ in W})
for u in units:
    with open(out+'/'+u+'.weights','w') as h:
        for (n,o),w in sorted(W.items()):
            if n==u: h.write('F %d %d\n'%(o,len(w))+'\n'.join('%.4f'%(x+0.001) for x in w)+'\n')
print(len(W),'functions')
