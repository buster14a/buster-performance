# ev.py: how often sizes are computed: forms x places, against clang and gcc
import subprocess,sys,itertools
S='/tmp/claude-0/s/121489920569/scratchpad'
T=['int (*)[f()]','int (*)[2][f()]','int (*)[f()][3]','int (*(*)(void))[f()]','int (*(*)[2])[f()]','__typeof__(p + g())','__typeof__(int (*)[f()])','__typeof__(a[g()]) *','Row *','__typeof__(*p) *','int (*)[n]','const int (*)[f()]','int (*(*)(int (*)[g()]))[f()]','__typeof__(p)','int (**)[f()]']
def D(t,x):
    # declarator with name x from a type name
    for pat in ('(*(*)','(*(','(**)','(*)'):
        pass
    if t.endswith('*') : return t+x
    if t.startswith('__typeof__'): return t+' '+x
    i={'(*(*)':0}.get(0)
    if '(*(*)' in t: return t.replace('(*(*)','(*(*'+x+')',1)
    if '(**)' in t: return t.replace('(**)','(**'+x+')',1)
    return t.replace('(*)','(*'+x+')',1)
P={
'cast':'q = (void *)(%T)p;','cast-twice':'q = (void *)(%T)(%T)p;','sizeof':'v = sizeof(%T);','sizeof-deref':'v = sizeof(*(%T)p);',
'decl':'%D(x) = (void *)p; q = (void *)x;','typedef':'typedef %D(X); X x = (void *)p; X y = x; q = (void *)y; v = sizeof(X);',
'auto':'__auto_type x = (%T)(void *)p; q = (void *)x;','typeof':'__typeof__(%T) x = (void *)p; q = (void *)x;','typeof-cast':'__typeof__((%T)(void *)p) x = (void *)p; q = (void *)x;',
'cl':'q = (void *)(%T){ (void *)p };','cl-addr':'q = *(void **)&(%T){ (void *)p };','va':'h(1, (void *)p);','alignof':'v = _Alignof(%T);',
'cond':'q = n > 5 ? (void *)(%T)p : (void *)p;','and':'v = n > 5 && (%T)p;','comma':'q = ((%T)p, (void *)p);','for':'for (%D(x) = (void *)p; v < 2; v++) q = (void *)x;',
'loop':'for (int i = 0; i < 3; i++) { %D(x) = (void *)p; q = (void *)x; }','generic':'v = _Generic((%T)p, default: 7);','stmt':'v = ({ %D(x) = (void *)p; x != 0; });',
'sizeof-stmt':'v = sizeof(({ %D(x) = (void *)p; *x; }));','arr-of':'%D(x[2]) = { (void *)p }; q = (void *)x[0];','static-assert':'_Static_assert(sizeof(%T) == 8, "");','arg':'k2((void *)(%T)p, n);','binary':'v = n + ((%T)p != 0) * n;',
'step':'v = (char *)((__typeof__((%T)p))(void *)p + 1) - (char *)p;','two':'%D(x) = (void *)p, z = 1; v = z; q = (void *)x;'.replace(', z = 1; v = z;',';'),
}
import re
def unit(t,pl):
    b=P[pl].replace('%T',t); b=re.sub(r'%D\((.*?)\)',lambda m:D(t,m.group(1)),b)
    if pl=='step' and '(*)(' in t: return None
    va='' if pl!='va' else 'static void h(int k, ...){ int n = 3; int a[2][n]; int (*p)[n] = a; typedef int Row[n]; __builtin_va_list ap; __builtin_va_start(ap,k); q = (void *)__builtin_va_arg(ap, %s); __builtin_va_end(ap); (void)sizeof(Row); (void)p; }'%t
    return '''int printf(const char *, ...); static int fc, gc; static void *q; static int f(void) { ++fc; return 3; } static int g(void) { ++gc; return 1; }
static void k2(void *a, int b) { (void)a; (void)b; } %s
int main(void) { int n = 3; int a[2][n]; int (*p)[n] = a; typedef int Row[n]; long v = 0; (void)sizeof(Row); %s printf("%%d %%d %%ld %%d\\n", fc, gc, v, q == (void *)a); return 0; }
'''%(va,b)
cases=[(t,pl,u) for t in T for pl in P for u in [unit(t,pl)] if u]
import os
from concurrent.futures import ThreadPoolExecutor
d=S+'/ev'; os.makedirs(d,exist_ok=True)
ccs={'clang':['clang','-w','-O0'],'gcc':['gcc','-w','-O0']}
drv=sys.argv[1:]
def run(i):
    t,pl,u=cases[i]; c='%s/%d.c'%(d,i); open(c,'w').write(u); r={}
    for k,v in ccs.items():
        e='%s/%d.%s'%(d,i,k); x=subprocess.run(v+[c,'-o',e],capture_output=True)
        r[k]=subprocess.run([e],capture_output=True,text=True).stdout.strip() if x.returncode==0 else 'refused'
    for k in drv:
        k,_,o=k.partition(','); n=os.path.basename(k)+os.path.basename(os.path.dirname(k)); ob='%s/%d.%s.o'%(d,i,n)
        x=subprocess.run([k]+(o.split() if o else [])+['-w','-c',c,'-o',ob],capture_output=True,text=True)
        if x.returncode: r[n]='refused '+x.stderr.strip().split('\n')[0][-90:]; continue
        subprocess.run(['gcc',ob,'-o',ob+'.x']); y=subprocess.run([ob+'.x'],capture_output=True,text=True); r[n]=y.stdout.strip() or 'signal %d'%y.returncode
    return r
with ThreadPoolExecutor(4) as ex: R=list(ex.map(run,range(len(cases))))
bad=0; tot=0
for (t,pl,u),r in zip(cases,R):
    for k in r:
        if k in ccs: continue
        tot+=1
        if r[k]!=r['clang'] and r[k]!=r['gcc'] and not (r[k].startswith('refused') and r['clang']=='refused'):
            bad+=1; print('%-14s %-34s %s: %s | clang %s | gcc %s'%(pl,t,k,r[k],r['clang'],r['gcc']))
print(tot,'cases',bad,'differ')
