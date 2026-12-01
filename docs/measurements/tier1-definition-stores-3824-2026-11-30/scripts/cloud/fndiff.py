import sys
from collections import Counter
# fndiff.py BASE HEAD FILE: per-function changes of all instructions and of each tag
def load(f):
    c=Counter(); t=Counter()
    for ln in open(f):
        l=ln.rstrip('\n').split('\t')
        if len(l)==4 and not l[0].startswith('#'): c[l[0]]+=int(l[3]); t[l[0],l[1]]+=int(l[3])
    return c,t
b,bt=load(sys.argv[1]); h,ht=load(sys.argv[2])
rows=[]
for f in set(b)|set(h):
    d=h[f]-b[f]
    tags={k:ht[f,k]-bt[f,k] for k in 'ehxTtUuSLCRanf'}
    if d or any(tags.values()): rows.append((d,f,tags))
rows.sort(key=lambda r:r[0])
for d,f,tags in rows:
    print('%10d %-32s %s'%(d,f,' '.join('%s%+d'%(k,v) for k,v in tags.items() if v)))
