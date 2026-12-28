import subprocess,re,bisect,sys
def L(b):
    t=[]
    for l in subprocess.run(['nm','-n',b],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==3 and p[1] in 'tTwWi': t.append((int(p[0],16),p[2]))
    A=[x[0] for x in t]; r={}
    for l in open(b+'.cnt'):
        a,c=l.split(); i=bisect.bisect_right(A,int(a,16))-1; k=re.sub(r'\.\d+$','',t[i][1]); r[k]=r.get(k,0)+int(c)
    return r
R=[L(b) for b in sys.argv[1:3]]; T=[sum(x.values()) for x in R]; print(sys.argv[1:3],'total',*T,'%+d %+.3f%%'%(T[1]-T[0],100*(T[1]/T[0]-1)))
K=set().union(*R)
for k in sorted(K,key=lambda k:-abs(R[1].get(k,0)-R[0].get(k,0)))[:int(sys.argv[3])]: print(f'  {k:42}{R[0].get(k,0):9d} {R[1].get(k,0)-R[0].get(k,0):+d}')
