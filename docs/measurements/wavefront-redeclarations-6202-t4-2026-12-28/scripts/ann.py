import subprocess,collections,sys
b,arm,f,want,runs=sys.argv[1:6]
sy=subprocess.run(['nm','-nS',b],capture_output=True,text=True).stdout.split('\n')
a=[x.split() for x in sy if x.endswith(' '+want)][0]; lo=int(a[0],16); hi=lo+int(a[1],16)
c=collections.Counter()
for l in open(f):
    x=l.split()
    if x[0]==arm:
        ip=int(x[1],16)
        if lo<=ip<hi: c[ip]+=int(x[2])
d=subprocess.run(['objdump','-d','--no-show-raw-insn','--start-address=%d'%lo,'--stop-address=%d'%hi,b],capture_output=True,text=True).stdout.split('\n')
for l in d:
    p=l.strip().split(':')
    try: ip=int(p[0],16)
    except: continue
    v=c[ip]*200.003/int(runs)
    if v>=float(sys.argv[6]): print('%6.2f %s'%(v,l[:100]))
