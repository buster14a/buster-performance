import subprocess,collections,hashlib,os
W='/root/w'
def args(c): return [x.decode() for x in open(W+f'/args/{c}.flags','rb').read().split(b'\0')[:-1]],[x.decode() for x in open(W+f'/args/{c}.units','rb').read().split(b'\0')[:-1]]
lf,lu=args('lua33'); mf,mu=args('musl1336'); cf_,cu=args('ctest220'); sf,su=args('sqlite3')
C={'lua':(lf,[x for x in lu if x.endswith('lvm.c')]),'musl':(mf,[x for x in mu if x.endswith('unistd/read.c')]),'batch':(cf_,cu[40:60]),'sqlite':(sf,su)}
L=[('-n',k) for k in list(range(3,24))+[32,64]]+[('-s',k) for k in (8,16,32,64,96,128,192,256,512,1024)]+[('-v',k) for k in (50000,100000,200000,300000,330000,360000,400000,500000,700000,800000,900000,1200000)]+[('-f',k) for k in (0,1,4,64)]+[('-u',0)]
for b in ('mn12','u2'):
    R=collections.defaultdict(list)
    for c,(fl,u) in C.items():
        ref=None
        for o,k in [('-c',0)]+L:
            d='/dev/shm/sf/l'; subprocess.run(['rm','-rf',d]); os.makedirs(d); x=['-o',d+'/x.o'] if len(u)==1 else []
            q=subprocess.run(['bash','-c','ulimit %s %d 2>/dev/null; exec "$@"'%(o,k),'_',f'{W}/bin/{b}/buster-cc']+fl+['-c']+u+x,cwd=d,capture_output=True)
            h=hashlib.sha256(b''.join(f.encode()+open(d+'/'+f,'rb').read() for f in sorted(os.listdir(d)))).hexdigest()
            ref=ref or h; r='same' if q.returncode==0 and h==ref else 'OTHER' if q.returncode==0 else 'refused' if q.returncode in(1,2) else 'signal %d'%-q.returncode if q.returncode<0 else 'exit %d'%q.returncode
            R[c,o,r].append(k)
    for (c,o,r),v in sorted(R.items()):
        if o!='-c': print(b,c,o,r,v)
