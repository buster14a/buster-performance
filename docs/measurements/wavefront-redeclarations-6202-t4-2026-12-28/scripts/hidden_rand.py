# hidden_rand.py BINDIR N SEED [SHOW]: bodies with local names around the first use of the file's declarations, whose lists name tags and enumerators
import random,subprocess,sys,tempfile,os,atexit,shutil
from concurrent.futures import ThreadPoolExecutor
B,N,SEED=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); SHOW=int(sys.argv[4]) if len(sys.argv)>4 else 2
R=random.Random(SEED); D=tempfile.mkdtemp(dir='/dev/shm'); atexit.register(shutil.rmtree,D,True)
T='LMNO'; E='ABCD'
def param(prev):
    r=R.random(); t=R.choice(T+'XY')
    if r<.45: return 'struct %s *'%t
    if r<.55: return 'struct %s { int m[%d]; } *'%(t,R.randint(1,5))
    if r<.65: return 'char (*)[sizeof(enum { %s = %d })]'%(R.choice(E),R.randint(1,9))
    if r<.8 and prev: return 'char (*)[sizeof(struct Z%d)]'%R.choice(prev)
    if r<.9: return 'int (*)(struct %s *)'%R.choice(T)
    return 'int'
def unit():
    o=['int printf(const char *, ...); unsigned long s; int never;']; prev=[]; calls=[]
    if R.random()<.5: o.append('struct %s { char f[%d]; };'%(R.choice(T),R.randint(20,40)))
    if R.random()<.5: o.append('enum { %s = %d };'%(R.choice(E),R.randint(20,40)))
    for i in range(R.randint(2,6)):
        ps=', '.join(param(prev) for _ in range(R.randint(1,3)))
        k=R.random()
        if k<.4: o.append('int g%d(%s);'%(i,ps)); calls.append('if (never) (void)&g%d;'%i)
        elif k<.6: o.append('static %sint g%d(%s) { return %d; }'%(R.choice(['inline ','inline __attribute__((always_inline)) ','']),i,', '.join((p.replace('(*)','(*p%d)'%j,1) if '(*)' in p else p+' p%d'%j) for j,p in enumerate(ps.split(', '))),i)); calls.append('s += g%d(%s);'%(i,', '.join('0' for _ in ps.split(', '))))
        else: o.append('struct Z%d { int (*m)(%s); char n[%d]; };'%(i,ps,R.randint(1,9))); prev.append(i); calls.append('s = s * 31 + sizeof(struct Z%d);'%i)
    def body(d,vis):
        vis=dict(vis); q=[]
        for _ in range(R.randint(2,7)):
            r=R.random()
            if r<.3:
                t=R.choice(T); 
                if ('l',t) in vis: continue
                vis['l',t]=1; vis[t]=1; q.append('struct %s { char m[%d]; };'%(t,R.randint(1,19)))
            elif r<.42:
                e=R.choice(E)
                if ('l',e) in vis: continue
                vis['l',e]=1; vis[e]=1; q.append('enum { %s = %d };'%(e,R.randint(1,19)))
            elif r<.7: q.append(R.choice(calls))
            elif r<.8 and d<2: q.append('{ '+body(d+1,{k:1 for k in vis if isinstance(k,str)})+' }')
            for t in T:
                if t in vis: q.append('s = s * 31 + sizeof(struct %s);'%t)
            for e in E:
                if e in vis: q.append('s = s * 31 + %s;'%e)
        return ' '.join(q)
    f={}
    for l in o:
        if l.startswith('struct') and l[7] in T: f[l[7]]=1
        if l.startswith('enum'): f[l[7]]=1
    n=R.randint(1,3)
    for i in range(n): o.append('static __attribute__((noinline)) void f%d(void) { %s }'%(i,body(0,f)))
    o.append('int main(void) { %s printf("%%lu", s); return 0; }'%' '.join('f%d();'%i for i in range(n)))
    return '\n'.join(o)+'\n'
units=[unit() for _ in range(N)]
def go(i):
    f=D+'/%d.c'%i; open(f,'w').write(units[i]); v=[]
    for n,c in enumerate((['clang'],['gcc'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2'])):
        o=f+'.%d'%n
        r=subprocess.run(c+['-std=gnu17','-w','-c',f,'-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: v.append('NO '+(r.stderr.split('error: ')+['?'])[1][:70].split('\n')[0]); continue
        subprocess.run(['clang','-Wl,--unresolved-symbols=ignore-all','-no-pie',o+'.o','-o',o+'.x'],capture_output=True)
        v.append(subprocess.run(['timeout','-s','KILL','1',o+'.x'],capture_output=True,text=True).stdout)
        for e in ('.o','.x'):
            if os.path.exists(o+e): os.unlink(o+e)
    return v
bad=differ=no=ran=0; found=[]
with ThreadPoolExecutor(4) as x: vs=list(x.map(go,range(N)))
for u,v in zip(units,vs):
    r=[x[:2]=='NO' for x in v]
    if r[0]!=r[1] or (not r[0] and v[0]!=v[1]): differ+=1; continue
    if r[0]: no+=1; continue
    ran+=1
    if v[2]!=v[0] or v[3]!=v[0]: bad+=1; found.append((len(u),v,u))
for _,v,u in sorted(found,key=lambda q:q[0])[:SHOW]: print('BAD',v); print(u)
print('%d units: %d where clang and gcc differ, %d refused by both, %d run alike, %d bad'%(N,differ,no,ran,bad))
