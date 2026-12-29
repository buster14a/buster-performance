# listvec.py CC OPT [BASE]: each kind of value for each kind of place in an initializer, by the way it is written: verdict and the place's bytes against clang (or gcc where the two differ).
import subprocess,sys,tempfile,shutil
from concurrent.futures import ThreadPoolExecutor
D=tempfile.mkdtemp(dir='/dev/shm')
H='''int printf(const char *, ...); typedef int V __attribute__((vector_size(16))); typedef float VF __attribute__((vector_size(16))); typedef int V8 __attribute__((vector_size(8))); typedef char W __attribute__((vector_size(32)));
struct S { int a, b; }; struct R { long l; }; union U { int i; V v; }; struct SV { V v; int k; };
V v = { 1, 2, 3, 4 }; VF vf = { 1.5f, 2.5f, 3.5f, 4.5f }; V8 v8 = { 7, 9 }; W w; struct S s = { 5, 6 }; struct R r = { 77 }; union U u = { 3 }; struct SV sv = { { 9, 8, 7, 6 }, 5 }; _Complex double z = 2.5; int *p; long l = 11; float f = 1.25f; double d = 6.5; int i = 4; V fv(void) { return v; } void vo(void) {}
void show(const void *q, int n) { const unsigned char *c = q; for (int k = 0; k < n; k++) printf("%02x", c[k]); printf("\\n"); }
'''
T={'char':'char @','int':'int @','long':'long @','float':'float @','double':'double @','bool':'_Bool @','ptr':'int *@','V':'V @','VF':'VF @','V8':'V8 @','S':'struct S @','R':'struct R @','U':'union U @','SV':'struct SV @','cx':'_Complex double @','const V':'const V @','arr':'int @[4]'}
E=['5','2.5','p','v','vf','v8','w','s','r','u','sv','z','l','i','fv()','vo()','(V){ 1, 2 }','v + 1','(V)vf','(long)v8','v[1]','sv.v','(i ? v : v)','{ 5 }','{ v }','{ v[0], 2 }','{ { 1 } }']
C={'plain':'%T = %E; show(&x, sizeof(x));','braces':'%T = { %E }; show(&x, sizeof(x));','member':'struct { char c; %T; int e; } y = { 1, %E, 3 }; show(&y.x, sizeof(y.x)); show(&y.e, 4);','designated':'struct { char c; %T; int e; } y = { .x = %E, 8 }; show(&y.x, sizeof(y.x)); show(&y.e, 4);',
'element':'struct { %T; } y[3] = { [1] = { %E }, 2 }; show(&y[1].x, sizeof(y[1].x));','range':'struct { %T; } y[3] = { [0 ... 1].x = %E }; show(&y[0].x, sizeof(y[0].x)); show(&y[1].x, sizeof(y[1].x));','literal':'struct Q { char c; %T; } *q = &(struct Q){ 1, %E }; show(&q->x, sizeof(q->x));','nested':'struct { struct { %T; } n; int e; } y = { %E, 3 }; show(&y.n.x, sizeof(y.n.x)); show(&y.e, 4);'}
A=[(t,e,c,0) for t in T for e in E for c in C]+[(t,e,c,1) for t in T for e in ['5','2.5','(V){ 1, 2 }','(V){ 1 } + 2','(V8){ 3 }','{ 5 }','{ (V){ 1 } }','(VF){ 1 }','&i','(V)(VF){ 1 }','{ { 1 } }'] for c in C if c!='literal']
def unit(a):
    t,e,c,st=a; b=C[c].replace('%T',T[t].replace('@','x')).replace('%E',e); 
    if st: b='static '+b
    return H+'int main(void) { '+b+' return 0; }\n'
def f(i):
    src='%s/%d.c'%(D,i); open(src,'w').write(unit(A[i])); r=[]
    for n,c in enumerate([['clang'],['gcc'],[sys.argv[1]],[sys.argv[2],'-O2']]+([[sys.argv[3]]] if len(sys.argv)>3 else [])):
        o='%s/%d.%d'%(D,i,n); x=subprocess.run(c+['-w','-c',src,'-o',o+'.o'],capture_output=True,text=True)
        if x.returncode: r.append('refused' if x.returncode==1 else 'abnormal %d'%x.returncode); continue
        if subprocess.run(['clang',o+'.o','-o',o],capture_output=True).returncode: r.append('link'); continue
        r.append(subprocess.run([o],capture_output=True,text=True).stdout.replace('\n',' '))
    return r
with ThreadPoolExecutor(4) as ex: R=list(ex.map(f,range(len(A))))
n={}; seen={}
for a,r in zip(A,R):
    for w,x in zip(('cc','opt','base'),r[2:]):
        k='same' if x==r[0] else 'as gcc' if x==r[1] else 'we refuse' if x=='refused' else 'we take' if r[0]=='refused' and r[1]=='refused' else 'VALUE'; n[(w,k)]=n.get((w,k),0)+1
        if k not in('same','as gcc') and w!='base':
            seen.setdefault((w,k),{}).setdefault((a[0],a[1],a[3]),[]).append(a[2])
for (w,k),v in seen.items():
    if w=='cc' or True:
        for key,cs in list(v.items())[:int(14)]: print(w,k,key,cs)
print(len(A),sum(r[0]=='refused' for r in R),'refused by clang',n); shutil.rmtree(D)
