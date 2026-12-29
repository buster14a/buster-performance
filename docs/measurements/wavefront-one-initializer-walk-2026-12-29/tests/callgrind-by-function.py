# cg.py UNIT A B [N]: instructions by function of two v3 builds on pf9/UNIT.i, by callgrind
import subprocess,sys,re,bisect
S='/tmp/claude-0/s/848741719886/scratchpad/'; u,A,B=sys.argv[1:4]; N=int(sys.argv[4]) if len(sys.argv)>4 else 30
P=[(d,subprocess.Popen(['valgrind','--tool=callgrind','--callgrind-out-file=/dev/shm/cg.%s.%s'%(u,d),S+d+'/buster-cc','-w','-c',S+'pf9/%s.i'%u,'-o','/dev/shm/cg.%s.%s.o'%(u,d)],stderr=subprocess.PIPE,text=True)) for d in (A,B)]
R={}
for d,p in P:
    e=p.communicate()[1]; tot=int(re.search(r'refs:\s+([\d,]+)',e).group(1).replace(',',''))
    if 'unhandled' in e: print(d,'stopped early')
    sy=sorted((int(l.split()[0],16),l.split()[2]) for l in subprocess.run(['nm',S+d+'/buster-cc'],capture_output=True,text=True).stdout.split('\n') if len(l.split())==3 and l.split()[1] in 'tTwW'); ad=[x[0] for x in sy]
    out=subprocess.run(['callgrind_annotate','--threshold=100','/dev/shm/cg.%s.%s'%(u,d)],capture_output=True,text=True).stdout; F={}
    for l in out.split('\n'):
        m=re.match(r'\s*([\d,]+) \(.*?\)\s+(\S+?):(\S+)',l)
        if not m: continue
        n=m.group(3).split("'")[0]
        if n.startswith('0x'):
            i=bisect.bisect_right(ad,int(n,16))-1; n=sy[i][1] if i>=0 else n
        F[n]=F.get(n,0)+int(m.group(1).replace(',',''))
    R[d]=(tot,F)
a,b=R[A],R[B]; print('%s: %d -> %d, %+d, %.4f'%(u,a[0],b[0],b[0]-a[0],b[0]/a[0])); ks=sorted(set(a[1])|set(b[1]),key=lambda k:-abs(b[1].get(k,0)-a[1].get(k,0)))
for k in ks[:N]: print('  %-48s %10d %10d %+9d'%(k,a[1].get(k,0),b[1].get(k,0),b[1].get(k,0)-a[1].get(k,0)))
subprocess.run('rm -f /dev/shm/cg.%s.*'%u,shell=True)
