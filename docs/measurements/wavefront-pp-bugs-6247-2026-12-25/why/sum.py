import subprocess,sys,bisect,collections
def load(b,f):
    s=[]
    for l in subprocess.run(['nm','-n',b],capture_output=True,text=True).stdout.split('\n'):
        t=l.split()
        if len(t)==3 and t[1] in 'tTwW': s.append((int(t[0],16),t[2]))
    a=[x[0] for x in s]; c=collections.Counter()
    for l in open(f):
        x,n=l.split(); k=bisect.bisect_right(a,int(x,16))-1; c[s[k][1]]+=int(n)
    return c
A=load(sys.argv[1],sys.argv[2]); B=load(sys.argv[3],sys.argv[4])
print('total',sum(A.values()),sum(B.values()),'%.3f%%'%(100*(sum(B.values())/sum(A.values())-1)))
for f in sorted(set(A)|set(B),key=lambda f:-abs(B[f]-A[f]))[:int(sys.argv[5]) if len(sys.argv)>5 else 25]: print('%8d %8d %8d %s'%(B[f]-A[f],A[f],B[f],f))
