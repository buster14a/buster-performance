import subprocess,sys,bisect,collections
def load(exe,cnt):
    syms=sorted((int(l.split()[0],16),l.split()[2]) for l in subprocess.run(['nm',exe],capture_output=True,text=True).stdout.split('\n') if len(l.split())==3 and l.split()[1] in 'tT')
    ad=[s[0] for s in syms]; d=collections.Counter(); L=open(cnt).read().split('\n'); 
    for l in L[1:]:
        if l: a,n=l.split(); i=bisect.bisect(ad,int(a,16))-1; d[syms[i][1] if i>=0 else '?']+=int(n)
    return L[0],d
a=load(sys.argv[1],sys.argv[2]); b=load(sys.argv[3],sys.argv[4]); print(a[0],'|',b[0], 'delta',int(b[0].split()[1])-int(a[0].split()[1]), '%.3f%%'%(100*(int(b[0].split()[1])/int(a[0].split()[1])-1)))
for k in sorted(set(a[1])|set(b[1]),key=lambda k:-abs(b[1][k]-a[1][k]))[:int(sys.argv[5]) if len(sys.argv)>5 else 14]: print('%9d %9d %+8d %s'%(a[1][k],b[1][k],b[1][k]-a[1][k],k))
