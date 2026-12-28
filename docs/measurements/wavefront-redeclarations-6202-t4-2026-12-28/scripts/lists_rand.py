# lists_rand.py BINDIR N SEED [SHOW]: tags and enumerators that parameter lists declare, values and refusals against clang and gcc.
# With VM=1, two parameters of five have a size that a function's entry computes, with definitions in front of and behind the call.
import random,subprocess,sys,tempfile,os
B,N,SEED=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); SHOW=int(sys.argv[4]) if len(sys.argv)>4 else 5
R=random.Random(SEED); D=tempfile.mkdtemp(dir='/dev/shm')
T=['char','short','int','long']
# A scope: the kind of each tag, whether it has a body there, and the enumerators.
class Sc:
    def __init__(o,up=None): o.up=up; o.tags={}; o.enums=set(); o.done=set()
    def kind(o,t): return o.tags.get(t) or (o.up.kind(t) if o.up else None)
    def full(o,t): return t in o.done if t in o.tags else (o.up.full(t) if o.up else False)
    def has(o,e): return e in o.enums or (o.up.has(e) if o.up else False)
SLIP=0.02 # how often a rule is broken
def body(k,sc):
    if k!='enum': return '{ '+' '.join('%s m%d[%d];'%(R.choice(T),i,R.randint(1,5)) for i in range(R.randint(1,3)))+' }'
    free=[e for e in 'AB' if e not in sc.enums or R.random()<SLIP]
    e=R.choice(free); sc.enums.add(e); return '{ %s = %d }'%(e,R.randint(1,90))
def define(sc,plain=False):
    ks=['struct','union','struct','enum'] if any(e not in sc.enums for e in 'AB') else ['struct','union']
    t=R.choice('ST'); k=R.choice(ks)
    if t in sc.done and R.random()>SLIP: t=''
    elif t in sc.tags and R.random()>SLIP: k=sc.tags[t]
    if k=='enum' and all(e in sc.enums for e in 'AB'): k='struct'; t=t if t not in sc.tags else ''
    if t=='' and plain and k!='enum': k='struct'; t='U%d'%R.randint(0,99999)
    if t in 'ST' and t: sc.tags[t]=k; sc.done.add(t)
    return '%s %s %s'%(k,t,body(k,sc))
def mention(sc):
    t=R.choice('ST'); k=sc.kind(t)
    if k is None or R.random()<SLIP:
        k=R.choice(['struct','union']); 
        if sc.kind(t) is None: sc.tags[t]=k
    return '%s %s'%(k,t)
def size(sc):
    c=[e for e in 'AB' if sc.has(e)]+['sizeof(%s %s)'%(sc.kind(t),t) for t in 'ST' if sc.full(t)]+['3']
    return R.choice(c)
VM=os.environ.get('VM')=='1'
def term(sc):
    r=R.random()
    if r<.4: return 'vf(%d)'%R.randint(1,5)
    if r<.8: return 'sizeof(%s)'%define(sc)
    return size(sc)
def computed(sc):
    if R.random()<.2:
        c='vf(%d) > 2'%R.randint(1,4); a=term(sc); return '%s ? %s : %s'%(c,a,term(sc))
    ts=[term(sc) for _ in range(R.randint(1,3))]; return ' + '.join(ts+(['vf(1)'] if R.random()<.5 else []))
def param(i,sc,sized=True):
    r=R.random(); p='p%d'%i
    if VM and R.random()<.4: return R.choice(['char (*%s)[%s]','int (*%s)[%s]','int %s[%s]'])%(p,computed(sc))
    if r<.4: return define(sc)+' *'+p
    if r<.55: return mention(sc)+' *'+p
    if r<.7: return 'char (*%s)[%s]'%(p,size(sc))
    if r<.8: return 'int (*%s)(%s)'%(p,define(Sc(sc))+' *')
    return R.choice(['int ','long ','double '])+p
def use(sc):
    r=R.random()
    if r<.5: return 's += %s;'%size(sc)
    if r<.6: return 's += sizeof *p0;'
    if r<.7: return '%s; s += %s;'%(define(sc,True),size(sc))
    if r<.85:
        i=Sc(sc); return '{ %s; s += %s; }'%(define(i,True),size(i))
    if r<.93: return '{ int g(%s); s += %s; }'%(param(5,Sc(sc)),size(sc))
    return '{ int (*h)(%s) = 0; s += h != 0; s += %s; }'%(param(6,Sc(sc)),size(sc))
def unit():
    top=Sc(); out=['typedef unsigned long W; W s; int vf(int);']; fs=[]
    for i in range(R.randint(3,8)):
        r=R.random(); sc=Sc(top)
        if r<.25: out.append(define(top,True)+';')
        elif r<.35: out.append('int d%d(%s);'%(i,', '.join(param(k,sc) for k in range(R.randint(1,3)))))
        elif r<.45: out.append('int (*q%d)(%s);'%(i,param(0,sc)))
        elif r<.5: out.append('typedef int Q%d(%s);'%(i,param(0,sc)))
        else:
            n=R.randint(1,3); q=R.choice(['','static ','static inline ','static inline __attribute__((always_inline)) ','static __attribute__((noinline)) '])
            ps=[param(k,sc) for k in range(n)]
            us=' '.join(use(sc) for _ in range(R.randint(1,3)))
            if R.random()<.12: out.append('int f%d(%s) %s { %s return 0; }'%(i,', '.join('p%d'%k for k in range(n)),' '.join(x+';' for x in ps),us))
            else: out.append('%sint f%d(%s) { %s return 0; }'%(q,i,', '.join(ps),us))
            fs.append('f%d(%s);'%(i,', '.join('0' for _ in range(n))))
            if R.random()<.3: out.append('int c%d(void) { %s s += %s; return 0; }'%(i,fs[-1],size(top))); fs.append('c%d();'%i)
    out.append('int printf(const char *, ...); int vf(int a) { s += a; return a; } int main(void) { %s s += %s; printf("%%lu", s); return 0; }'%(' '.join(fs+fs[:1]),size(top)))
    return '\n'.join(out)+'\n'
bad=differ=no=ran=loose=0
from concurrent.futures import ThreadPoolExecutor
def main():
    global bad,differ,no,ran,loose
    units=[unit() for _ in range(N)]
    def go(i):
        global unit
        s=units[i]; f=D+'/%d.c'%i; open(f,'w').write(s); v=[]
        for n,c in enumerate((['clang'],['gcc'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2'])):
            r=subprocess.run(c+['-w','-c',f,'-o',f+'.%d.o'%n],capture_output=True,text=True)
            x='NO '+' '.join(r.stderr.split('\n')[:1]) if r.returncode else ''
            if not r.returncode:
                l=subprocess.run(['clang',f+'.%d.o'%n,'-o',f+'.x%d'%n],capture_output=True,text=True)
                x='nolink' if l.returncode else 'v'+subprocess.run([f+'.x%d'%n],capture_output=True,text=True).stdout
            v.append(x)
            for p in (f+'.%d.o'%n,f+'.x%d'%n):
                if os.path.exists(p): os.unlink(p)
        return v
    with ThreadPoolExecutor(8) as ex: vs=list(ex.map(go,range(N)))
    for i,(s,v) in enumerate(zip(units,vs)):
        r=[x[:2]=='NO' for x in v]
        if r[0]!=r[1] or (not r[0] and v[0]!=v[1]): differ+=1; continue
        if r[0]:
            no+=1; loose+=not r[2] or not r[3]; continue
        ran+=1
        if v[2]!=v[0] or v[3]!=v[0]:
            bad+=1
            if bad<=SHOW: print('BAD %d'%i,v); print(s)
    print('%d units: %d where clang and gcc differ, %d refused by both (we take %d of them), %d run alike, %d bad'%(N,differ,no,loose,ran,bad))
main()
