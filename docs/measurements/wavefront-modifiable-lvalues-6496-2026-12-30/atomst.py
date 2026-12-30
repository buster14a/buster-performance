import subprocess,itertools,sys,re
S='SCRATCH/'
H='struct A { long a, b, c; }; struct M { _Atomic const long double cm; _Atomic long double m; int *_Atomic const cp; int *_Atomic p; const _Atomic int ci; _Atomic int i; }; extern struct M gm; extern const struct M cgm; extern const _Atomic long double cl; extern _Atomic long double l; extern int *_Atomic const cp; extern int *_Atomic p; extern const _Atomic __int128 cq; extern _Atomic __int128 q; extern const _Atomic int ci; extern _Atomic int i; extern const _Atomic double cd; extern _Atomic const struct A ca; extern _Atomic struct A a; extern const _Atomic long double *pl; extern _Atomic long double *pm;\n'
O=['cl','l','cp','p','cq','q','ci','i','cd','ca','a','*pl','*pm','pl[1]','pm[1]','gm.cm','gm.m','gm.cp','gm.p','gm.ci','cgm.m','cgm.p','cgm.i','(cl)','(l)','(cp)','(p)','(0, l)','(0, p)','(1 ? l : l)','(long double)l','(int *)p']
F=['%s++;','++%s;','%s--;','--(%s);','(%s)++;','%s = 1;','%s += 1;','%s -= 1;','j = (%s++, 1);','(%s = 1) = 2;','(%s++) = 1;','++%s = 1;','(%s += 1)++;','&%s;','j = sizeof(%s++);']
R=[f%o for o in O for f in F]
src=H+''.join('void f%d(int j) { %s }\n'%(n,b) for n,b in enumerate(R)); open(S+'t/at.c','w').write(src)
e=subprocess.run(['clang','-fsyntax-only','-w','-ferror-limit=0','-Wno-error=int-conversion',S+'t/at.c'],capture_output=True,text=True).stderr
bad={int(m[1])-2 for m in re.finditer(r'at\.c:(\d+):\d+: error',e)}
def ok(n):
    open(S+'t/at1.c','w').write(H+'void f(int j) { %s }\n'%R[n]); r=subprocess.run([S+sys.argv[1],'-c','-w','-Wno-error=int-conversion',S+'t/at1.c','-o','/dev/null'],capture_output=True,text=True); return r.returncode==0,(r.stderr+r.stdout)[-90:].strip()
m=[];f=[]
for n in range(len(R)):
    k,t=ok(n)
    if k and n in bad: m.append(R[n])
    if not k and n not in bad: f.append((R[n],t))
print(sys.argv[1],len(R),'rows',len(bad),'invalid; accepts',len(m),m[:40],'refuses',len(f)); [print('  ',x) for x in f[:14]]
