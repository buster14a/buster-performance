# widelocal.py CC OPT: vectors of 32 to 4,096 bytes and types with them, as locals, parameters and literals, in functions that are variadic, take many
# stack arguments, have a VLA, or none of these: each object's address modulo its alignment and a hash of its lanes against clang.
import subprocess,sys,tempfile,shutil
from concurrent.futures import ThreadPoolExecutor
D=tempfile.mkdtemp(dir='/dev/shm')
H='''int printf(const char *, ...); typedef __builtin_va_list VA; typedef E V __attribute__((vector_size(N)));
struct S { char c; V v; }; union U { V v; char c; }; long hash(const void *p, int n) { const unsigned char *c = p; long h = 7; for (int i = 0; i < n; i++) h = h * 31 + c[i]; return h; }
V mk(int k) { V r; for (int i = 0; i < (int)(N / sizeof(E)); i++) r[i] = (E)(k + i); return r; } V gv; volatile int one = 1;
#define SHOW(x) printf("%d %ld;", (int)((unsigned long)&(x) % _Alignof(__typeof__(x))), hash(&(x), sizeof(x)))
'''
K={'plain':('void f(int a)','f(3);','int q = a;'),'variadic':('void f(int a, ...)','f(3, 4, 5.0, 6L);','VA ap; __builtin_va_start(ap, a); int q = __builtin_va_arg(ap, int); __builtin_va_end(ap);'),
'stack':('void f(int a, long b1, long b2, long b3, long b4, long b5, long b6, long b7, long b8, long b9, long c1, long c2, long c3, long c4, long c5, long c6, long c7, long c8, long c9, long d1, long d2)','f(3, 1, 2, 3, 4, 5, 6, 7, 8, 9, 1, 2, 3, 4, 5, 6, 7, 8, 9, 1, 40);','int q = (int)(b9 + d2);'),
'vla':('void f(int a)','f(3);','char w[a + one]; w[0] = 1; int q = w[0];'),'variadic vla':('void f(int a, ...)','f(3, 9);','VA ap; __builtin_va_start(ap, a); int q = __builtin_va_arg(ap, int); __builtin_va_end(ap); char w[q + one]; w[1] = 2; q += w[1];')}
B={'local':'V x; x = mk(q); SHOW(x);','init':'V x = mk(q); SHOW(x);','list':'V x = { 1, 2, 3 }; x[1] = (E)q; SHOW(x);','direct':'E __attribute__((vector_size(N))) x = mk(q) + 1; SHOW(x);','behind':'E x __attribute__((vector_size(N))) = mk(q); x = x + x; SHOW(x);','two':'char c = 1; V x = mk(q), y = x + mk(1); SHOW(x); SHOW(y); SHOW(c);',
'array':'V x[2] = { mk(q), mk(2) }; SHOW(x[0]); SHOW(x[1]);','struct':'struct S s = { 1, mk(q) }; struct S t = s; t.v += 1; printf("%ld;", hash(&t.v, N)); SHOW(t.v);','union':'union U u = { mk(q) }; SHOW(u.v);','literal':'V *p = &(V){ 4, 5 }; (*p)[0] += (E)q; SHOW(*p);','loop':'for (int i = 0; i < 3; i++) { V x = mk(i + q); SHOW(x); }',
'goto':'int n = 0; again:; V x = mk(n + q); SHOW(x); if (n++ < 2) goto again;','block':'{ V x = mk(q); SHOW(x); } { int k = 3; V y = mk(k); SHOW(y); }','volatile':'volatile V x = mk(q); x += 1; V y = x; SHOW(y);','stmt':'V x = ({ V t = mk(q); t * 2; }); SHOW(x);','inline':'V x = inl(mk(q), 3); SHOW(x);','ptr':'V x = mk(q); V *p = &x; for (int i = 0; i < 2; i++) *p = *p + mk(i); SHOW(x);','cond':'V x = one ? mk(q) : mk(0); SHOW(x);'}
C=[(e,n,k,b) for e in ('int','double','char') for n in (32,64,128,4096) for k in K for b in B]
def one(i):
    e,n,k,b=C[i]; sig,call,pre=K[k]; s='%s/%d.c'%(D,i)
    open(s,'w').write('#define E %s\n#define N %d\n'%(e,n)+H+'static inline __attribute__((always_inline)) V inl(V v, int k) { V *p = &v; (*p)[k] += 1; SHOW(v); return v; }\n__attribute__((noinline)) '+sig+' { '+pre+' '+B[b]+' }\nvoid deeper(int d) { char pad[24]; pad[d % 24] = 1; '+call+' if (d) deeper(d - 1); }\nint main(void) { deeper(2); printf("\\n"); return 0; }\n'); r=[]
    for c in (['clang'],[sys.argv[1]],[sys.argv[2],'-O2'],[sys.argv[2],'--wf-opt','-O2']):
        x=subprocess.run(c+['-w','-c',s,'-o',s+'.o'],capture_output=True,text=True)
        if x.returncode: r.append('refused '+x.stderr.split('\n')[0][-100:]); continue
        subprocess.run(['clang',s+'.o','-o',s+'.x']); y=subprocess.run([s+'.x'],capture_output=True,text=True); r.append(y.stdout.strip() if y.returncode==0 else 'crash %d'%y.returncode)
    return r
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,range(len(C))))
bad=[(c,[x[:90] for x in r]) for c,r in zip(C,R) if len(set(r))!=1]
for b in bad[:14]: print(b)
print(len(C),'programs,',len(bad),'differ;',sum(r[0][:7]=='refused' for r in R),'refused by clang,',sum(any(x[:7]=='refused' for x in r[1:]) for r in R),'by us'); shutil.rmtree(D)
