# again_scale.py BINDIR... : declarations that name N things again, in one declaration or one each; the time has to grow like N
import subprocess,sys,time
def forms(n):
    r=range(n)
    yield 'typedef list','void f(void) { typedef int '+', '.join('T' for i in r)+'; }\n'
    yield 'extern list','void f(void) { extern int '+', '.join('a' for i in r)+'; }\n'
    yield 'functions','void f(void) { int '+', '.join('a(void)' for i in r)+'; }\n'
    yield 'hidden list','void f(void) { int '+', '.join('x%d'%i for i in r)+'; { int '+', '.join('x%d'%i for i in r)+'; } }\n'
    yield 'hidden arrays','void f(void) { int '+', '.join('x%d[2]'%i for i in r)+'; { int '+', '.join('x%d[(2)]'%i for i in r)+'; } }\n'
    yield 'hidden one each','void f(void) { '+' '.join('int x%d;'%i for i in r)+' { '+' '.join('int x%d;'%i for i in r)+' } }\n'
    yield 'enumerators','void f(void) { enum { '+', '.join('x%d'%i for i in r)+' }; { enum { '+', '.join('x%d'%i for i in r)+' }; } }\n'
    yield 'blocks','void f(int t) { '+' '.join('{ int t = 1; (void)t; }' for i in r)+' }\n'
    yield 'tags','void f(void) { struct S { int a; }; '+' '.join('{ struct S { int b; } s; s.b = 1; }' for i in r)+' }\n'
for d in (['buster-cc'],['buster-opt','--wf-opt','-O2']):
    for k in range(9):
        for b in sys.argv[1:]:
            row=[]
            for n in (1000,2000,4000,8000):
                name,t=list(forms(n))[k]; open('/dev/shm/as.c','w').write(t); best=99
                for _ in range(2):
                    s=time.time(); r=subprocess.run([b+'/'+d[0]]+d[1:]+['-w','-c','/dev/shm/as.c','-o','/dev/shm/as.o'],capture_output=True,text=True); best=min(best,time.time()-s)
                row.append('%.1f'%(best*1000) if r.returncode==0 else 'NO '+r.stderr[-60:].strip())
            print(d[0],name,b.split('/')[-1],'ms',row)
