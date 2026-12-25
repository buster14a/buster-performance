# sum.py BASE VERSION...: the preview's instructions against BASE's, in % of today's run, by program and for Lua as a whole
import sys; S='/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0,S+'/step0')
from price import *
def tot(d,p):
    for l in open(d+'/cg.'+p+'.1'):
        if l.startswith('totals:'): return [int(x) for x in l.split()[1:4]]
P=['lua.arithmetic','lua.calls','lua.closures','lua.strings','lua.tables','st','rad','link']
def main(base,vers,progs=P):
    T={}
    for prog in progs:
        exe,units,syms=load(base,prog); cost,jumps,total,*_=read_callgrind(base+'/cg.'+prog+'.1'); today=tot('today',prog)
        for u in units:
            for f in u.fns: f.c=count_fn(f,exe,cost,jumps,K); prepare(f,f.c)
        un=[(u,{f.name+str(f.ordinal):f for f in u.fns}) for u in units]
        for v in vers:
            t=[0,0,0]; b=[0,0,0]; sw=0
            for u in units:
                for g,f in zip(read_dump(v+'/'+u.name+'.dump',v+'/'+u.name+'.o'),u.fns):
                    assert g.name==f.name and g.nb==f.nb and g.ne==f.ne
                    if f.c.ir[0]:
                        x,o=price(g,f,f.c,collections.defaultdict(lambda:[0,0,0])); y=f.c.ir; sw+=o
                        for k in range(3): t[k]+=x[k]; b[k]+=y[k]
            T[(v,prog)]=([total[k]+t[k]-b[k] for k in range(3)],today,sw)
    print('%-14s'%'% of today',*['%8s'%p.replace('lua.','')[:8] for p in progs],'%8s'%'Lua')
    for v in vers:
        r=['%+7.2f%%'%(100*(T[(v,p)][0][0]/T[(v,p)][1][0]-1)) for p in progs]; lua=[p for p in progs if p.startswith('lua')]
        l=100*(sum(T[(v,p)][0][0] for p in lua)/sum(T[(v,p)][1][0] for p in lua)-1) if lua else 0
        print('%-14s'%os.path.basename(v),*r,'%+7.2f%%'%l,'' if not any(T[(v,p)][2] for p in progs) else 'switches in another form: %s'%{p:T[(v,p)][2] for p in progs if T[(v,p)][2]})
    return T
if __name__=='__main__': main(sys.argv[1],sys.argv[2:])
