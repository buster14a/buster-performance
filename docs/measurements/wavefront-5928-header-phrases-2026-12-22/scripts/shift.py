# shift.py A B: how far each function moved between two drivers, as runs of equal shift; functions whose size changed are listed.
import subprocess,sys
def syms(f):
    d={}
    for l in subprocess.run(['nm','-n','-S',f],capture_output=True,text=True).stdout.split('\n'):
        p=l.split()
        if len(p)==4 and p[2] in 'tT': d.setdefault(p[3],(int(p[0],16),int(p[1],16)))
    return d
a,b=syms(sys.argv[1]),syms(sys.argv[2]); o=sorted(b,key=lambda s:b[s][0]); prev=None; run=[]
def show():
    if run:
        s=run[0]; e=run[-1]; print('%#8x..%#8x  %4d functions %7d bytes  shift %s  %s .. %s'%(b[s][0],b[e][0]+b[e][1],len(run),b[e][0]+b[e][1]-b[s][0],'new' if prev is None else '%+d (%d mod 64, %d mod 4096)'%(prev,prev%64,prev%4096),s[:34],e[:34]))
for s in o:
    d=b[s][0]-a[s][0] if s in a else None
    if d!=prev or not run: show(); run=[]; prev=d
    run.append(s)
show()
print('changed size:',', '.join('%s %d->%d'%(s,a[s][1],b[s][1]) for s in o if s in a and a[s][1]!=b[s][1]))
