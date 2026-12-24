import re,sys,os
from statistics import median
def ratio(path):
    t={}
    for l in open(path):
        m=re.match(r'sample .*label=(\S+) .*state=self wall_ns=(\d+)',l)
        if m: t.setdefault(m[1],[]).append(int(m[2]))
    return median(t['head']+t['head-again'])/median(t['main']+t['main-again']), median(t['head'])/median(t['main'])
for d in sys.argv[1:]:
    c={}
    for f in sorted(os.listdir(d)):
        p,n=f[:-4].split('-'); c.setdefault(n,{})[int(p[1:])]=ratio(os.path.join(d,f))
    for n,v in c.items():
        for k in (0,1): print(n,['pooled','first'][k],' '.join('%d:%.4f'%(p,v[p][k]) for p in sorted(v)),'mean %.4f'%(sum(x[k] for x in v.values())/len(v)))
