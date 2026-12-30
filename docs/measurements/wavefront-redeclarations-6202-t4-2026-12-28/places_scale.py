# places_scale.py BINDIR...: units whose late bodies declare names of the file, with N of everything, and N definitions with an empty list
import subprocess,sys,time
def forms(n):
    r=range(n)
    yield 'no place',''.join('int x%d; int p%d(int); static inline int f%d(void) { extern int x%d; return x%d; }\n'%(i,i,i,i,i) for i in r)+'int m(void) { return 0'+''.join(' + f%d()'%i for i in r)+'; }\n'
    yield 'arrays',''.join('static inline int f%d(void) { extern int x%d[3]; return x%d[1]; } int x%d[] = { 1, 2, 3 };\n'%(i,i,i,i) for i in r)+'int m(void) { return 0'+''.join(' + f%d()'%i for i in r)+'; }\n'
    yield 'queued',''.join('int f%d(void) { extern int x%d[4]; return x%d[1]; } int x%d[] = { 1, 2, 3 };\n'%(i,i,i,i) for i in r)
    yield 'empty',''.join('int f%d() { return 1; }\n'%i for i in r)
    yield 'mixed',''.join('int p%d(int); int f%d() { return 1; }\n'%(i,i) for i in range(n//2))
for d in (['buster-cc'],['buster-opt','--wf-opt','-O2']):
    for k in range(5):
        for b in sys.argv[1:]:
            row=[]
            for n in (1000,2000,4000,8000,16000):
                name,t=list(forms(n))[k]; open('/dev/shm/ps.c','w').write(t); best=9
                for _ in range(3):
                    s=time.time(); r=subprocess.run([b+'/'+d[0]]+d[1:]+['-w','-c','/dev/shm/ps.c','-o','/dev/shm/ps.o'],capture_output=True,text=True); best=min(best,time.time()-s)
                row.append('%.1f'%(best*1000) if r.returncode==0 else 'NO '+r.stderr[-60:].strip())
            print(d[0],name,b.split('/')[-1],'ms',row)
for n in (16383,16384,16385,40000):
    for t,w in ((''.join('int f%d() { return 1; }\n'%i for i in range(n)),'empty'),(''.join('int p%d(int);\n'%i for i in range(16380))+''.join('int f%d() { return 1; }\n'%i for i in range(n)),'16380 prototypes and empty')):
        open('/dev/shm/ps.c','w').write(t); print(n,w,[(b.split('/')[-1],d[0],subprocess.run([b+'/'+d[0]]+d[1:]+['-w','-c','/dev/shm/ps.c','-o','/dev/shm/ps.o'],capture_output=True,text=True).stderr[-70:].strip() or 'ok') for b in sys.argv[1:] for d in (['buster-cc'],['buster-opt','--wf-opt','-O2'])])
