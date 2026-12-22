import subprocess,sys
def g(p):
    d={}
    for l in subprocess.run(['nm','-S','--defined-only',p],capture_output=True,text=True).stdout.split('\n'):
        f=l.split()
        if len(f)==4 and f[2] in 'tT': d[f[3]]=(int(f[1],16),f[0][-6:])
    return d
a,b=g(sys.argv[1]),g(sys.argv[2])
for k in sorted(set(a)|set(b)):
    x,y=a.get(k,(0,''))[0],b.get(k,(0,''))[0]
    if x!=y: print(k,x,'->',y,y-x,b.get(k,(0,''))[1])
