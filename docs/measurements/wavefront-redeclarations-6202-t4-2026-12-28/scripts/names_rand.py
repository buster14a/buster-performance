# names_rand.py BINDIR N SEED [SHOW]: variables, parameters, typedefs and enumerators with the names of functions and objects that another file
# defines, and blocks that declare those again, call and read them. Each program is run and compared with clang's and gcc's.
import random,subprocess,sys,tempfile,os,atexit,shutil
from concurrent.futures import ThreadPoolExecutor
B,N,SEED=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); SHOW=int(sys.argv[4]) if len(sys.argv)>4 else 2
R=random.Random(SEED); D=tempfile.mkdtemp(dir='/dev/shm'); atexit.register(shutil.rmtree,D,True)
# name: result, parameters, whether `()` can declare it, arguments
F={'fa':('long','short a, signed char b',0,'({0}), ({0})'),'fb':('double','float a',0,'({0})'),'fc':('int','int a, long b',1,'({0}), ({0}) + 0L'),
   'fd':('unsigned char','long long a',0,'({0})'),'fe':('double','double a',1,'({0}) + 0.0'),'ff':('short','_Bool a, float b',0,'({0}), ({0})'),'fg':('long','int n, ...',0,'2, ({0}) + 0L, ({0}) + 0L')}
O={'oa':'long','ob':'signed char','oc':'double','od':'unsigned short'}
OTHER='''#include <stdarg.h>
long fa(short a, signed char b) { return a * 3 + b; } double fb(float a) { return a / 4; } int fc(int a, long b) { return a - (int)b * 2; }
unsigned char fd(long long a) { return (unsigned char)(a * 7); } double fe(double a) { return a * 1.5; } short ff(_Bool a, float b) { return (short)(a * 100 + b); }
long fg(int n, ...) { va_list ap; va_start(ap, n); long s = 0; while (n-- > 0) s = s * 5 + va_arg(ap, long); va_end(ap); return s; }
long oa = 1111; signed char ob = -7; double oc = 2.25; unsigned short od = 60000;
'''
def names(ps): return ', '.join(p.rsplit(' ',1)[0] if p!='...' else p for p in ps.split(', '))
def decl(n,block):
    if n in O: return 'extern %s %s;'%(O[n],n)
    r,ps,empty,_=F[n]; k=R.random()
    l='' if empty and k<.25 else names(ps) if k<.65 else ps
    return '%s%s %s(%s);'%(R.choice(['','extern ']),r,n,l)
def use(n,x): return 's = s * 31 + (long)%s;'%n if n in O else 's = s * 31 + (long)%s(%s);'%(n,F[n][3].format(x))
def unit():
    pool=R.sample(sorted(F),R.randint(1,3))+R.sample(sorted(O),R.randint(0,2)); out=['int printf(const char *, ...); long s;']; seen=set()
    def file_decls(p):
        for n in pool:
            if R.random()<p: out.append(decl(n,False)); seen.add(n)
    file_decls(.7)
    def body(d,vis,here):
        vis=dict(vis); here=set(here); q=[]
        for _ in range(R.randint(2,6)):
            n=R.choice(pool); r=R.random()
            if r<.25 and n not in here:
                here.add(n); k=R.random(); v=R.randint(1,90)
                if k<.6: vis[n]='v'; q.append('%s%s %s = %d;'%(R.choice(['','static ','volatile ']),R.choice(['int','long','char','double','short']),n,v))
                elif k<.8: vis[n]='v'; q.append('enum { %s = %d };'%(n,v))
                else: vis[n]='t'; q.append('typedef char %s[%d];'%(n,v))
            elif r<.5 and n not in here and d>0: here.add(n); vis[n]='f'; q.append(decl(n,True))
            elif r<.62 and d<3: q.append('{ '+body(d+1,vis,())+' }')
            elif r<.68 and d<3 and vis.get(n)=='v': q.append('for (int %s = 0; %s < 2; %s++) { %s }'%(n,n,n,body(d+1,{**vis,n:'v'},())))
            m=R.choice(pool); w=vis.get(m)
            if w=='f': q.append(use(m,R.choice(['x','s % 100','3'])))
            elif w=='v': q.append('s = s * 31 + (long)%s;'%m)
            elif w=='t': q.append('s = s * 31 + sizeof(%s);'%m)
        for m in pool:
            if vis.get(m)=='v': q.append('s = s * 31 + (long)%s;'%m)
            elif vis.get(m)=='t': q.append('s = s * 31 + sizeof(%s);'%m)
            elif vis.get(m)=='f' and R.random()<.5: q.append(use(m,'x'))
        return ' '.join(q)
    k=R.randint(1,3); ai=[]
    for i in range(k):
        q=R.choice(['static __attribute__((noinline)) ','static inline ','','static inline __attribute__((always_inline)) '])
        p=R.choice(pool); hide=R.random()<.35; ps='int x'+(', int %s'%p if hide else '')
        vis={n:'f' for n in seen}
        if hide: vis[p]='v'
        out.append('%svoid t%d(%s) { { %s } }'%(q,i,ps,body(1,vis,())) if R.random()<.5 else '%svoid t%d(%s) { %s }'%(q,i,ps,body(0,vis,{p} if hide else ())))
        ai.append('t%d(%d%s);'%(i,R.randint(1,9),', %d'%R.randint(1,9) if hide else '')); file_decls(.25)
    out.append('int main(void) { %s printf("%%ld", s); return 0; }'%' '.join(ai)); return '\n'.join(out)+'\n'
open(D+'/other.c','w').write(OTHER); subprocess.run(['clang','-c',D+'/other.c','-o',D+'/other.o'],check=True)
units=[unit() for _ in range(N)]
def go(i):
    f=D+'/%d.c'%i; open(f,'w').write(units[i]); v=[]
    for n,c in enumerate((['clang'],['gcc'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2'])):
        o=f+'.%d'%n
        r=subprocess.run(c+['-std=gnu17','-w','-c',f,'-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: v.append('NO '+(r.stderr.split('error: ')+['?'])[1][:90].split('\n')[0]); continue
        subprocess.run(['clang','-no-pie',o+'.o',D+'/other.o','-o',o+'.x'],capture_output=True)
        try: v.append(subprocess.run(['timeout','-s','KILL','1',o+'.x'],capture_output=True,text=True).stdout)
        except Exception as e: v.append(repr(e)[:60])
        for e in ('.o','.x'):
            if os.path.exists(o+e): os.unlink(o+e)
    return v
bad=differ=no=take=ran=0; found=[]
with ThreadPoolExecutor(4) as x: vs=list(x.map(go,range(N)))
for u,v in zip(units,vs):
    r=[x[:2]=='NO' for x in v]
    if r[0]!=r[1] or (not r[0] and v[0]!=v[1]): differ+=1; continue
    if r[0]:
        no+=1; take+=not r[2] or not r[3]; continue
    ran+=1
    if v[2]!=v[0] or v[3]!=v[0]: bad+=1; found.append((len(u),v,u))
for _,v,u in sorted(found,key=lambda q:q[0])[:SHOW]: print('BAD',v); print(u)
print('%d units: %d where clang and gcc differ, %d refused by both (we take %d), %d run alike, %d bad'%(N,differ,no,take,ran,bad))
