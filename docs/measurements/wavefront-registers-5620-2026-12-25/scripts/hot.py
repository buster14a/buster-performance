# hot.py DIR PROGRAM FUNCTION [LEAST]: the blocks of FUNCTION that ran, in their order, with what each operation is for
import sys; S='/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0,S+'/step0')
from check import *
d,prog,name=sys.argv[1:4]; least=int(sys.argv[4]) if len(sys.argv)>4 else 1
exe,units,syms=load(d,prog); cost,jumps,total,*_=read_callgrind(d+'/cg.'+prog+'.1')
for u in units:
    for f in u.fns:
        if f.name==name:
            c=count_fn(f,exe,cost,jumps,K); print(name,'runs',c.runs,'saved',hex(f.saved),'slots',f.slots); last=None
            for o,p in zip(f.ops,c.per):
                for a,x,r,w in o.text:
                    n=cost.get((exe,f.base+a),(0,))[0]
                    if n>=least:
                        if o.where!=last: print('  -- %s'%('entry' if o.where<0 else 'b%d'%o.where if o.where<f.nb else 'edge')); last=o.where
                        print('   %9d %-8s %s'%(n,'push/pop' if o.kind=='x' and o.at==3 else CAUSE[o.cause][:8] if o.cause else 'fold' if o.flags&0x40 else '',x[:64]))
