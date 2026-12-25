# pool.py DIRECTORY: each row's ratio over all its holds, by the estimate of buster's 3b016c3b1, and by hold.
import re,sys,math,glob,os
def load(f):
    t={}
    for l in open(f):
        m=re.match(r"sample round=(\d+) run=(\d+) wall_ns=(\d+)",l)
        if m: t.setdefault(int(m[1]),{})[int(m[2])]=math.log(int(m[3]))
    return [[sum(r[k*4+p] for p in range(4))/4 for k in range(3)] for r in t.values() if len(r)==12]
def ci(sets):
    n=len(sets[0]); g=n//5; h=n-2*g; mid=0; kept=[0]*n
    for v in sets:
        s=sorted(v); mid+=sum(s[g:n-g])/h/len(sets)
        for i,x in enumerate(v): kept[i]+=min(max(x,s[g]),s[n-g-1])/len(sets)
    mw=sum(kept)/n; se=1.96*math.sqrt(sum((x-mw)**2 for x in kept)/(n-1))*math.sqrt(n)/h
    return "%.4f [%.4f %.4f]"%tuple(math.exp(x) for x in(mid,mid-se,mid+se))
rows={}
for f in sorted(glob.glob(sys.argv[1]+"/*.raw")):
    b=os.path.basename(f)[:-4]
    if b.startswith("daemon"): continue
    rows.setdefault(b.rsplit("-",1)[0],[]).append(load(f))
for r,hs in rows.items():
    a=sum(hs,[])
    e=lambda a:ci([[x[1]-x[0] for x in a],[x[1]-x[2] for x in a]])
    print(r.ljust(22),len(a),e(a),"| holds",*[e(h)[:6] for h in hs],"| main again",ci([[x[2]-x[0] for x in a]]))
