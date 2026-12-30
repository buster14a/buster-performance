#!/usr/bin/env python3
# ratio.py FILE BASE ARM...: medians of the rounds' ratios ARM/BASE of the time, with a 90% interval, by row
import sys,collections,math,statistics as s,random
R=collections.OrderedDict(); random.seed(1)
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)==11: R.setdefault(p[0],{}).setdefault(int(p[1]),{})[p[2]]=float(p[4])
for row,v in R.items():
    o=[]
    for a in sys.argv[3:]:
        q=[math.log(r[a]/r[sys.argv[2]]) for r in v.values() if a in r and sys.argv[2] in r]; b=sorted(s.median(random.choices(q,k=len(q))) for _ in range(1000)); o.append('%s/%s %.4f (%.4f to %.4f)'%(a,sys.argv[2],math.exp(s.median(q)),math.exp(b[50]),math.exp(b[949])))
    print('%-12s %d rounds  '%(row,len(q))+'  '.join(o))
