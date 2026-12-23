import subprocess,re,bisect,sys
def L(b,S):
    t=[]; 
    for l in subprocess.run(['nm','-n',f'{S}/{b}/buster-wf-cc'],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==3 and p[1] in 'tTwWi': t.append((int(p[0],16),p[2]))
    A=[x[0] for x in t]; r={}
    for l in open(b+'.cnt'):
        a,c=l.split(); i=bisect.bisect_right(A,int(a,16))-1; k=re.sub(r'\.\d+$','',t[i][1]); r[k]=r.get(k,0)+int(c)
    return r
B=sys.argv[2:]; R=[L(b,sys.argv[1]) for b in B]; print('total',*(sum(x.values()) for x in R))
K=set().union(*R)
for k in sorted(K,key=lambda k:-max(abs(x.get(k,0)-R[0].get(k,0)) for x in R))[:16]: print(f'{k:42}',R[0].get(k,0),*(f'{x.get(k,0)-R[0].get(k,0):+d}' for x in R[1:]))
