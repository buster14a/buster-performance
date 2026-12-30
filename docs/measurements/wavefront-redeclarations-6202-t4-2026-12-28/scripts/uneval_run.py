# A tag or an enumerator in an initializer's braces, by its form and its place, then something behind it: accept or refuse, and values, against clang and gcc.
import subprocess,sys,itertools
from concurrent.futures import ThreadPoolExecutor
D=sys.argv[1]; W='/tmp/us/'; subprocess.run(['mkdir','-p',W])
decl=[('sizeof(struct S { char c[9]; })','sizeof(struct S)'),('sizeof(enum { K = 7 })','K'),('sizeof(enum E { K = 7 })','sizeof(enum E) + K')]
ops=['((int[]){ 1, %s })[1]', '(struct { int x; }){ %s }.x', 'arr[%s - %s2]', 'fn(%s)', 'fn(fn(%s))', '1 + %s', '(a = %s)', '(1, %s)', '(int)%s', '(a ? 1 : (int)%s)', '(%s, 1)', 'ptr[%s - %s2]', '(ptr + %s)[0]', '*(ptr + %s)', '(char)%s', '!%s', '(a && %s)', '-(int)%s', 'fn((int[]){ 1, %s }[1])', 'fp(1, %s)', '(a += %s)', '((struct { int x[4]; }){ { %s } }).x[0]', '&((struct { int x; }){ %s }).x', '((union { int x; char y[%s]; }){ 1 }).x', '_Generic(1, int: %s, default: 1)', '_Generic(%s, default: 1)', '__builtin_choose_expr(1, 2, %s)', 'sizeof(((int[]){ 1, %s })[1])', 'a ? %s : 2', '"abc"[%s - %s2]', '_Generic(1, default: 2, char: %s)', '_Generic(1, char: %s, default: 2)', '_Generic(1, char: 2, int: 3, long: %s)', '__builtin_constant_p(%s)', '__builtin_constant_p(a + %s)', '__builtin_choose_expr(0, %s, 2)', '((char[2][%s]){ { 1 } })[1][0]', '((int[]){ [2] = 1, %s })[1]', '__builtin_types_compatible_p(__typeof__(%s), int)', '((struct { int x; }[2]){ { 1 }, { %s } })[1].x', '(a ?: (int)%s)', 'fn(((int[]){ %s })[0] + 1)']
ctx=['__typeof__((OP) + 0) t2 = 0; int r = t2 == 0;', 'int r = (OP) != 12345;', 'a += (OP) != 77; int r = a;', 'int r = sizeof(OP);', 'int r = sizeof OP;', '__typeof__(OP) *t = 0; int r = t == 0;', 'int r = _Generic((OP), default: 3);', 'int r = __builtin_constant_p(OP);', 'int r = 0; r += 1 ? 1 : (int)(long)(OP);', 'int r = 0; if (0) (void)(OP); r += 2;', 'char v[sizeof(OP)]; int r = sizeof v;', 'enum { Z = sizeof(OP) }; int r = Z;', '_Static_assert(sizeof(OP) > 0, ""); int r = 4;', 'static int v = sizeof(OP); int r = v;', 'int r = 0; switch (a) { case 0: r = 1; case 90 + sizeof(OP): r = 2; default: r += 3; }', 'struct { int b : sizeof(OP); } bb = { 1 }; int r = sizeof bb;', 'int v[] = { sizeof(OP), 3 }; int r = v[0] + v[1];', 'int r = (int)sizeof(char (*)[a + sizeof(OP)]);', 'int r = _Alignof(__typeof__(OP));']
lists=[c.replace('OP',o) for c in ctx for o in ops]
behind=['r += USE;','{ } r += USE;','DEF; r += USE;']
hd='enum { K = 1 }; enum E { Q = 2 }; struct S { char c[20]; }; int fn(int x) { return x; } int fq(int x, int y) { return x + y; } int printf(const char *, ...);\n'
T=[]
for (i,(d,use)),(j,l),(k,b) in itertools.product(enumerate(decl),enumerate(lists),enumerate(behind)):
    dx=d.replace('9','5').replace('7','4'); body=(l.replace('%s2','(long)('+d.split('{')[0].rstrip()+' ' +')' if 0 else '8' if 'struct' in d else '3').replace('%s',d)+' '+b.replace('DEFX',dx).replace('DEF','int dd = '+dx).replace('USE',use))
    fs=''.join(h+' f%d(int a) { int arr[9] = { 0 }; int *ptr = arr; int (*fp)(int, int) = fq; %s return r; }\n'%(n,body) for n,h in enumerate(('int','static inline int','static inline __attribute__((always_inline)) int')))
    T.append(('l%d_%d_%d'%(i,j,k),hd+fs+'int main(void) { printf("%d %d %d\\n", f0(2), f1(2), f2(2)); return 0; }\n',body))
def out(c): return subprocess.run(c,capture_output=True,text=True,cwd=W)
def one(t):
    n,src,body=t; open(W+n+'.c','w').write(src)
    c=out(['clang','-w',n+'.c','-o',n+'.cl']).returncode==0; g=out(['gcc','-w','-fsyntax-only',n+'.c']).returncode==0
    if c!=g: return n,body,'differ',[]
    want=out(['./'+n+'.cl']).stdout if c else None; r=[]
    for d in (['buster-cc'],['buster-opt','--wf-opt','-O2']):
        o=n+d[0]; q=out([D+'/'+d[0]]+d[1:]+['-w','-c',n+'.c','-o',o+'.o'])
        if 'internal' in q.stderr: r.append((d[0],q.stderr.split('\n')[0]))
        elif (q.returncode==0)!=c: r.append((d[0],'accepts' if q.returncode==0 else 'refuses: '+q.stderr.split('\n')[0]))
        elif c:
            out(['clang',o+'.o','-o',o+'.x']); v=out(['timeout','2','./'+o+'.x']).stdout
            if v!=want: r.append((d[0],'value %s want %s'%(v.strip(),want.strip())))
    return n,body,'valid' if c else 'invalid',r
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,T))
from collections import Counter
print(D,Counter(x[2] for x in R),'bad:',{d:sum(1 for x in R for y in x[3] if y[0]==d) for d in ('buster-cc','buster-opt')})
if len(sys.argv)>2:
    for x in [x for x in R if x[3]][:int(sys.argv[2])]: print(x[0],x[2],x[3],x[1][:200])
