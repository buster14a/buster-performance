# cross.py DRIVER... : each form with a comma of its own in each place where commas separate things, one unit each: accepted as by clang, and the same output
import subprocess,sys,os,tempfile
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/848741719886/scratchpad/'
FORMS={'paren':'(v, 2)','sub':'a[v, 2]','sub2':'a[a[v, 1] * 0, 2]','subq':'a[v ? v, 1 : 2]','cond':'v ? w, 2 : 3','condsub':'v ? a[v, 1] : a[v, 3]','condcond':'v ? w ? v, 1 : 2 : 3','call':'add(v, 2)','callsub':'add(a[v, 1], a[w, 2])',
 'lit':'(int[]){ v, 2 }[1]','litsub':'(int[]){ a[v, 1], 2 }[v, 0]','litst':'(struct P){ v, 2 }.b','gen':'_Generic(v, int: 7, char: 8)','stmt':'({ int s = 1, t = 2; s + t; })','str':'"abc"[v, 1]','rev':'(v, 2)[a]','idx':'2[a, a]','size':'(int)sizeof(a[v, 2])','sizel':'(int)sizeof((int[]){ a[v, 2], 3 })',
 'mem':'q[v, 0].b','tern2':'v ? 1 : w, 0' }
CF={'paren':'(1, 2)','sub':'(int)sizeof(a[1, 2])','cond':'1 ? 1, 2 : 3','cond0':'0 ? 1, 2 : 3','condcond':'1 ? 1 ? 1, 2 : 3 : 4','gen':'_Generic(1, int: 2, char: 3)','lit':'(int)sizeof((int[]){ 1, 2 }) / 4','litsub':'(int)sizeof((int[]){ sizeof(a[1, 2]), 2 }) / 4','off':'(int)__builtin_offsetof(struct P, b) / 2'}
del FORMS['tern2']
P={ # @ the form
'decl1':'int x = @, y = 3; return show(&x, 4) + y;','decl2':'int y = 3, x = @; return show(&x, 4) + y;','declp':'int x = @, *p = &x; return *p;','decl3':'long x = @, y = @, z = @; return x + 10 * y + 100 * z;','auto':'__auto_type x = @; return x;',
'arr':'int x[] = { @, 3 }; return show(x, sizeof x);','arr1':'int x[] = { @ }; return show(x, sizeof x);','arrt':'int x[] = { 1, @, }; return show(x, sizeof x);','arr2':'int x[2][2] = { @, 3, @ }; return show(x, sizeof x);','arru2':'int x[][2] = { @, 3, @ }; return show(x, sizeof x);','arrn':'int x[2][2] = { { @, 3 }, { @ } }; return show(x, sizeof x);',
'char':'char x[] = { @, 3 }; return show(x, sizeof x);','dbl':'double x[] = { @, 3 }; return show(x, sizeof x);','des':'int x[] = { [2] = @, 3 }; return show(x, sizeof x);','des2':'int x[] = { [0 ... 2] = @, 3 }; return show(x, sizeof x);','struct':'struct P x = { @, 3 }; return show(&x, sizeof x);','structd':'struct P x = { .b = @, .a = 3 }; return show(&x, sizeof x);',
'structs':'struct P x[] = { @, 3, @, 4 }; return show(x, sizeof x);','structa':'struct A x = { @, @, 3, 4 }; return show(&x, sizeof x);','structau':'struct A x[] = { @, @, 3, 4 }; return show(x, sizeof x);','bits':'struct B x = { @, 3 }; return x.a + 10 * x.b;','union':'union U x[] = { @, 3 }; return show(x, sizeof x);','vec':'V4 x = { @, 3 }; return show(&x, sizeof x);','scal':'int x = { @ }; return x;','excess':'int x[2] = { 1, 2 }; int y[] = { @, @, @ }; return show(y, sizeof y) + x[1];',
'l':'return show((int[]){ @, 3 }, sizeof((int[]){ @, 3 }));','ltype':'__typeof__((int[]){ @, 3 }) x; return sizeof x;','lp':'int *x = (int[]){ @, 3 }; return x[0] * 10 + x[1];','lst':'return show(&(struct P){ @, 3 }, 8);','lsts':'return show((struct P[]){ @, 3, 4, 5 }, sizeof((struct P[]){ @, 3, 4, 5 }));','lnest':'struct Q x = { (int[]){ @, 3 }, @ }; return x.p[1] + x.n;','lch':'return sizeof((char[]){ @, 3 });',
'call':'return add(@, 3);','call2':'return add(3, @);','callb':'return add(@, @);','callv':'return sum(3, @, 4, @);','callp':'return fp(@, 3);','callk':'return kr(@, 3);','callai':'return ai(@, 3);','callai2':'return ai2(@, @);','callin':'return in(@, 3);','call8':'return many(1, @, 3, 4, @, 6, 7, @);','calls':'return st((struct P){ @, 3 }, @);','calld':'return dd(@, 3);','calln':'return add(add(@, 1), add(2, @));',
'exp':'return __builtin_expect(@, 1);','memcpy':'int x[4]; __builtin_memcpy(x, a, 4 * (@) * 0 + 8); return show(x, 8);','max':'int r; int o = __builtin_add_overflow(@, 3, &r); return r + o;','cp':'return __builtin_constant_p(@);','choose':'return __builtin_choose_expr(1, @, 3);','choose0':'return __builtin_choose_expr(0, 3, @);','gen':'return _Generic(@, int: 1, long: 2, default: 3);','gen2':'return _Generic(v, int: @, long: 2, default: 3);','gen3':'return _Generic(1L, int: 2, long: @, default: 3);','atom':'int x = 1; return __atomic_fetch_add(&x, @, __ATOMIC_SEQ_CST) + x;','xchg':'int x = 1, e = 1; return __atomic_compare_exchange_n(&x, &e, @, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST) + 10 * x;','snp':'char b[40]; __builtin_snprintf(b, 40, "%d %d %d", @, 5, @); return show(b, 6);','sat':'_Static_assert(sizeof(@), "a"); return 1;',
'for':'int r = 0; for (int i = @, j = 0; j < 3; j++, i++) r += i; return r;','for2':'int r = 0, i, j; for (i = @, j = 0; j < 2; i += @, j++) r += i; return r;','for3':'int r = 0, i, j; for (i = 0, j = 5; i < (@) + 1; i++, j--) r += j; return r;','ret':'return @;','retc':'return @, 5;','expr':'int x, y; x = @, y = 3; return x + 10 * y;','if':'if (@, 1) return 1; return 2;','sw':'switch (@) { case 2: return 1; default: return 3; }','while':'int i = 0; while (i < 3 && (@)) i++; return i;',
'idx':'return a[@ & 3];','vla':'int x[(@) + 1]; return sizeof x;','vla2':'int n = @, x[n + 1], y = 2; return sizeof x + y;','size':'return sizeof(@);','typeof':'__typeof__(@) x = 1, y = 2; return x + y;','static':'static int k = 1, m = 2; k = @, m = 3; return k + m;','reg':'register int x = @, y = 2; return x + y;','fnp':'int (*f)(int, int) = add, x = @; return f(x, 1);','brk':'int x = 1, y[] = { @, 3 }, z = @; return show(y, sizeof y) + z + x;','asm':'int x, y; __asm__("" : "=r"(x), "=r"(y) : "0"(@), "1"(3)); return x * 10 + y;','asm2':'int x; __asm__("" : "=r"(x) : "0"(3), "r"(@)); return x;','cplx':'_Complex double x = __builtin_complex((double)(@), 3.0); return show(&x, 16);','shuf':'V4 x = { 1, 2, 3, 4 }; x[0] = @; return show(&x, 16);','ptr':'const int* x[] = { &a[(@) & 3], a }; return *x[0] + sizeof x;','flt':'float x[] = { @, 3 }, y = 1; return x[0] + x[1] + y;','longl':'int x[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, @, 12, 13, 14, 15, 16, 17, @, 19, 20 }; return show(x, sizeof x);','vaarg':'return va(1, @, 3);'}
G={'g':'int gx = @, gy = 3; int f(void) { return gx + 10 * gy; }','garr':'int gx[] = { @, 3 }; int f(void) { return show(gx, sizeof gx); }','gst':'struct P gx[] = { @, 3, @, 4 }; int f(void) { return show(gx, sizeof gx); }','gsta':'struct A gx[] = { @, @, 3, 4 }; int f(void) { return show(gx, sizeof gx); }','gdes':'int gx[] = { [1] = @, 3 }; int f(void) { return show(gx, sizeof gx); }','gdesi':'int gx[] = { [@] = 1, 3 }; int f(void) { return show(gx, sizeof gx); }','ldesi':'int f(void) { int gx[] = { [@] = 1, 3 }; return show(gx, sizeof gx); }','lldesi':'int f(void) { return sizeof((int[]){ [@] = 1, 3 }); }',
'sarr':'int f(void) { static int gx[] = { @, 3 }, gy = 2; return show(gx, sizeof gx) + gy; }','sst':'int f(void) { static struct P gx[] = { @, 3, @, 4 }; return show(gx, sizeof gx); }','en':'enum { E = @, F }; int f(void) { return E + 10 * F; }','bf':'struct X { int a : @, b : 3; }; int f(void) { struct X x = { 1, 2 }; return x.a * 10 + x.b; }','ext':'int gx[@], gy[@]; int f(void) { return sizeof gx + sizeof gy; }','al':'_Alignas(8 * (@)) int gx; int f(void) { return _Alignof(gx); }','case':'int f(void) { switch (w) { case @: return 1; default: return 2; } }','sa':'_Static_assert(@, "x"); int f(void) { return 1; }','glit':'int* gx = (int[]){ @, 3 }; int f(void) { return gx[0] + 10 * gx[1]; }','gsz':'int gx = sizeof((int[]){ @, 3 }); int f(void) { return gx; }','atal':'__attribute__((aligned(8 * (@)), used)) int gx; int f(void) { return _Alignof(gx); }','gch':'char gx[] = { @, 3 }; int f(void) { return show(gx, sizeof gx); }','gdbl':'double gx[] = { @, 3 }; int f(void) { return show(gx, sizeof gx); }','gun':'union U gx[] = { @, 3 }; int f(void) { return show(gx, sizeof gx); }','gvec':'V4 gx = { @, 3 }; int f(void) { return show(&gx, sizeof gx); }'}
PRE='''struct P { int a, b; }; struct A { int a[2]; struct P p; }; struct B { int a : 5, b : 6; }; struct Q { int* p; int n; }; union U { int i; char c; }; typedef int V4 __attribute__((vector_size(16)));
extern int v, w, a[4]; extern struct P q[2]; extern int (*fp)(int, int); int show(const void*, unsigned long); int sum(int, ...); int add(int, int); int kr(); int many(int, int, int, int, int, int, int, int); int st(struct P, int); int dd(double, float); int va(int, ...);
static inline __attribute__((always_inline)) int ai(int x, int y) { return x * 100 + y; }
static inline __attribute__((always_inline)) int ai2(long x, char y) { int z = x, u[] = { z, y }; return u[0] * 10 + u[1]; }
static inline int in(int x, int y) { return x * 1000 + y; }
'''
M='''#include <stdarg.h>
#include <stdio.h>
struct P { int a, b; }; int v = 1, w = 3, a[4] = { 1, 2, 3, 0 }; struct P q[2] = { { 5, 6 }, { 7, 8 } }; int show(const void* p, unsigned long n) { printf("[%lu:", n); for (unsigned long i = 0; i < n; i++) printf("%02x", ((const unsigned char*)p)[i]); printf("]"); return (int)n; }
int sum(int n, ...) { va_list l; va_start(l, n); int r = 0; while (n--) r = r * 10 + va_arg(l, int); va_end(l); return r; } int va(int n, ...) { va_list l; va_start(l, n); int r = va_arg(l, int); r = r * 10 + va_arg(l, int); va_end(l); return r; }
int add(int x, int y) { return x * 100 + y; } int (*fp)(int, int) = add; int kr(int x, int y) { return x * 100 + y; } int many(int a1, int b, int c, int d, int e, int f, int g, int h) { return a1 + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h; } int st(struct P p, int x) { return p.a * 100 + p.b * 10 + x; } int dd(double x, float y) { return x * 100 + y; }
int f(void); int main(void) { printf("%d\\n", f()); return 0; }
'''
T=tempfile.mkdtemp(dir='/dev/shm'); open(T+'/m.c','w').write(M); subprocess.run(['clang','-w','-O1','-c',T+'/m.c','-o',T+'/m.o'],check=True)
def go(c,src,n):
    open(n+'.c','w').write(src); r=subprocess.run(c+['-w','-c',n+'.c','-o',n+'.o'],capture_output=True,text=True)
    if r.returncode: return 'refused',(r.stderr.strip().split('\n') or [''])[0][-90:]
    if subprocess.run(['clang',n+'.o',T+'/m.o','-o',n],capture_output=True).returncode: return 'link',''
    x=subprocess.run([n],capture_output=True,text=True); return x.stdout.strip()+(' rc%d'%x.returncode if x.returncode else ''),''
D=[d.split() for d in sys.argv[1:]]
def one(t):
    pn,fn,src=t; os.mkdir('%s/%s-%s'%(T,pn,fn)); n='%s/%s-%s/x'%(T,pn,fn); want=go(['clang'],src,n)[0]; out=[]
    for i,d in enumerate(D):
        got,why=go(d,src,n+'-%d'%i)
        if got!=want: out.append((pn,fn,i,want,got,why))
    subprocess.run(['rm','-rf',os.path.dirname(n)])
    return want,out
J=[(p,f,PRE+'int f(void) { '+t.replace('@',x)+' }\n') for p,t in P.items() for f,x in FORMS.items()]+[(p,f,PRE+t.replace('@',x)+'\n') for p,t in G.items() for f,x in CF.items()]
bad=0; ref=0
with ThreadPoolExecutor(int(os.environ.get("W","4"))) as e:
    for want,o in e.map(one,J):
        ref+=want=='refused'
        for b in o: bad+=1; print('\t'.join(str(x)[:100] for x in b))
print('units',len(J),'refused by clang',ref,'different',bad); subprocess.run(['rm','-rf',T])
