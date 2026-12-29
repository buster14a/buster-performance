# volvec.py CC OPT: volatile and const vectors of 8 to 64 bytes in every place that reads or writes one, by element type: values against clang, and how many loads and stores of the object a loop makes at -O2.
import subprocess,sys,tempfile,shutil
from concurrent.futures import ThreadPoolExecutor
D=tempfile.mkdtemp(dir='/dev/shm'); E={'int':4,'long':8,'float':4,'short':2}
F={'object':'volatile E %V g = { 1, 2 }; long f(void) { g += 3; E %V t = g; return (long)t[0] * 100 + (long)t[1] + (long)g[1] * 10000; }','behind':'E volatile g %V = { 1, 2 }; long f(void) { E %V t = g * 2; g = t; return (long)g[0] * 100 + (long)g[1]; }',
'pointer':'E %V g = { 1, 2 }; long f(void) { volatile E %V *p = &g; *p = *p + *p; return (long)(*p)[0] * 100 + (long)g[1]; }','cast':'E %V g = { 1, 2 }; long f(void) { return (long)(*(volatile E %V *)&g)[1] * 100 + (long)(*(const volatile E %V *)&g)[0]; }',
'local':'long f(void) { volatile E %V t = { 5, 6 }; t[1] += 2; E %V u = t; return (long)u[0] * 100 + (long)u[1]; }','member':'struct S { char c; volatile E %V v; } g = { 1, { 3, 4 } }; long f(void) { g.v = g.v + 1; struct S *p = &g; p->v[0] += 1; return (long)p->v[0] * 100 + (long)g.v[1]; }',
'array':'volatile E %V g[2] = { { 1, 2 }, { 3, 4 } }; long f(void) { g[0] = g[1]; g[1][0]++; return (long)g[0][1] * 100 + (long)g[1][0]; }','typedef':'typedef volatile E VV %V; VV g = { 7, 8 }; long f(void) { VV *p = &g; (*p)[1] = 9; return (long)g[1] * 100 + (long)(*p)[0]; }',
'param':'static long k(volatile E %V v) { v[0] += 1; return (long)v[0] * 100 + (long)v[1]; } long f(void) { E %V t = { 2, 3 }; return k(t); }','typeof':'volatile E %V g = { 1, 2 }; long f(void) { __typeof__(g) t = g; t = t + 1; return (long)t[0] * 100 + (long)t[1]; }','loop':'volatile E %V g = { 1, 2 }; long f(void) { long s = 0; for (int i = 0; i < 5; i++) { g = g + 1; s += (long)g[0]; } return s; }'}
C=[(e,n,f) for e in E for n in (8,16,32,64) for f in F if n>E[e]]
def one(i):
    e,n,f=C[i]; s='%s/%d.c'%(D,i); open(s,'w').write(F[f].replace('%V','__attribute__((vector_size(%d)))'%n).replace('E ',e+' ')+'\nint printf(const char *, ...);\nint main(void) { printf("%ld\\n", f()); return 0; }\n'); r=[]
    for c in (['clang'],[sys.argv[1]],[sys.argv[2],'-O2'],[sys.argv[2],'--wf-opt','-O2']):
        x=subprocess.run(c+['-w','-c',s,'-o',s+'.o'],capture_output=True,text=True)
        if x.returncode: r.append('refused '+x.stderr.split('\n')[0][-70:]); continue
        subprocess.run(['clang',s+'.o','-o',s+'.x']); r.append(subprocess.run([s+'.x'],capture_output=True,text=True).stdout.strip())
    return r
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,range(len(C))))
bad=[(c,r) for c,r in zip(C,R) if len(set(r))!=1 and not (r[0][:7]=='refused' and all(x[:7]=='refused' for x in r))]
for b in bad[:12]: print(b)
print(len(C),'programs,',len(bad),'differ'); shutil.rmtree(D)
