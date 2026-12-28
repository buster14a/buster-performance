# defer.py DRIVER...: how often sizes run in parameter lists and bodies, by the way that the function is defined and named
import subprocess,sys,os,re
from concurrent.futures import ThreadPoolExecutor
D='/tmp/defer%d'%os.getpid(); os.makedirs(D,exist_ok=True)
LIST={ # parameters, arguments, body
'outer':('int n, int a[f()]','3, m[0]','return a[1] + n;'),'pointer':('int n, int (*a)[f()]','3, m','return a[1][1] + (int)sizeof *a + n;'),
'two':('int n, int a[f()][n + g()]','3, m','return a[1][1] + (int)sizeof *a;'),'static':('int n, int a[static f()]','3, m[0]','return a[2] + n;'),
'typeof':('int n, __typeof__(int (*)[f()]) a','3, m','return a[1][0] + (int)sizeof *a;'),'typeof2':('int n, __typeof__(*(int (*)[f() + g()])m0) *a','3, m','return a[1][0] + (int)sizeof *a;'),
'typeof3':('int n, __typeof__(int[f()]) a','3, m[0]','return a[1] + n;'),'typeof4':('int n, __typeof__(__typeof__(int (*)[f()])) a, int b[g() + 1]','3, m, m[1]','return a[1][0] + (int)sizeof *a + b[0];'),
'typeof5':('int n, const __typeof__(int[2][f()]) a','3, m','return a[1][0] + (int)sizeof *a;'),'typeof6':('int n, int (*h)(__typeof__(int (*)[f()]))','3, 0','return n + (h == 0);'),
'fnptr':('int n, int (*(*h)(int))[f()]','3, 0','return n + (h == 0);'),'proto':('int n, int (*h)(int (*)[f()])','3, 0','return n + (h == 0);'),
'stmt':('int n, int a[({ int k = f(); k; })]','3, m[0]','return a[1] + n;'),'step':('int n, int (*a)[n++]','3, m','return a[1][1] + n;'),
'body':('int n, int (*a)[3]','3, m','__typeof__(int (*)[f()]) p = a, q = a; __auto_type r = (int (*)[f()])a; int (*s)[g() + 3] = a; return p[1][0] + q[1][1] + r[1][2] + (int)sizeof *s + n;'),
'nested':('int n, int (*a)[3]','3, m','return ({ __typeof__(a[g()]) *p = a, *q = p; int (*(*h)(void))[f()] = 0; q[1][1] + (h == 0); }) + n;'),
'tag':('int n, int (*a)[f() + sizeof(struct T { int x; }) - 4]','3, m','struct T t = { 5 }; return a[1][0] + t.x;'),
'enumr':('int n, int (*a)[f() + sizeof(enum { K = 2 }) - 4]','3, m','return a[1][0] + K;'),
}
KIND={'old-style':'int F(%n) %d; { %s }','plain':'int F(%s) { %s }','static':'static int F(%s) { %s }','inline':'static inline int F(%s) { %s }','always':'static inline __attribute__((always_inline)) int F(%s) { %s }',
'proto first':'%P\nint F(%s) { %s }','static proto first':'static %P\nstatic int F(%s) { %s }','c99 inline':'inline int F(%s) { %s }\nextern %P','gnu inline':'extern inline __attribute__((gnu_inline)) int F(%s) { %s }\n%P\nstatic int (*keep)(%s) __attribute__((unused));',
'late':'static %P\nint later(int (*m)[3]);','proto twice':'%P\n%P\nint F(%s) { %s }','block proto':'int F(%s) { %s }'}
CALL={'direct':'r = F(%A);','twice':'r = F(%A); r = r * 10 + F(%A);','pointer':'__typeof__(F) *p = F; r = p(%A);','unevaluated':'r = (int)sizeof(F(%A));','loop':'for (int i = 0; i < 3; i++) r += F(%A);','block':'%P r = F(%A);','in size':'int z[F(%A)]; r = (int)sizeof z;'}
def unit(l,k,c):
    ps,ar,b=LIST[l]; pro='int F(%s);'%ps
    if k=='gnu inline': return None
    if k=='old-style':
        names=[re.search(r'\(\*(\w+)\)|(\w+)(\[.*\])*$',x.replace('(*(*h)','(*h)')) for x in ps.split(', ')]; names=[(m.group(1) or m.group(2)) if m else '?' for m in names]
        d='int F(%s) %s; { %s }'%(', '.join(names),ps.replace(', ','; '),b)
        if c in('block','late') or l in('tag','enumr'): return None
    else: d=KIND[k].replace('%P',pro)
    d=d.replace('(%s) {','(\0) {').replace('{ %s }','{ \1 }').replace('\0',ps).replace('\1',b)
    if l in('tag','enumr') and (pro in d or c=='block' or k=='late'): return None # its tag is another type in each list
    tail='static int F(%s) { %s }\n'%(ps,b) if k=='late' else ''
    call=CALL[c].replace('%A',ar).replace('%P',pro)
    main='int later(int (*m)[3]) { int r = 0; %s return r; }\n'%call
    return ('int printf(const char *, ...); static int fc, gc, m0[2][3]; static int f(void) { ++fc; return 3; } static int g(void) { ++gc; return 0; }\n%s\n%s%s'
            'int main(void) { static int m[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } }; int r = later(m); printf("%%d %%d %%d\\n", r, fc, gc); return 0; }\n')%(d,main,tail)
C=[(l,k,c,u) for l in LIST for k in KIND for c in CALL for u in [unit(l,k,c)] if u]
R={'clang':['clang','-w'],'gcc':['gcc','-w'],'clang2':['clang','-w','-O2']}
def run(i):
    f='%s/%d.c'%(D,i); open(f,'w').write(C[i][3]); r={}
    for k,v in list(R.items())+[(d,d.split(',')+['-w']) for d in sys.argv[1:]]:
        n=os.path.basename(k.split(',')[0]); o='%s/%d.%s'%(D,i,n); x=subprocess.run(v+['-c',f,'-o',o+'.o'],capture_output=True,text=True)
        if x.returncode: r[n]='refused '+x.stderr.split('\n')[0][-100:]; continue
        subprocess.run(['gcc',o+'.o','-o',o]); y=subprocess.run([o],capture_output=True,text=True); r[n]=y.stdout.strip() or 'signal %d'%y.returncode
    return r
with ThreadPoolExecutor(4) as ex: A=list(ex.map(run,range(len(C))))
n=bad=skip=0
for c,r in zip(C,A):
    if r['clang'][:7]=='refused' or r['clang']!=r['clang2'] : skip+=1; continue
    for k in r:
        if k in R: continue
        n+=1
        if r[k] not in(r['clang'],r['gcc']):
            bad+=1
            if 1: print(c[:3],k,r[k],'| clang',r['clang'],'| gcc',r['gcc'])
print(len(C),'units,',skip,'without one answer from clang,',n,'compared,',bad,'differ')
