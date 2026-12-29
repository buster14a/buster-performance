# lists.py SEED SECONDS DRIVER...: brace lists and arguments whose items have commas of their own, in functions, literals and static objects, against clang
import re,random,subprocess,sys,tempfile,time
seed,secs=int(sys.argv[1]),float(sys.argv[2]); D=[d.split() for d in sys.argv[3:]]; T=tempfile.mkdtemp(); R=random.Random(seed); t0=time.time(); n=bad=cases=refc=0
def num(): return str(R.randint(0,40))
def ex(d,st):
    k=R.random()
    if d<=0 or k<.25: return num() if st or R.random()<.5 else R.choice(['v','w','a[1]','a[(v, 2)]'])
    e=lambda:ex(d-1,st)
    if k<.45: return '%s ? %s : %s'%(ex(0,st),R.choice([e(),e()+', '+e()]),ex(0,st) if R.random()<.5 else e())
    if k<.55: return '(%s)'%R.choice([e(),e()+', '+e()])
    if k<.65: return '_Generic(%s, int: %s, default: %s)'%(ex(0,st),e(),ex(0,st)) 
    if k<.75: return '(%s) + %s'%(e(),num())
    if k<.80: return '(int)__builtin_offsetof(struct P, b)'
    if k<.83: return '(int)(sizeof((int[]){ %s, %s }) / sizeof(int))'%(e(),e())
    if k<.85: return '(int)sizeof(a[%s, 1])'%e()
    if not st and R.random()<.25: return R.choice(['a[%s, %d]'%(e(),R.randint(0,3)),'a[%s, a[%s, 3] * 0]'%(e(),e())])
    if k<.88: return '(int)sizeof(struct { int a, b; })'
    if st: return num()
    if k<.96: return 'add(%s, %s)'%(e(),e())
    return '({ int z = 1, y = 2; z + y + %s; })'%num()
def pv(d,st):
    if R.random()<.5: return R.choice(['p0','p1'])
    if R.random()<.5: return '%s ? %s : %s'%(ex(0,st),R.choice(['p0','%s, p1'%num()]),R.choice(['p0','p1']))
    return '(struct P){ %s, %s }'%(ex(d-1,st),ex(d-1,st))
def items(kind,st):
    out=[]
    for _ in range(R.randint(1,5)):
        if kind=='P':
            r=R.random(); out.append(pv(2,st) if r<.4 else '{ %s, %s }'%(ex(2,st),ex(1,st)) if r<.6 else '%s, %s'%(ex(2,st),ex(2,st)))
        else: out.append(('[%d] = '%R.randint(0,6) if R.random()<.12 else '')+ex(3,st))
    return ', '.join(out)+(',' if R.random()<.2 else '')
while time.time()-t0<secs:
    src='struct P { int a, b; }; extern int add(int, int), sum(int, ...), show(const void*, unsigned long); extern int v, w, a[4];\n'; N=30
    for f in range(N):
        st=R.random()<.3; k=R.choice(['int','int','long','P','char']); ty='struct P' if k=='P' else k; body=''
        if R.random()<.15:
            ds=[]
            for i in range(R.randint(2,4)): ds.append(R.choice(['x%d = %s','x%d = %s','*q%d = &a[%s & 3]','(*g%d)(int, int) = add, y%d = %s','x%d = { %s }'][:4 if R.random()<.7 else 5]).replace('y%d','y%d'%i)%((i,ex(2,False))))
            src+='int f%d(void) { %sint %s; return show((int[]){ 0%s }, %d); }\n'%(f,R.choice(['','register ']) if not any('&' in d for d in ds) else '',', '.join(ds),''.join(', x%d'%i for i,d in enumerate(ds) if d.startswith('x')),4+4*sum(d.startswith('x') for d in ds)); continue
        r=R.random(); it=items(k,st)
        if k=='P' and st: src+='static const struct P p0 = { 3, 4 }, p1 = { 5, 6 };\n' if 'p0 = { 3' not in src else ''
        loc='' if st else 'struct P p0 = { 3, v }, p1 = { w, 6 }; (void)p0; (void)p1; '
        if r<.45 or st: src+='int f%d(void) { %s%s%s x[] = { %s }; return show(x, sizeof x); }\n'%(f,loc,'static ' if st else '',ty,it)
        elif r<.75: src+='int f%d(void) { %sreturn show((%s[]){ %s }, sizeof((%s[]){ %s })); }\n'%(f,loc,ty,it,ty,it)
        elif r<.88: src+='int f%d(void) { %sreturn sum(3, %s, %s, %s); }\n'%(f,loc,ex(2,False),ex(2,False),ex(2,False))
        else: src+='int f%d(void) { %sint t[2][2] = { %s, %s }; return show(t, sizeof t); }\n'%(f,loc,ex(2,False),ex(2,False))
    m='#include <stdio.h>\n#include <stdarg.h>\nint v = 2, w = 7, a[4] = { 9, 8, 7, 6 }, h; int add(int x, int y) { h = h * 7 + x; return x + y; }\nint sum(int n, ...) { va_list l; va_start(l, n); int s = 0; while (n--) s = s * 31 + va_arg(l, int); va_end(l); return s; }\n'
    m+='int show(const void* p, unsigned long n) { const unsigned char* c = p; unsigned s = 5; for (unsigned long i = 0; i < n; i++) s = s * 131 + c[i]; printf("%lu ", n); return (int)s; }\n'
    m+=''.join('int f%d(void);\n'%i for i in range(N))+'int main(void) {\n'+''.join('h = 0; { int r = f%d(); printf("%d %%d\\n", r); }\n'%(i,i) for i in range(N))+'return 0; }\n'
    open(T+'/a.c','w').write(src); open(T+'/m.c','w').write(m)
    if subprocess.run(['clang','-w','-c',T+'/m.c','-o',T+'/m.o']).returncode: break
    c=subprocess.run(['clang','-w','-ferror-limit=0','-fno-caret-diagnostics','-c',T+'/a.c','-o',T+'/c.o'],capture_output=True,text=True)
    if c.returncode:
        L=src.split('\n'); dead={int(x.split(':')[1]) for x in c.stderr.split('\n') if ' error: ' in x}; refc+=len(dead)
        for i in dead:
            g=L[i-1]; q=g.find(' f'); name=g[q+1:g.find('(',q)]; L[i-1]='int %s(void) { return 0; }'%name if g.startswith('int f') else ''
        src='\n'.join(L); open(T+'/a.c','w').write(src)
        if subprocess.run(['clang','-w','-c',T+'/a.c','-o',T+'/c.o'],capture_output=True).returncode: continue
    n+=1; cases+=N
    def out(o):
        subprocess.run(['clang','-no-pie',T+'/m.o',o,'-o',T+'/x'],check=True); return subprocess.run([T+'/x'],capture_output=True,text=True,timeout=5).stdout.split('\n')
    A=out(T+'/c.o')
    for d in D:
        p=subprocess.run(d+['-c',T+'/a.c','-o',T+'/a.o'],capture_output=True,text=True)
        if p.returncode:
            bad+=1; ln=int(p.stderr.split('.c:')[1].split(':')[0]) if '.c:' in p.stderr else 1; print('REF',d[0][-10:],p.stderr.split('error: ')[-1].strip()[:70],'|',src.split('\n')[ln-1][:300]); continue
        B=out(T+'/a.o')
        for x,y in zip(A,B):
            if x!=y: bad+=1; i=x.split()[-2]; print('BAD',d[0][-10:],x,'!=',y,'|',[l for l in src.split('\n') if 'int f%s('%i in l][0][:300]); break
print('seed',seed,'units',n,'functions',cases,'refused by clang',refc,'bad',bad)
