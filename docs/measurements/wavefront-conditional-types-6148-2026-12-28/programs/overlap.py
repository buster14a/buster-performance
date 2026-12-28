import re,sys,glob
from statistics import median
def load(f):
    d={}
    for l in open(f):
        if l.startswith('sample ') and 'state=self' in l:
            k=dict(x.split('=') for x in l.split()[1:])
            d.setdefault((k['label'],k['copy']),[]).append(int(k['wall_ns']))
    return d
arms={'main':['main','main-again'],'head':['head','head-again']}
def ratio(d,sm=0,sh=0,labels=None):
    def s(labs,sh):
        t=0
        for (l,c),v in d.items():
            if l in labs:
                v=sorted(v); m=len(v)//2; t+=v[max(0,min(len(v)-1,m+sh))]
        return t
    return s(arms['head'],sh)/s(arms['main'],sm)
print('%-16s %6s %7s %9s %9s %9s'%('cell','runs','>5%slow','ratio','worst-2','worst-4'))
for c in 'sqlite3','shell':
    for p in 0,528,1056,1584,2112,2640,3168,3696:
        d=load(f'p{p}-{c}.raw')
        n=sum(map(len,d.values())); sl=sum(sum(x>1.05*median(v) for x in v) for v in d.values())
        # worst: up to k of each copy's main runs were slowed by the load, head's by none
        print('%-16s %6d %7d %9.4f %9.4f %9.4f%s'%(f'p{p}-{c}',n,sl,ratio(d),ratio(d,-2),ratio(d,-4),'  <- load' if p in(528,1056,1584) else ''))
