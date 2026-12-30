import sys,collections
def rd(p):
    d={}; f=None
    for l in open(p):
        w=l.split()
        if not w or l[0]=='|': continue
        if w[0]=='file': f=w[1]
        if w[0]=='in':
            for n in w[2:]: d[(f,n)]=w[1]
    return d
a,b=rd(sys.argv[1]),rd(sys.argv[2])
c=collections.Counter(); ex=collections.defaultdict(list)
for k in set(a)|set(b):
    if 'tests' in k[0]: continue
    x,y=a.get(k,'-'),b.get(k,'-')
    x,y=[('internal' if 'internal' in v else 'public' if v!='-' else 'none') for v in (x,y)]
    if x!=y: c[(x,y)]+=1; ex[(x,y)].append(k)
print(c)
for k in ex: print(k,ex[k][:14])
