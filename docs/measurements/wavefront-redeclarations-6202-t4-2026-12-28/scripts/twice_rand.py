# twice_rand.py BINDIR N SEED [SHOW]: expressions that declare tags and enumerators and use them, in every place that takes a constant or a value
import random,subprocess,sys,tempfile,os
from concurrent.futures import ThreadPoolExecutor
B,N,SEED=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); SHOW=int(sys.argv[4]) if len(sys.argv)>4 else 2
R=random.Random(SEED); D=tempfile.mkdtemp(dir='/dev/shm'); import atexit,shutil; atexit.register(shutil.rmtree,D,True)
def define():
    if R.random()<.5: return 'enum { %s = %s }'%(R.choice('AB'),R.randint(1,9) if R.random()<.7 else ex(2,True))
    return 'struct %s { char m[%d]; }'%(R.choice('ST'),R.randint(1,9))
def ex(d,const):
    r=R.random()
    if d>2 or r<.2: return R.choice(['A','B','(int)sizeof(struct S)','(int)sizeof(struct T)',str(R.randint(1,5))])
    if r<.45: return '(int)sizeof(%s)'%define()
    if r<.65: return '%s + %s'%(ex(d+1,const),ex(d+1,const))
    if r<.72: return '(int)(%s * 1.0)'%('('+ex(d+1,const)+')')
    if r<.78: return '(1.5 > 1 ? %s : %s)'%(ex(d+1,const),ex(d+1,const))
    if r<.84: return '(%s ? %s : %s)'%(ex(d+1,const),ex(d+1,const),ex(d+1,const))
    if r<.88: return '(%s && %s)'%(ex(d+1,const),ex(d+1,const))
    if r<.91: return '(int)_Alignof(%s)'%define()
    if r<.94: return '(int)sizeof(char[%s])'%ex(d+1,const)
    if r<.955: return '(int)(sizeof (char[%s]){ 0 })'%ex(d+1,const)
    if const: return '%s * %s'%('('+ex(d+1,const)+')',R.randint(1,3))
    return R.choice(['(int)sizeof(__typeof__(char[%s]))'%ex(d+1,const),'(int)(long)(char (*)[%s])%d'%(ex(d+1,const),R.randint(1,9)),'_Generic((char (*)[%s])0, char (*)[25]: 1, char (*)[26]: 2, char (*)[27]: 3, default: 4)'%ex(d+1,True),'n','f(%s)'%ex(d+1,const),'(n, %s)'%ex(d+1,const),'(n += %s)'%ex(d+1,const),'(int)sizeof(char[n + %s])'%ex(d+1,const)])
use='s = s * 31 + A + B * 3 + sizeof(struct S) * 5 + sizeof(struct T) * 7;'
def stmt():
    c=ex(0,True); v=ex(0,False); r=R.randint(0,17)
    return ['static char a[%s]; s += sizeof a;'%c,'char a[%s]; s += sizeof a;'%c,'char a[%s]; s += sizeof a;'%v,'enum { L = %s }; s += L;'%c,
      'static int x = %s; s += x;'%c,'static double x = %s; s += (int)x;'%c,'int x = %s; s += x;'%v,'switch (n) { case %s: s += 1; default: s += 2; }'%c,
      'struct { int b : 1 + (%s) %% 2; long c; } x; s += sizeof x;'%c,'_Static_assert(%s >= 0, "");'%c,'static int x[60] = { [(%s) %% 60] = 1, 2 }; for (int i = 0; i < 60; i++) s = s * 3 + x[i];'%c,
      'int x[60] = { [(%s) %% 60] = 1, 2 }; for (int i = 0; i < 60; i++) s = s * 3 + x[i];'%c,'s += %s;'%v,'static long x[2] = { %s, %s }; s += x[0] * 9 + x[1];'%(c,ex(1,True)),
      'long x[2] = { %s, %s }; s += x[0] * 9 + x[1];'%(v,ex(1,False)) if '+=' not in v else 's += %s;'%c,'static struct { int a; double b; } x = { .b = %s }; s += (int)x.b;'%c,'s += __builtin_constant_p(%s) * 0;'%c,
      'typedef char Q[%s]; s += sizeof(Q);'%c][r]
def unit():
    return ('int printf(const char *, ...); enum { A = 21, B = 22 }; struct S { char m[23]; }; struct T { char m[24]; }; unsigned long s;\nstatic __attribute__((noinline)) int f(int a) { return a + 1; }\n'+
        '\n'.join('static __attribute__((noinline)) void g%d(int n) { { %s %s } %s }'%(i,stmt(),use,use) for i in range(4))+'\nint main(void) { '+' '.join('g%d(%d);'%(i,i+1) for i in range(4))+' printf("%lu", s); return 0; }\n')
units=[unit() for _ in range(N)]
def go(i):
    f=D+'/%d.c'%i; open(f,'w').write(units[i]); v=[]
    for n,c in enumerate((['clang'],['gcc'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2'])):
        o=f+'.%d'%n
        r=subprocess.run(c+['-std=gnu17','-w','-c',f,'-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: v.append('NO '+(r.stderr.split('error: ')+['?'])[1][:70].split('\n')[0]); continue
        subprocess.run(['clang',o+'.o','-o',o+'.x'],capture_output=True)
        try: v.append(subprocess.run(['timeout','-s','KILL','1',o+'.x'],capture_output=True,text=True).stdout)
        except subprocess.TimeoutExpired: v.append('TIME')
        for e in ('.o','.x'):
            if os.path.exists(o+e): os.unlink(o+e)
    return v
bad=differ=no=ran=0; found=[]
with ThreadPoolExecutor(4) as x: vs=list(x.map(go,range(N)))
for u,v in zip(units,vs):
    r=[x[:2]=='NO' for x in v]
    if r[0]!=r[1] or (not r[0] and v[0]!=v[1]) or v[0]=='TIME': differ+=1; continue
    if r[0]: no+=1; continue
    ran+=1
    if v[2]!=v[0] or v[3]!=v[0]: bad+=1; found.append((len(u),v,u))
for _,v,u in sorted(found,key=lambda q:q[0])[:SHOW]: print('BAD',v); print(u)
print('%d units: %d where clang and gcc differ, %d refused by both, %d run alike, %d bad'%(N,differ,no,ran,bad))
