# slots.py DRIVER: every kind of value, of types that lie in a slot and of one that doesn't, as the target of every store: accept or refuse as clang does
import subprocess,itertools,sys,re
S='SCRATCH/'
T=['long double','__int128','_Complex double','_Complex float','struct S','double','int','int *','V','_Complex long double']
E=['x','(x)','*p','(*p)','p[1]','a[1]','a[i]','(a + 1)[i]','*(a + 1)','*&x','(*&x)','x + y','x - y','x * y','x * *p','*p * x','x * a[1]','a[1] * *p','-x','-*p','+x','+*p','~x','!x','++x','++*p','--*p','x++','(*p)++','*p++','*++p','*--p','(T)x','(T)*p','(T)y','(T *)p','*(T *)p','*(T *)a','*(T *)*pp','**pp','*pp[1]','(*pp)[1]','f()','*g()','g()[1]','(*g)()','i ? x : y','(i ? x : y)','*(i ? p : a)','(i ? p : a)[1]','(x, y)','(i, *p)','x, y','x = y','(x = y)','*p = y','x += y','(x += y)','({ x; })','({ *p; })','*({ p; })','(T){ 0 }','__extension__ x','__extension__ *p','__real__ x','__imag__ *p','h.m','(h).m','q->m','(*q).m','(&h)->m','k().m','(k()).m','(h = h2).m','(i ? h : h2).m','(i, h).m','h.n[1]','q->n[i]','*q->n','*h.n','k().n[1]','x == y','x && y','x < *p','*p == x','x * -y','y ** pp[0]','-**pp','++**pp','x + *p','x - *p','*p - x','*p & x','x & *p','x % *p','*p << 1','x / *p','*p / *a']
O=['%s = y;','(%s) = y;','%s += y;','%s *= 2;','%s++;','(%s)++;','++%s;','--(%s);','&%s;','&(%s);','z(&%s);','z(&(%s), &x);','if (i) %s = y;','while (i) (%s) = y;','i ? (%s = y) : y;','j = sizeof(%s = y);','__typeof__(%s = y) *w;','for (; i; %s = y) ;','x = %s = y;','x = (%s) = y;','if (z(1)) *p = y; else %s = y;']
H='struct S { long a, b, c; }; typedef float V __attribute__((vector_size(16)));\n'
def run(D,t):
    pre=H+'typedef %s T; struct H { T m; T n[3]; }; T f(void); T *g(void); struct H k(void); int z();\n'%t; n0=pre.count('\n')+1
    R=[o%e for e in E for o in O]
    L=['void f%d(T x, T y, T *p, T *a, T **pp, int i, int j, struct H h, struct H h2, struct H *q) { %s }'%(n,b) for n,b in enumerate(R)]
    bad=set()
    for c in range(0,len(R),21):
        ns=range(c,min(c+21,len(R))); open(S+'t/sl.c','w').write(pre+'\n'.join(L[n] for n in ns)+'\n')
        r=subprocess.run(['clang','-fsyntax-only','-w','-ferror-limit=0',S+'t/sl.c'],capture_output=True,text=True)
        if 'PLEASE submit' in r.stderr:
            for n in ns: 
                open(S+'t/sl.c','w').write(pre+L[n]+'\n'); q=subprocess.run(['clang','-fsyntax-only','-w',S+'t/sl.c'],capture_output=True,text=True)
                if q.returncode: bad.add(n)
        else: bad|={c+int(m[1])-n0 for m in re.finditer(r'sl\.c:(\d+):\d+: error',r.stderr)}
    good=[n for n in range(len(R)) if n not in bad]
    def ok(ns):
        open(S+'t/sl1.c','w').write(pre+'\n'.join(L[n] for n in ns)+'\n'); return subprocess.run([S+D,'-c','-w',S+'t/sl1.c','-o','/dev/null'],capture_output=True).returncode==0
    def find(ns):
        if not ns or ok(ns): return []
        if len(ns)==1: return ns
        h=len(ns)//2; return find(ns[:h])+find(ns[h:])
    f=find(good); m=[n for n in sorted(bad) if ok([n])]
    print(f'{t}: {len(R)} rows, {len(good)} valid; refuses {len(f)} {[R[n] for n in f[:5]]}; accepts {len(m)} {[R[n] for n in m[:14]]}',flush=True); return len(f),len(m)
if __name__=='__main__':
    t=[run(sys.argv[1],x) for x in (sys.argv[2:] or T)]; print(sys.argv[1],'refuses',sum(a for a,b in t),'accepts',sum(b for a,b in t))
