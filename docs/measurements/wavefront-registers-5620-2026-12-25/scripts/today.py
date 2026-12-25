# today.py DIR PROGRAM...: what K-RA's own operations cost today, by cause
import sys; S='/tmp/claude-0/s/038137940478/scratchpad'; sys.path.insert(0,S+'/step0')
from check import *
P={K[x]:x for x in K}
FOLD=0x40; FRAME=0x08; HASMEM=0x02; RIPM=0x04
rows=collections.OrderedDict(); progs=[]
def main(d,progs,only=None):
    T={}
    for prog in progs:
        exe,units,syms=load(d,prog); cost,jumps,total,objs,nm,calls=read_callgrind(d+'/cg.'+prog+'.1')
        t=collections.defaultdict(lambda:[0,0,0]); cov=[0,0,0]; worst=collections.Counter(); sw=[]
        for u in units:
            for f in u.fns:
                if only and f.name!=only: continue
                c=count_fn(f,exe,cost,jumps,K)
                if not c.ir[0]: continue
                for k in range(3): cov[k]+=c.ir[k]
                for o,p in zip(f.ops,c.per):
                    if not p[0]: continue
                    key=None
                    if o.kind=='x' and o.at==3: key='push and pop'
                    elif o.cause:
                        key=CAUSE[o.cause]
                        if o.cause in (RELOAD,STORE):
                            hz=f.vals.get(o.val,(0,))[0]; key+=', '+('alive over a call' if hz&1 else 'pressure')
                    if key:
                        for k in range(3): t[key][k]+=p[k]
                        worst[(f.name,key)]+=p[0]
                    elif o.kind=='p' and o.flags&FOLD:
                        hz=f.vals.get(o.val,(0,))[0]; key='folded reload, '+('alive over a call' if hz&1 else 'pressure'); t[key][1]+=p[0]; worst[(f.name,key)]+=0
                    elif o.kind=='p' and o.vop==K['WF_MOP2_ARG_MOV'] and p[1]: t['argument read from a slot'][1]+=p[1]
                    elif o.kind=='p' and o.vop>=0 and (o.flags&(FRAME|HASMEM))==(FRAME|HASMEM):
                        for k in range(3): t['an object in memory'][k]+=p[k]
                for b,(off,depth,term,so,sc) in f.blocks.items():
                    pass
        T[prog]=(total,cov,t,worst)
    return T
if __name__=='__main__':
    d=sys.argv[1]; progs=sys.argv[2:]; only=None
    if '--fn' in progs: i=progs.index('--fn'); only=progs[i+1]; progs=progs[:i]+progs[i+2:]
    T=main(d,progs,only); keys=[]
    for p in progs:
        for k in T[p][2]:
            if k not in keys: keys.append(k)
    print('%-36s'%('% of all instructions: instr/load/store'),*['%-19s'%p for p in progs])
    print('%-36s'%'covered',*['%6.2f %5.2f %5.2f  '%tuple(100*T[p][1][k]/T[p][0][0] for k in range(3)) for p in progs])
    for k in sorted(keys,key=lambda k:-sum(T[p][2][k][0]/T[p][0][0] for p in progs)):
        print('%-36s'%k,*['%6.2f %5.2f %5.2f  '%tuple(100*T[p][2][k][j]/T[p][0][0] for j in range(3)) for p in progs])
    for p in progs: print(p,[(a,b,'%.2f'%(100*n/T[p][0][0])) for (a,b),n in T[p][3].most_common(9)])
