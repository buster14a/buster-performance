import math,sys
from collections import defaultdict
c=defaultdict(dict)
for l in open(sys.argv[1]):
    f=l.split()
    if len(f)==6: c[int(f[0]),int(f[1])][f[2]]=[int(x) for x in f[3:]]
T={3:3.182,99:1.984}
def iv(a,b,k):
    by=defaultdict(list)
    for (p,r),d in c.items(): by[p].append(math.log(d[a][k]/d[b][k]))
    def t(v): m=sum(v)/len(v); return m,T[len(v)-1]*math.sqrt(sum((x-m)**2 for x in v)/(len(v)-1)/len(v))
    m,h=t([x for v in by.values() for x in v]); _,g=t([sum(v)/len(v) for v in by.values()]); h=max(h,g); return '%.4f [%.4f, %.4f]'%(math.exp(m),math.exp(m-h),math.exp(m+h))
for a in ('fix6100','fix6124','again'): print('%-8s cycles %s  instructions %s  mispredicts %s'%(a,iv(a,'main',0),iv(a,'main',1),iv(a,'main',2)))
print('main: %.2f M cycles, %.2f M instructions'%tuple(sum(d['main'][k] for d in c.values())/len(c)/1e6 for k in(0,1)))
