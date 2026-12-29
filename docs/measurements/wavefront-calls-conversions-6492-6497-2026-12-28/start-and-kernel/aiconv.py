# aiconv.py DRIVERS...: an always_inline function's name, in parentheses or not, in every conversion and call, accepted or refused as by clang
import subprocess,sys,os,itertools,concurrent.futures as cf
S=os.environ['S']; D=sys.argv[1:]
F={'v':'static inline __attribute__((always_inline)) void F(void) { }','i':'static inline __attribute__((always_inline)) int F(int a) { return a; }','p':'static inline __attribute__((always_inline)) int* F(int* a) { return a; }','o':'static __attribute__((always_inline)) inline int F() { return 1; }','n':'static int F(int a) { return a; }'}
N=['F','(F)','((F))','(*F)','(&F)','*F','&F','(&*F)','(**F)']
U=['int* x = %s; (void)x;','int x = %s; (void)x;','void* x = %s; (void)x;','int (*x)(int) = %s; (void)x;','void (*x)(void) = %s; (void)x;','int* (*x)(int*) = %s; (void)x;','double x = %s; (void)x;','_Bool x = %s; (void)x;','return %s;','q = %s;','fp = %s;','use(%s);','(*g)(%s);','%s(1);','%s(q);','%s();','%s(1, 2);','int x = %s(1); (void)x;','int* x = %s(q); (void)x;','int* x = %s(1); (void)x;','int x = %s(q); (void)x;','d = %s(1);','(void)(q == %s);','(void)(%s ? 1 : 2);','switch (%s) { default: ; }','struct { int* m; } x = { %s }; (void)x;','static int (*x)(int) = %s; (void)x;','static int* x = %s; (void)x;','(void)(1 ? %s : q);','(void)(1 ? %s : fp);','(void)(%s + 1);','(void)!%s;','(void)sizeof(%s(1));','(void)sizeof(1 ? %s : q);','*%s = 1;']
L=[f'{f}\nvoid use(int*); int* t(int* q, int (*fp)(int), double d, void (*g)(int*)) {{ {u%n} return q; }}\n' for f in F.values() for n in N for u in U]
W=S+'/t/ai'; os.makedirs(W,exist_ok=True)
def one(i):
    fn=f'{W}/{i}.c'; open(fn,'w').write(L[i]); o=[subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',fn],capture_output=True,text=True).returncode!=0]; e=''
    for d in D: x=d.split(); r=subprocess.run([f'{S}/{x[0]}',*x[1:],'-w','-c',fn,'-o','/dev/null'],capture_output=True,text=True); o.append(r.returncode!=0 if r.returncode in (0,1) else 'CRASH'); e=e or r.stderr
    os.unlink(fn); return i,o,e
bad=0
with cf.ThreadPoolExecutor(8) as ex:
    for i,o,e in ex.map(one,range(len(L))):
        if len(set(o))!=1:
            bad+=1
            if bad<=int(os.environ.get('SHOW','24')): print(o,L[i].split('\n')[0][:62][-30:],'|',L[i].split('(int*)) { ')[1][:70].strip(),'->',e.strip()[-70:])
print(len(L),'units',bad,'differ')
