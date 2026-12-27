import subprocess,sys,bisect,collections
def load(binary,counts):
    syms=[]
    for l in subprocess.check_output(['nm','-n',binary],text=True).splitlines():
        f=l.split()
        if len(f)==3 and f[1] in 'tT': syms.append((int(f[0],16),f[2]))
    a=[s[0] for s in syms]; c=collections.Counter()
    for l in open(counts):
        x,n=l.split(); i=bisect.bisect_right(a,int(x,16))-1; c[syms[i][1]]+=int(n)
    return c
units=int(sys.argv[5]); b=load(sys.argv[1],sys.argv[2]); h=load(sys.argv[3],sys.argv[4])
print('total', sum(b.values()), sum(h.values()), 'a unit %+.1f'%((sum(h.values())-sum(b.values()))/units))
for k in sorted(set(b)|set(h),key=lambda k:-abs(h[k]-b[k]))[:22]:
    if h[k]!=b[k]: print('%-44s %9d %9d  %+7.1f a unit'%(k,b[k],h[k],(h[k]-b[k])/units))
