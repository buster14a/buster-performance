#!/usr/bin/env python3
# arenapages.py DRIVER ARGS...: which 2 MB pages of each big anonymous mapping are resident before the first munmap (mmap calls from strace, residency from /proc/PID/pagemap)
import subprocess,sys,time,re,os,tempfile,struct
out=tempfile.mktemp(suffix='.o'); log=tempfile.mktemp()
p=subprocess.Popen(['strace','-f','-e','trace=mmap,munmap','-e','inject=munmap:delay_enter=250000','-o',log]+sys.argv[1:]+['-o',out])
best={}; t0=time.time()
def maps():
    M=[]
    for l in open(log,errors='replace'):
        m=re.search(r'mmap\(NULL, (\d+), PROT_READ\|PROT_WRITE, MAP_PRIVATE\|MAP_ANONYMOUS\S*, -1, 0\) = (0x[0-9a-f]+)',l)
        if m and int(m.group(1))>=8<<20: M.append((int(m.group(2),16),int(m.group(1))))
    return M
while p.poll() is None and time.time()-t0<40:
    try:
        for k in open('/proc/%d/task/%d/children'%(p.pid,p.pid)).read().split():
            with open('/proc/%s/pagemap'%k,'rb') as f:
                for b,n in maps():
                    r=[]
                    for a in range(b&~0x1fffff,b+n,2<<20):
                        if a<b: continue
                        f.seek((a>>12)*8); q=f.read(8)
                        if len(q)==8 and struct.unpack('<Q',q)[0]>>63: r.append((a-b)>>20)
                    if len(r)>len(best.get((b,n),[])): best[(b,n)]=r
    except (FileNotFoundError,ProcessLookupError,PermissionError,ValueError): pass
    time.sleep(.05)
for (b,n),r in best.items(): print('mapping of %7.1f MB: %3d pages of 2 MB resident, at MB %s'%(n/2**20,len(r),' '.join(map(str,r[:44]))))
for f in (out,log):
    if os.path.exists(f): os.remove(f)
