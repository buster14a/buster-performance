# scopegen.py SEED COUNT DIR...: const objects whose scopes end, and parameters or objects of the same name afterwards, in every way that a text is read again; against clang
import sys,random,subprocess,os,collections
from concurrent.futures import ThreadPoolExecutor
seed,N=int(sys.argv[1]),int(sys.argv[2]); dirs=sys.argv[3:]
def prog(sd):
    r=random.Random(sd); F=[]; H=[]
    P=lambda n,q:''.join('int %s%d, '%(q,i) for i in range(n))
    def note(k,v):   # an expression or statement that notes k = v and makes something ask for it; leaves no name behind
        f=r.randrange(8); s='s%d'%r.randrange(10**6)
        if f==7:
            nm='has%s'%s; (H if r.random()<.5 else F).append('__attribute__((always_inline)) static inline int %s(int y) { const int %s = %d; static int %s = %s; return %s + y; }'%(nm,k,v,s,k,s)); return 'x += %s(%d);'%(nm,r.randrange(9))
        if f==0: return '{ const int %s = %d; static int %s = %s; x += %s; }'%(k,v,s,k,s)
        if f==1: return 'x += ({ const int %s = %d; static int %s = %s + 1; %s; });'%(k,v,s,k,s)
        if f==2: return 'for (const int %s = %d; x < 0;) { static int %s = %s; x += %s; }'%(k,v,s,k,s)
        if f==3: return '{ int y = 1; { const int %s = %d, z = %s * 2; static int %s = z; x += %s + y; } }'%(k,v,k,s,s)
        if f==4: return 'x += sizeof(int[({ const int %s = %d; %s; }) ? 2 : 2]) + ({ const int %s = %d; int a[%s]; (int)sizeof a; });'%(k,v,k,k,v,k)
        if f==5: return 'x += x > 5 ? ({ const int %s = %d; static int %s = %s; %s; }) : 3;'%(k,v,s,k,s)
        return '{ static const int %s = %d; static int %s = %s; x += %s; }'%(k,v,s,k,s)
    def ask(k,i):     # an expression with a parameter k in a list, whose size would show a stale value
        pre=P(r.randrange(4),'q'); L='%sconst int %s, int (*)[__builtin_constant_p(%s) ? 1 : 2]'%(pre,k,k); n=pre.count(',')
        T='int (*)(%sint, int (*)[%%d])'%('int, '*n); f=r.randrange(5)
        G=lambda e:'_Generic(%s, %s: 100, %s: 200, default: 300)'%(e,T%1,T%2)
        if f==0: return 'x += %s;'%G('(int (*)(%s))0'%L)
        if f==1: return '{ int proto%d(%s); x += %s; }'%(i,L,G('&proto%d'%i))
        if f==2: return '{ typedef int F(%s); F* p = 0; x += %s + (p != 0); }'%(L,G('p'))
        if f==3: return 'x += (int)sizeof(char[%s]);'%G('(int (*)(%s))0'%L)
        nm='kept%d'%i; (H if r.random()<.5 else F).append(r.choice(['','__attribute__((always_inline)) '])+'static inline int %s(%sconst int %s, int (*a)[__builtin_constant_p(%s) ? 1 : 2]) { return (int)sizeof *a + %s; }'%(nm,pre,k,k,k))
        return '{ static int rows[2][2]; x += %s(%s%d, (void*)rows); }'%(nm,'1, '*n,r.randrange(9))
    body=[]; k='k'
    for i in range(r.randint(2,5)):
        body.append(note(r.choice(['k','k','n']),r.randint(2,9)) if r.random()<.55 else ask(r.choice(['k','k','n']),i+100*(sd%1000)))
    keep=r.random()<.4
    if keep: body.insert(r.randrange(len(body)+1),'const int outer = %d; static int os = outer; x += os;'%r.randint(2,9)); body.append('{ static int again = outer * 3; x += again; }') 
    if r.random()<.3: F.append('static inline int before(void) { const int k = 5; static int s = k; return s; }'); body.append('x += before();')
    fn='int f%d(int x) { %s return x; }'%(sd,' '.join(body))
    return H,F,fn
def one(sd):
    import tempfile
    d=tempfile.mkdtemp(dir='/dev/shm/sg'); H,F,fn=prog(sd); r=random.Random(sd+7)
    open(d+'/h.h','w').write('\n'.join(H)+'\n'); open(d+'/t.c','w').write('#include "h.h"\n'+'\n'.join(F)+'\n'+fn+'\nint printf(const char*, ...);\nint main(void) { printf("%%d %%d\\n", f%d(1), f%d(7)); return 0; }\n'%(sd,sd))
    out={}
    for n,c in [('clang',['clang','-O1'])]+[('%s %s'%(os.path.basename(x),l),[x+'/buster-cc'] if l=='cc' else [x+'/buster-opt','-'+l]) for x in dirs for l in ('cc','O1','O2')]:
        q=subprocess.run([*c,'-w','-c',d+'/t.c','-o',d+'/t.o'],capture_output=True,text=True)
        if q.returncode: out[n]='ERR '+(q.stderr.split('error: ')[-1].split('\n')[0][:90]); continue
        if subprocess.run(['clang',d+'/t.o','-o',d+'/t'],capture_output=True).returncode: out[n]='LINK'; continue
        out[n]=subprocess.run([d+'/t'],capture_output=True,text=True).stdout.strip()
    subprocess.run(['rm','-rf',d]); return sd,out,fn
os.makedirs('/dev/shm/sg',exist_ok=True); c=collections.Counter(); show=int(os.environ.get('SHOW','4'))
with ThreadPoolExecutor(int(os.environ.get('JOBS','4'))) as ex:
    for sd,o,fn in ex.map(one,range(seed*100000,seed*100000+N)):
        w=o['clang']
        if w.startswith('ERR'): c['refused by clang']+=1; continue
        c['valid']+=1
        for k,v in o.items():
            if k!='clang':
                c[k+(' right' if v==w else ' refuses' if v.startswith('ERR') else ' WRONG')]+=1
                if v!=w and show>0 and k.split()[0]==os.path.basename(dirs[-1]): show-=1; print(sd,k,v,'clang',w,'\n  ',fn[:600])
print(dict(c))
