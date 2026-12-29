# reduce.py FILE DRIVER [ARGS]: the smallest unit that clang and gcc run alike, or both refuse, and this driver doesn't
import subprocess,sys,tempfile,os
D=tempfile.mkdtemp(dir='/dev/shm'); import atexit,shutil; atexit.register(shutil.rmtree,D,True)
drv=sys.argv[2:]
def out(d,f):
    o=D+'/o.o'
    r=subprocess.run(d+['-std=gnu17','-w','-c',f,'-o',o],capture_output=True)
    if r.returncode: return 'NO'
    if subprocess.run(['clang',o,'-o',D+'/x'],capture_output=True).returncode: return 'LINK'
    try: return subprocess.run([D+'/x'],capture_output=True,timeout=5).stdout
    except Exception: return 'TIME'
s=open(sys.argv[1]).read()
def verdict(t):
    f=D+'/t.c'; open(f,'w').write(t); a=out(['clang'],f)
    if a in ('LINK','TIME') or a!=out(['gcc'],f): return None
    b=out(drv,f); return None if a==b else (a=='NO',b=='NO')
v=verdict(s); assert v is not None,'no difference'
ch=True
while ch:
    ch=False
    for sep in ('\n',';',',',' '):
        p=s.split(sep); n=max(1,len(p)//2)
        while n>=1:
            i=0
            while i<len(p):
                t=sep.join(p[:i]+p[i+n:])
                if len(t)<len(s) and verdict(t)==v: p=p[:i]+p[i+n:]; s=t; ch=True
                else: i+=n
            n//=2
print(v); print(s)
