import math,sys,glob,random
from collections import defaultdict
T={}
for f in [sys.argv[1]]:
    for l in open(f):
        p=l.rstrip('\n').split('\t'); T[(p[0],p[1],int(p[2]),int(p[3]))]=(int(p[9]),int(p[12]),int(p[15]),int(p[18]))
B=['st','arithmetic','calls','closures','strings','tables','bz','zl','rad','link']
N=dict(st='speedtest1',bz='bzip2',zl='zlib',rad='radbin',link='radlink')
K=sorted({k[2] for k in T}); R=sorted({k[3] for k in T})
print(f"layouts {K} rounds {len(R)} samples {len(T)}")
gm=lambda v: math.exp(sum(map(math.log,v))/len(v))
def med(v): v=sorted(v); n=len(v); return (v[n//2]+v[(n-1)//2])/2
def ratio(a,c,b,k,m): # median over rounds of paired ratio
    return med([T[a,b,k,r][m]/T[c,b,k,r][m] for r in R])
t95={8:2.365}
print("| program | joint / main cycles | layouts' range | joint / blind cycles | instructions joint/main | branches | misses |")
print("| --- | --- | --- | --- | --- | --- | --- |")
def ci(v):
    L=[math.log(x) for x in v]; m=sum(L)/len(L); s=(sum((x-m)**2 for x in L)/(len(L)-1))**.5 if len(L)>1 else 0
    return math.exp(m),2.365*s/len(L)**.5
def row(name,f):
    c=[f('joint','main',k,0) for k in K]; b=[f('joint','blind',k,0) for k in K]
    m,h=ci(c); mb,hb=ci(b)
    print(f"| {name} | {100*(m-1):+.1f}% ±{100*h:.1f} | {100*(min(c)-1):+.1f}% to {100*(max(c)-1):+.1f}% | {100*(mb-1):+.1f}% ±{100*hb:.1f} | "+" | ".join(f"{100*(gm([f('joint','main',k,i) for k in K])-1):+.1f}%" for i in (1,2,3))+" |")
for b in B: row(N.get(b,'Lua '+b), lambda x,y,k,m,b=b: ratio(x,y,b,k,m))
L=B[1:6]
P=[['st'],L,['bz'],['zl'],['rad'],['link']]
row('**Lua, five scripts**', lambda x,y,k,m: gm([ratio(x,y,b,k,m) for b in L]))
row('**six programs, equal weights**', lambda x,y,k,m: gm([gm([ratio(x,y,b,k,m) for b in p]) for p in P]))
