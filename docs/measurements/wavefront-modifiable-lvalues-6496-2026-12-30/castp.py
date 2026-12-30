import subprocess,itertools,sys
S='SCRATCH'; D=sys.argv[1]
H='struct S { int x; const int c; int *p; const int *q; struct S *n; const struct S *k; int a[3]; }; extern const int gci; extern int gi; extern int *const *pcp; extern const int *cq; extern const struct S *cs; extern struct S *ps; extern const struct S gcs; extern struct S gs; extern int *const cp; extern const int ca[3];\n'
C=['(int *)','(const int *)','(int **)','(int *const *)','(struct S *)','(char *)','(volatile int *)']
O=['&gci','*pcp','cq','&cs->x','&cs->c','cs->p','cs->q','&ps->c','&gcs.x','ps','cp','*&cp','ca','&ca[1]','&*cq','(int *)cq','(&gci)','(*pcp)','(cq)','(&cs->a[1])','cs->a','&cs->n->c','ps->k','&(ps->k->x)','(cq + 1)','&(*cs).x']
F=['if (i) %s = 1;','%s += 2;','%s++;','++%s;','i = (%s = 3);','for (; i; i--) %s = 0;','while (i--) %s -= 1;','else_: %s = 4;']
P=['*%c%o','**%c%o','(*%c%o)','%c%o','*(%c%o)','(%c%o)[1]','*%c*%o']
rows=[]
for c,o,p,f in itertools.product(C,O,P,F): rows.append(f%p.replace('%c',c).replace('%o',o))
def lines(cmd): 
    r=subprocess.run(cmd,capture_output=True,text=True); return r.stderr+r.stdout
import re
src=H+''.join('void f%d(int i) { %s }\n'%(n,b) for n,b in enumerate(rows)); open(S+'/t/cp.c','w').write(src)
e=lines(['clang','-fsyntax-only','-w','-ferror-limit=0','-Wno-error=int-conversion','-Wno-error=incompatible-pointer-types',S+'/t/cp.c']); bad={int(m[1])-2 for m in re.finditer(r'cp\.c:(\d+):\d+: error',e)}
good=[n for n in range(len(rows)) if n not in bad]; print(len(rows),'rows,',len(good),'valid')
def ok(ns):
    open(S+'/t/cp1.c','w').write(H+''.join('void f%d(int i) { %s }\n'%(n,rows[n]) for n in ns)); return subprocess.run([S+'/'+D,'-c','-w','-Wno-error=int-conversion','-Wno-error=incompatible-pointer-types',S+'/t/cp1.c','-o','/dev/null'],capture_output=True).returncode==0
def find(ns):
    if ok(ns): return []
    if len(ns)==1: return ns
    h=len(ns)//2; return find(ns[:h])+find(ns[h:])
f=find(good); print('refuses',len(f),'valid'); [print('  ',rows[n]) for n in f[:12]]
import random; random.seed(1); b=random.sample(sorted(bad),min(1200,len(bad))); m=[n for n in b if ok([n])]; print('accepts',len(m),'of',len(b),'invalid'); [print('  ',rows[n]) for n in m[:12]]
