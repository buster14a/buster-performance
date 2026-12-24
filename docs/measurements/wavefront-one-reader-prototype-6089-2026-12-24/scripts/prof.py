import re,sys
S=sys.argv[1]+'/'
def rd(f,n):
    d={}
    for l in open(S+f):
        m=re.match(r'\s*(\d+)\s+(\S+)',l)
        if m: d[m.group(2)]=int(m.group(1))*0.500009/n
    return d
A,B=(sys.argv[2:4]+['proto','ctl'])[:2] if len(sys.argv)>3 else ('proto','ctl')
for c,n in (('rad',12),('sq',20)):
    for e in ('instructions:u','cycles:u'):
        a=rd(f'prof.{c}.{A}.{e}.txt',n); b=rd(f'prof.{c}.{B}.{e}.txt',n); print('==',c,e,A,round(sum(a.values()),1),B,round(sum(b.values()),1))
        for k in sorted(set(a)|set(b),key=lambda k:-abs(a.get(k,0)-b.get(k,0)))[:16]: print(f'  {a.get(k,0)-b.get(k,0):+8.2f} M  {a.get(k,0):8.2f} {k}')
