import subprocess,sys
def s(f):
    d={}
    for l in subprocess.run(['nm','-S','-n',f],capture_output=True,text=True).stdout.split('\n'):
        x=l.split()
        if len(x)==4 and x[2] in 'tT': d.setdefault(x[3],[int(x[0],16),0]); d[x[3]][1]+=int(x[1],16)
    return d
a,b=s(sys.argv[1]),s(sys.argv[2])
D=sorted(((b[k][1]-a[k][1],k,a[k][0],a[k][1],b[k][0],b[k][1]) for k in a if k in b and a[k][1]!=b[k][1]),key=lambda x:x[2])
for x in D: print('%+6d %-44s %x (%d) -> %x (%d)'%x)
print('new:',[(k,b[k][1],hex(b[k][0])) for k in b if k not in a]); print('gone:',[(k,a[k][1]) for k in a if k not in b])
