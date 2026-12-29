# A tag or an enumerator in an initializer's braces, by its form and its place, then something behind it: accept or refuse, and values, against clang and gcc.
import subprocess,sys,itertools
from concurrent.futures import ThreadPoolExecutor
D=sys.argv[1]; W='/tmp/ls/'; subprocess.run(['mkdir','-p',W])
decl=[('sizeof(struct S { char c[9]; })','sizeof(struct S)'),('sizeof(enum { K = 7 })','K'),('sizeof(enum E { K = 7 })','sizeof(enum E) + K')]
lists=['int v[] = { 1, %s }; int r = v[1];','int v[2][2] = { { 1, 2 }, { %s, 3 } }; int r = v[1][0];','int v[2][2] = { { %s, 2 }, { 1, 3 } }; int r = v[0][0];','struct { int x, y; } v = { .y = %s }; int r = v.y;',
 'struct { int x; struct { int y, z; } w; } v = { .w = { .z = %s } }; int r = v.w.z;','int r = ((int[]){ 1, %s })[1];','int *q = (int[]){ 1, %s }; int r = q[1];','static int v[] = { 1, %s }; int r = v[1];',
 'int v[3] = { [2] = %s }; int r = v[2];','int v[9][2] = { [1] = { 4, %s } }; int r = v[1][1];','int r; r = ((struct { int x; }){ %s }).x;','int r = 0; if (((int[]){ 1, %s })[1] > 3) r = 5;','int r = 0; while (((int[]){ 1, %s })[1] > 3 && r < 3) r++;',
 'int r = ({ int v[] = { 1, %s }; v[1]; });','int r = 0; for (int i = ((int[]){ 1, %s })[1]; i < 12; i++) r += i;','int r = sizeof(((int[]){ 1, %s })[1]);','int v[] = { ((int[]){ 1, %s })[1], 2 }; int r = v[0];','int v[] = { ({ int t = %s; t; }), 2 }; int r = v[0];',
 'int v[] = { ({ if (a) a += %s; a; }), 2 }; int r = v[0];','int v[2] = { 1, %s }, w = 3; int r = v[1] + w;','struct { struct { int y; } w[2]; } v = { { { 1 }, { %s } } }; int r = v.w[1].y;','int r = a; if (a) { int v[] = { 1, %s }; r = v[1]; }','int r = 1; { int v[] = { %s }; r += v[0]; } ']
behind=['r += USE;','{ } r += USE;','{ int z = 2; r += z; } r += USE;','{ DEF; r += USE; } r += USE;','DEF; r += USE;','int K; r += (K = 3);','if (DEFX) r += USE; r += USE;','for (int i = 0; i < 2; i++) { r += USE; } r += USE;','{ int v[] = { 3, DEFX }; r += v[1] + USE; } r += USE;','int u[] = { DEFX, USE }; r += u[1];']
hd='enum { K = 1 }; enum E { Q = 2 }; struct S { char c[20]; }; int printf(const char *, ...);\n'
T=[]
for (i,(d,use)),(j,l),(k,b) in itertools.product(enumerate(decl),enumerate(lists),enumerate(behind)):
    dx=d.replace('9','5').replace('7','4'); body=(l.replace('%s',d)+' '+b.replace('DEFX',dx).replace('DEF','int dd = '+dx).replace('USE',use))
    fs=''.join(h+' f%d(int a) { %s return r; }\n'%(n,body) for n,h in enumerate(('int','static inline int','static inline __attribute__((always_inline)) int')))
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
