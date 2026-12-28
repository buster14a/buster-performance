import subprocess,re,bisect,sys
def L(b,c):
    t=[]
    for l in subprocess.run(['nm','-n',b],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==3 and p[1] in 'tTwWi': t.append((int(p[0],16),p[2]))
    A=[x[0] for x in t]; r={}
    for l in open(c):
        a,n=l.split(); i=bisect.bisect_right(A,int(a,16))-1; k=re.sub(r'\.\d+$','',t[i][1]); r[k]=r.get(k,0)+int(n)
    return r
u=sys.argv[1]; B=sys.argv[2:]; R=[L('../bin/cc-'+b,f'{u}.{b}.cnt') for b in B]; print(u,'total',*(sum(x.values()) for x in R))
K=set().union(*R)
for k in sorted(K,key=lambda k:-max(abs(x.get(k,0)-R[0].get(k,0)) for x in R))[:22]: print(f'{k:46}',R[0].get(k,0),*(f'{x.get(k,0)-R[0].get(k,0):+d}' for x in R[1:]))
