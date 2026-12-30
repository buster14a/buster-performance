# regnames.py CC OPT CLANG: `register` in every place of a parameter list, crossed with declarators, functions' names in parentheses and kinds of functions; clang decides
import sys,subprocess,itertools,os
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; W=S+'/t/regn'; os.makedirs(W,exist_ok=True); CC,OPT,CL=sys.argv[1:4]
decl=['int x','int (x)','int ((x))','int *x','int *(x)','int (*x)','int (*(x))','int x[3]','int (x)[3]','int (*x)[3]','int (*x)(int)','int x(int)','int (x)(int)','int (*x)(int y)','int (*(*x)(int y))(int)','const int (x)','int const x','T x','T (x)','T *(x)','const T x','U x','struct S x','struct S (x)','struct S { int m; } x','enum { Q } x','enum E { R } (x)','__typeof__(int) x','__typeof__(*z) x','__typeof__(int) (x)','int x __attribute__((unused))','int (x) __attribute__((unused))','int __attribute__((unused)) x','unsigned (x)','x','int (*)(int x), int x','int (*c)(int x), int x', 'int x, int (*c)(register int x)','int']
other=['int (*c)(register int x), int x','int c(register int x), int x','int (*c)(register int (x)), int (x)']
names=['int f(%s)','int (f)(%s)','int ((f))(%s)','int *(f)(%s)','int (*f(%s))(void)','int (*(f)(%s))(void)','int (*(f(%s)))(void)','__typeof__(int) (f)(%s)','__attribute__((noinline)) int f(%s)']
kinds=['','static ','static inline ','static inline __attribute__((always_inline)) ']
tails=['',' __attribute__((unused))']
rows=[]
def body(n,use):
    r='0' if '*' in n else '0'
    return '{ (void)(%s); return %s; }'%(use,r)
for n,k in itertools.product(names,kinds):
    lists=[('register '+d) for d in decl]+['int z0, register '+d for d in decl]+['register const '+d for d in ('T x','int (x)')]+[d for d in decl if d!='int']+other
    for l in lists:
        for use in ('&x','&(x)','x'):
            rows.append(f'typedef int T; typedef struct {{ int m; }} U; int *z; {k}{n%l} {body(n,use)} int x2(void) {{ return (int)(long)(void*)f; }}')
    for l,d in (('x','register int (x);'),('x','register int x;'),('y, x','int y; register int *(x);'),('y, x','register int y; int x;'),('y, x','register int (y), (x);'),('c, x','int (*c)(register int x); int x;'),('x','register T (x);'),('x','T x;')):
        for use in ('&x','x'): rows.append(f'typedef int T; {k}{n%l} {d} {body(n,use)} int x2(void) {{ return (int)(long)(void*)f; }}')
    for t in tails[1:]:
        for l in ('register int x','register int (x)'):
            rows.append(f'{k}{n%l}{t}; {k}{n%l} {body(n,"&x")} int x2(void) {{ return (int)(long)(void*)f; }}')
            rows.append(f'{k}{n%l}; {k}{n%l.replace("register ","")} {body(n,"&x")} int x2(void) {{ return (int)(long)(void*)f; }}')
rows=list(dict.fromkeys(rows))
def one(i):
    f=f'{W}/{i}.c'; open(f,'w').write(rows[i]+'\n'); r=[subprocess.run([*c,'-w',f],capture_output=True,text=True) for c in ([CL,'-std=gnu17','-fsyntax-only'],[CC,'-c','-o',f+'.o'],[OPT,'-O2','-c','-o',f+'.p'])]
    for z in (f,f+'.o',f+'.p'):
        if os.path.exists(z): os.unlink(z)
    c=[x.returncode!=0 for x in r]; return None if c[0]==c[1]==c[2] else (c,rows[i],r[0].stderr.split('\n')[0][-90:],(r[1].stderr or r[2].stderr).split('\n')[0][-90:])
with ThreadPoolExecutor(4) as X: A=list(X.map(one,range(len(rows))))
B=[a for a in A if a]; print(len(rows),'functions; wrong',len(B)); [print(b) for b in B[:int(sys.argv[4]) if len(sys.argv)>4 else 12]]
