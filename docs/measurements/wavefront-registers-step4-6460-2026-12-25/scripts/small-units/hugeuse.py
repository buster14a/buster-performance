# hugeuse.py NAME lua|ctest|musl|FILE: for each 2 MiB page that a run gets as a huge one, how many of its 512 small pages the same run touches without huge pages
import subprocess,os,re,sys,struct,glob,signal,ctypes
S='/tmp/claude-0/s/038137940478/scratchpad/step4/'; I=S+'../wf-inputs'; n=sys.argv[1]; c=sys.argv[2]
sys.path.insert(0,S); from units import units
a={'lua':['-O2','-w','-std=gnu99','-DLUA_COMPAT_5_3','-DLUA_USE_LINUX','-c']+[f for f in sorted(glob.glob(I+'/lua/src/*.c')) if not f.endswith('luac.c')],'ctest':['-O2','-w','-c']+sorted(glob.glob(I+'/c-testsuite/tests/single-exec/*.c'))}.get(c)
cwd='/dev/shm/do0'
if a is None:
    u=[x for x in units() if x[0]==c]; a=['-O2']+u[0][2]+['-c']+[x[3] for x in u]; cwd=u[0][1] if c!='musl' else '/dev/shm/do0'
libc=ctypes.CDLL(None)
def run(off):
    os.makedirs('/dev/shm/do0',exist_ok=True)
    p=subprocess.Popen(['setarch','-R','/dev/shm/drv-%s/build/drv'%n]+a,cwd=cwd,preexec_fn=(lambda: libc.prctl(41,1,0,0,0)) if off else None); os.waitpid(p.pid,os.WUNTRACED)
    M=[]
    for l in open('/proc/%d/smaps'%p.pid):
        m=re.match(r'([0-9a-f]+)-([0-9a-f]+) (\S+) \S+ \S+ \S+\s*(.*)',l)
        if m: M.append([int(m[1],16),int(m[2],16),m[3],m[4],{}]); continue
        k=l.split()
        if len(k)==3 and k[2]=='kB': M[-1][4][k[0][:-1]]=int(k[1])
    f=open('/proc/%d/pagemap'%p.pid,'rb'); T={}
    for x,y,r,nm,d in M:
        if nm or d.get('Rss',0)==0: continue
        f.seek(x//4096*8); b=f.read((y-x)//4096*8); v=struct.unpack('<%dQ'%(len(b)//8),b)
        for k,q in enumerate(v):
            if q>>63: T.setdefault((x+k*4096)>>21,[]).append(((x+k*4096)>>12)&511)
    os.kill(p.pid,signal.SIGKILL); p.wait(); return M,T
M,T=run(False); N,U=run(True); tot=0
for h in sorted(T):
    if len(T[h])==512:
        t=U.get(h,[]); R=[]; k=0
        while k<len(t):
            j=k
            while j+1<len(t) and t[j+1]==t[j]+1: j+=1
            R.append('%d-%d'%(t[k],t[j])); k=j+1
        tot+=1; own=[('%x+%dM of %dM'%(m[0],((h<<21)-m[0])>>20,(m[1]-m[0])>>20)) for m in M if m[0]<=h<<21<m[1]]
        print('%s: %3d of 512 touched: %s'%(own[0] if own else '?',len(t),' '.join(R[:14])+(' ...' if len(R)>14 else '')))
print('huge pages %d; small pages %d with them, %d without'%(tot,sum(len(v) for v in T.values() if len(v)<512),sum(len(v) for v in U.values())))
