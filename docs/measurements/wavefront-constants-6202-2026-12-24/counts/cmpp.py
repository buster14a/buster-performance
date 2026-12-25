import re
def L(f):
    r={};n=None
    for l in open(f):
        m=re.match(r'^  (\S.*):$',l)
        if m: n=re.sub(r'\.\d+$','',m[1].split(':')[-1].split(';')[-1]); continue
        m=re.match(r'\s+(?:Block counts|Function count): \[?(.*?)\]?$',l)
        if m and n and m[1].strip(): 
            for v in m[1].split(','): r.setdefault(n,[]).append(int(v))
    return r
a,b=L('/tmp/pb/rad.txt'),L('/tmp/ph/rad.txt'); S=lambda r,k:sum(r.get(k,[]))
K=sorted(set(a)|set(b),key=lambda k:-abs(S(a,k)-S(b,k)))
print('blocks',sum(map(sum,a.values())),sum(map(sum,b.values())))
for k in K[:40]: print(f'{k:44}{S(a,k):10}{S(b,k)-S(a,k):+10}  first {a.get(k,[0])[:3]} {b.get(k,[0])[:3]}')
