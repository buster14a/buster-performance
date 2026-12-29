# stmts_rand.py BINDIR N SEED [SHOW]: tags and enumerators that the headers and the unbraced bodies of statements declare, by what the program prints.
import random,subprocess,sys,tempfile,os
from concurrent.futures import ThreadPoolExecutor
B,N,SEED=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); SHOW=int(sys.argv[4]) if len(sys.argv)>4 else 3
R=random.Random(SEED); D=tempfile.mkdtemp(dir='/dev/shm'); import atexit,shutil; atexit.register(shutil.rmtree,D,True)
def define():
    k=R.random()
    if k<.45: return 'enum %s { %s = %d }'%(R.choice(['','','','E']),R.choice('ABCD'),R.randint(1,90))
    t=R.choice('STUV'); return '%s %s { char m[%d]; }'%('union' if t=='U' else 'struct',t,R.randint(1,60)) if R.random()<.97 else R.choice(['struct A { int B; }','union S { char m[9]; }'])
def use():
    return R.choice(['A','B','C','D','sizeof(struct S)','sizeof(struct T)','sizeof(union U)','sizeof(struct V)','3'])
def ex(d=0):
    r=R.random()
    if r<.35: return 'sizeof(%s)'%define()
    if r<.7: return use()
    if r<.8 and d<2: return '%s + %s'%(ex(d+1),ex(d+1))
    if r<.86: return '({ %s; r += %s; %s; })'%(define(),use(),use())
    if r<.92: return 'in(%s)'%use()
    return 's %% %d'%R.randint(2,9)
def simple(): return R.choice(['s += %s;'%ex(),'s = s * 3 + %s;'%ex(),'s ^= %s;'%ex()])
def stmt(d):
    r=R.random()
    if d>3 or r<.3: return simple()
    if r<.5:
        t='if (%s) %s'%(R.choice([ex(),ex()+' > %d'%R.randint(1,50),ex()+' == %d'%R.randint(1,50)]),stmt(d+1))
        return t+(' else '+stmt(d+1) if R.random()<.6 else '')
    if r<.6: return 'while (i++ < %d && %s) %s'%(R.randint(1,3),ex(),stmt(d+1))
    if r<.68: return 'do %s while (i++ < %d + 0 * %s);'%(stmt(d+1),R.randint(1,3),ex())
    if r<.76: return 'for (%s; i < 2; i += 1 + 0 * %s) %s'%(R.choice(['i = 0 * '+ex()]) ,ex(),stmt(d+1))
    if r<.83: return 'switch (%s & 3) { case 0: %s break; case 1: %s default: %s }'%(ex(),stmt(d+1),stmt(d+1),stmt(d+1))
    return '{ '+(define()+'; ' if R.random()<.4 else '')+' '.join(stmt(d+1) for _ in range(R.randint(1,3)))+' }'
def unit():
    o=['typedef unsigned long W; int printf(const char *, ...); static W s = 1, r;',
       'enum E { A = 91, B = 92, C = 95, D = 96 }; struct S { char m[93]; }; struct T { char m[94]; }; union U { char m[97]; }; struct V { char m[98]; };',
       'static inline __attribute__((always_inline)) W in(W a) { if (sizeof(enum { A = 5 }) == a) a += A; return a + A + sizeof(struct S { char m[7]; }); }']
    n=R.randint(1,3)
    for f in range(n):
        o.append('%svoid f%d(void) { int i = 0; %s s += A + B * 2 + sizeof(struct S) * 3 + sizeof(struct T) + (C + D * 2 + sizeof(union U) * 3 + sizeof(struct V)) * 1000; }'%(R.choice(['static ','static __attribute__((noinline)) ','']),f,' '.join(stmt(0) for _ in range(R.randint(1,4)))))
    o.append('int main(void) { %s printf("%%lu %%lu", s, r); return 0; }'%' '.join('f%d();'%f for f in range(n)))
    return '\n'.join(o)+'\n'
units=[unit() for _ in range(N)]
def go(i):
    f=D+'/%d.c'%i; open(f,'w').write(units[i]); v=[]
    for n,c in enumerate((['clang'],['gcc'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2'])):
        o=f+'.%d'%n
        r=subprocess.run(c+['-std=gnu17','-w','-c',f,'-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: v.append('NO '+r.stderr.split('error: ')[-1][:60].split('\n')[0]); continue
        subprocess.run(['clang',o+'.o','-o',o+'.x'],capture_output=True)
        try: v.append(subprocess.run(['timeout','-s','KILL','1',o+'.x'],capture_output=True,text=True).stdout)
        except subprocess.TimeoutExpired: v.append('TIME')
        for e in ('.o','.x'):
            if os.path.exists(o+e): os.unlink(o+e)
    return v
bad=differ=no=ran=0; found=[]
with ThreadPoolExecutor(4) as ex_: vs=list(ex_.map(go,range(N)))
for u,v in zip(units,vs):
    r=[x[:2]=='NO' for x in v]
    if r[0]!=r[1] or (not r[0] and v[0]!=v[1]) or v[0]=='TIME': differ+=1; continue
    if r[0]: no+=1; continue
    ran+=1
    if v[2]!=v[0] or v[3]!=v[0]:
        bad+=1
        found.append((len(u),v,u))
for _,v,u in sorted(found,key=lambda q:q[0])[:SHOW]: print('BAD',v); print(u)
print('%d units: %d where clang and gcc differ, %d refused by both, %d run alike, %d bad'%(N,differ,no,ran,bad))
