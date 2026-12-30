import subprocess,sys,os
S=os.environ['S']; D=S+'/'+sys.argv[1]; bad=0
def rc(d,*a): return subprocess.run([D+'/'+d[0],*d[1:],'-w',*a],capture_output=True,text=True)
def unit(n,last,form):
    F={'proto':lambda i,b: f'int f{i}(register int x) {{ {b} }}','old':lambda i,b: f'int f{i}(x) register int x; {{ {b} }}','inline':lambda i,b: f'static inline int f{i}(register int x) {{ {b} }}','always':lambda i,b: f'static inline __attribute__((always_inline)) int f{i}(register int x) {{ {b} }}','two':lambda i,b: f'int f{i}(int y, register int x, register int z) {{ {b} }}'}[form]
    u='\n'.join(F(i,'return x;') for i in range(n-1))+'\n'+F(n-1,last)+'\n'
    return u+(f'int use(int x) {{ return f{n-1}(x{", 1, 2" if form=="two" else ""}); }}\n' if form in ('inline','always') else '')
for form in ('proto','old','inline','always','two'):
    for n in (1,2,31,32,33,63,64,65,66,127,128,129,500,3000):
        for last,ok in (('return *&x;',0),('{ int x = 1; return *&x; }',1),('int k = x; return *&k;',1)):
            open('u.c','w').write(unit(n,last,form))
            for d in (['buster-cc'],['buster-opt','-O2']):
                r=rc(d,'-c','u.c','-o','u.o')
                if (r.returncode==0)!=bool(ok): bad+=1; print(form,n,last,d[0],r.returncode,r.stderr[:100])
# batches: a header with such a function, units that use it or have one of their own
open('h.h','w').write('#ifndef H\n#define H\n'+'\n'.join(f'struct T{i} {{ int a; }}; extern int e{i};' for i in range(400))+'\nstatic inline int g(register int x) { return *&x; }\nstatic inline int ok(register int x) { return x; }\n#endif\n')
units={'a.c':('#include "h.h"\nint a(int v) { return v; }\n',1),'b.c':('#include "h.h"\nint b(int v) { return g(v); }\n',0),'c.c':('#include "h.h"\nint c(int v) { return ok(v); }\n',1),'d.c':('int d(register int v) { return *&v; }\n',0),'e.c':('int e(int v) { return *&v; }\n',1),'f.c':('#include "h.h"\nint ff(register int v) { return *&v; }\n',0)}
for k,(t,_) in units.items(): open(k,'w').write(t)
import itertools
for d in (['buster-cc'],['buster-opt','-O2']):
    for perm in list(itertools.permutations(units,3))+[('a.c','b.c','b.c'),('c.c','c.c','b.c'),('a.c','a.c','a.c')]:
        r=rc(d,'--lanes','1','-c',*dict.fromkeys(perm)); want={p for p in perm if not units[p][1]}; got={p for p in perm if p+':' in r.stderr or ('h.h:' in r.stderr and p=='b.c')}
        first=next((p for p in perm if p in want),None); g1=min(got,key=perm.index) if got else None
        if first!=g1: bad+=1; print('batch',d[0],perm,'want',first,'got',g1,r.stderr[:120].replace(chr(10),' | '))
print('wrong',bad)
