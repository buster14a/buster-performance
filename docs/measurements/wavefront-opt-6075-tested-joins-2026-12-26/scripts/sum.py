# sum.py A B...: instructions of each function in A.cnt, and the difference in the others, by the symbols of opt-A...
import subprocess,re,bisect,sys
T='/tmp/claude-0/s/038137940478/scratchpad/c75/'
def L(b):
    t=[]
    for l in subprocess.run(['nm','-n',T+'opt-'+b.split('.')[0]],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==3 and p[1] in 'tTwWi': t.append((int(p[0],16),p[2]))
    A=[x[0] for x in t]; r={}
    for l in open(T+'st/'+b+'.cnt'):
        a,c=l.split(); i=bisect.bisect_right(A,int(a,16))-1; k=re.sub(r'\.\d+$','',t[i][1]); r[k]=r.get(k,0)+int(c)
    return r
B=sys.argv[1:]; R=[L(b) for b in B]; print('total',*(sum(x.values()) for x in R),*('%+.2f%%'%(100*(sum(x.values())/sum(R[0].values())-1)) for x in R[1:]))
K=set().union(*R)
for k in sorted(K,key=lambda k:-max(abs(x.get(k,0)-R[0].get(k,0)) for x in R))[:26]: print(f'{k:44}',R[0].get(k,0),*(f'{x.get(k,0)-R[0].get(k,0):+d}' for x in R[1:]))
