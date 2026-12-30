#!/usr/bin/env python3
# autogen.py SEED SECONDS DIR...: automatic objects whose initializers have values with control flow, calls and statement expressions in them.
# Their members are read by name, so that small structures stay split into variables. The buster-opt of each DIR at -O1 and -O2, and
# buster-cc, against clang's values.
import sys,random,subprocess,os,re,time,collections,tempfile
from concurrent.futures import ThreadPoolExecutor
seed,secs=int(sys.argv[1]),float(sys.argv[2]); dirs=sys.argv[3:]
SC=['int','int','int','unsigned','short','char','unsigned char','long','unsigned long','float','double','_Bool','signed char','const void *']
VEC={'V4':('int',4),'F4':('float',4),'D2':('double',2),'V8':('int',8),'C16':('signed char',16),'B32':('unsigned char',32),'S16':('short',16)}
HEAD='''typedef int V4 __attribute__((vector_size(16))); typedef float F4 __attribute__((vector_size(16))); typedef double D2 __attribute__((vector_size(16)));
typedef int V8 __attribute__((vector_size(32))); typedef signed char C16 __attribute__((vector_size(16)));
typedef unsigned char B32 __attribute__((vector_size(32))); typedef short S16 __attribute__((vector_size(32)));
extern int gi; extern int gn; int id(int); double dd(int); extern char buf[8];
'''
class T: pass
def mk(r,depth,n,small,decl):
    k=r.random(); t=T()
    if depth==0 or k<0.55 or (small and k<0.72):
        t.k='s'; t.name=r.choice(SC); t.leaf=1; t.bits=0; t.size={'short':2,'char':1,'unsigned char':1,'signed char':1,'_Bool':1,'int':4,'unsigned':4,'float':4}.get(t.name,8)
        return t
    if small or k<0.80:
        t.k='r'; t.f=[]; m=r.randint(1,3 if small else 4)
        for i in range(m):
            f=mk(r,depth-1,n,small,decl); bits=''
            if not small and f.k=='s' and f.name in('int','unsigned') and r.random()<0.2: f.bits=r.randint(2,20); bits=':%d'%f.bits
            q='volatile ' if (not small and f.k=='s' and not f.bits and r.random()<0.08) else ''
            t.f.append(('m%d'%i,f,q,bits))
        t.name='struct S%d'%len(decl); decl.append(t); return t
    if k<0.93:
        t.k='a'; t.n=r.randint(1,4); t.e=mk(r,depth-1,n,small,decl)
        if r.random()<0.3: t.n=r.randint(17,40); t.e=mk(r,0,n,small,decl)
        return t
    t.k='v'; t.name=r.choice(list(VEC)); t.e,t.n=VEC[t.name]; return t
def dcl(t,name):
    if t.k=='a': return dcl(t.e,'%s[%d]'%(name,t.n))
    return '%s %s'%(t.name,name)
def body(t): return '%s { %s };'%(t.name,' '.join('%s%s%s;'%(q,dcl(f,n),b) for n,f,q,b in t.f))
def leaves(t,at):
    if t.k=='s': return [(at,t)]
    if t.k=='r': return [x for n,f,q,b in t.f for x in leaves(f,at+'.'+n)]
    if t.k=='a': return [x for i in range(t.n) for x in leaves(t.e,'%s[%d]'%(at,i))]
    e=T(); e.k='s'; e.name=t.e; e.bits=0
    return [('%s[%d]'%(at,i),e) for i in range(t.n)]
class G:
    def __init__(s,r): s.r=r; s.uses=0
    def ival(s,d=2):
        r=s.r; k=r.random()
        if k<0.35: return str(r.choice([0,1,2,3,7,100,-1,-5,127]))
        if k<0.55 or d==0: return r.choice(['a','b','c','gi','a + 1','b * 3','-c','a ^ b'])
        if k<0.63: return '(a > %d ? %s : %s)'%(r.randint(-2,3),s.ival(d-1),s.ival(d-1))
        if k<0.70: return '(%s %s %s)'%(s.ival(d-1),r.choice(['&&','||']),s.ival(d-1))
        if k<0.78: return 'id(%s)'%s.ival(d-1)
        if k<0.84: return '({ int q = %s; for (int i = 0; i < (b & 3); i++) q += i; q; })'%s.ival(d-1)
        if k<0.90: return '(%s, %s)'%(r.choice(['id(a)','(void)0','gn']),s.ival(d-1))
        if k<0.95: return '(int)(%s)'%r.choice(['a','d','dd(b)','2.5'])
        return '((struct { int x, y; }){ %s, %s }).%s'%(s.ival(0),s.ival(0),r.choice('xy'))
    def val(s,t):
        r=s.r
        if t.name=='const void *': return r.choice(['0','&gi','buf','buf + (a & 3)','(a ? &gi : (int*)0)','(void*)0','&buf[2]'])
        if t.name in('float','double'): return r.choice(['d','1.5','dd(a)','a','d * 2 + b','(a ? d : 0.5)','0',s.ival(1),'-0.0f'])
        if t.name=='_Bool' : return r.choice(['a','d','a > b','!c',s.ival(1),'2'])
        return s.ival()
    def lst(s,t,elide=True):
        # the list of an aggregate, in braces
        r=s.r; k=r.random()
        if k<0.06: return '{}'
        if k<0.12: return '{ 0 }' if s.first(t).name!='x' else '{}'
        z=leaves(t,''); num=all(y.name!='const void *' for l,y in z)
        if len(z)>=16 and num and r.random()<0.6:
            # a run of small integers, which the lexer packs
            v=[str(r.randint(0,120)) for y in z[:r.randint(16,len(z))]]
            if r.random()<0.4: v[r.randrange(len(v))]=s.ival(1)
            return '{%s%s}'%(','.join(v),r.choice(['',',']))
        return '{ %s%s }'%(', '.join(s.items(t)),r.choice(['','',',']))
    def first(s,t):
        while t.k!='s':
            if t.k=='r': t=t.f[0][1]
            elif t.k=='a': t=t.e
            else: e=T(); e.k='s'; e.name=t.e; return e
        return t
    def item(s,t):
        # the value of one member or element, braces or not
        r=s.r
        if t.k=='s': return '{ %s }'%s.val(t) if r.random()<0.08 else s.val(t)
        if t.k=='r' and r.random()<0.15: return '(%s)%s'%(t.name,s.lst(t))
        if t.k=='r' and r.random()<0.10: return r.choice(['mk%s(a, b)'%t.name[7:],'(a ? mk%s(1, b) : mk%s(c, 2))'%(t.name[7:],t.name[7:])])
        if t.k=='v':
            e=T(); e.k='s'; e.name=t.e
            k=r.random()
            if k<0.2: return '(%s)%s'%(t.name,s.lst(t))
            if k<0.3: return '(%s){ %s } + (%s){ %s }'%(t.name,s.val(e),t.name,s.val(e))
            if k<0.4: return '{ (%s){ %s, %s } }'%(t.name,s.val(e),s.val(e))
        if r.random()<0.2: return ', '.join(s.flat(t)) # elided
        return s.lst(t)
    def flat(s,t):
        if t.k=='s': return [s.val(t)]
        if t.k=='r': return [x for n,f,q,b in t.f for x in s.flat(f)]
        e=t.e if t.k=='a' else None
        if t.k=='v': e=T(); e.k='s'; e.name=t.e
        return [x for i in range(t.n) for x in s.flat(e)]
    def items(s,t):
        r=s.r; out=[]
        if t.k=='v': e=T(); e.k='s'; e.name=t.e; return [s.val(e) for i in range(r.randint(1,t.n))]
        if t.k=='a':
            if r.random()<0.3:
                i=0
                for j in range(r.randint(1,3)):
                    lo=r.randrange(t.n); hi=r.randrange(lo,t.n) if r.random()<0.3 else lo
                    out.append(('[%d ... %d] = '%(lo,hi) if hi>lo else '[%d] = '%lo)+s.item(t.e))
                return out
            return [s.item(t.e) for i in range(r.randint(1,t.n))]
        if r.random()<0.45:
            for j in range(r.randint(1,len(t.f)+1)):
                n,f,q,b=r.choice(t.f); d='.'+n
                while f.k in 'ra' and r.random()<0.35:
                    if f.k=='r': n,f,q,b=r.choice(f.f); d+='.'+n
                    else: d+='[%d]'%r.randrange(f.n); f=f.e
                out.append(d+' = '+s.item(f))
            return out
        return [s.item(f) for n,f,q,b in t.f[:r.randint(1,len(t.f))]]
def func(r,k):
    decl=[]; g=G(r); small=r.random()<0.55
    for i in range(20):
        decl=[]; t=mk(r,2,0,small,decl)
        if t.k!='s': break
    if t.k=='s': return None
    pre=[]
    for x in decl: pre.append(body(x))
    # names of this function's structures
    mks=[]
    for x in decl:
        ls=leaves(x,'x'); mks.append('static %s mk%s(int a, int b) { %s; %s return x; }'%(x.name,x.name[7:],dcl(x,'x')+' = {}',' '.join('%s = %s;'%(l,'a + %d'%i if y.name!='const void *' else '&gi') for i,(l,y) in enumerate(ls))))
    mix=lambda v: ' '.join('r = r * 31 + (unsigned long)%s;'%('(long)(%s * 4)'%l if y.name in('float','double') else '(%s == 0 ? 1 : %s == (void*)&gi ? 2 : (const char*)%s - buf + 3)'%(l,l,l) if y.name=='const void *' else '(long)%s'%l) for l,y in leaves(t,v))
    form=r.random(); D='%s = %s;'%(dcl(t,'x'),g.lst(t)); E='%s = %s;'%(dcl(t,'y'),g.lst(t))
    if form<0.45: b='%s %s'%(D,mix('x'))
    elif form<0.60: b='for (int n = 0; n < 3; n++) { %s %s a += n; }'%(D,mix('x'))
    elif form<0.70 and t.k=='r': b='%s %s = a > 1 ? x : (%s)%s; %s'%(D,dcl(t,'y'),t.name,g.lst(t),mix('y'))
    elif form<0.80 and t.k=='r': b='%s x = %s; %s y = x; %s; y = %s; %s'%(t.name,g.lst(t),t.name,mix('y'),'(%s)%s'%(t.name,g.lst(t)),mix('y'))
    elif form<0.90: b='int n = 0; again:; %s %s if (n++ < 2) { b += n; goto again; }'%(D,mix('x'))
    else: b='%s %s { %s %s } %s'%(D,E,D.replace(' x',' z',1),mix('z'),mix('x')+mix('y'))
    ren=lambda s: re.sub(r'\bS(\d+)\b',r'S%d_\1'%k,re.sub(r'\bmkS(\d+)\b',r'mk%d_\1'%k,s))
    return ren('\n'.join(pre+mks+['unsigned long f%d(int a, int b, int c, double d) { unsigned long r = 1; %s return r; }'%(k,b)]))
def one(sd):
    r=random.Random(sd); d=tempfile.mkdtemp(dir='/dev/shm/ag'); N=60; F=[]
    for k in range(N):
        f=func(r,k)
        if f: F.append((k,f))
    def write(F): open(d+'/t.c','w').write(HEAD+'\n'.join(f for k,f in F)+'\n')
    bad=collections.Counter()
    for cc,o in (('clang','ref'),('gcc','gcc'),('clang','ref')):
        cmd=[cc,'-w','-O1',*(['-ferror-limit=0'] if cc=='clang' else ['-fmax-errors=0']),'-c',d+'/t.c','-o',d+'/'+o+'.o']
        write(F); e=subprocess.run(cmd,capture_output=True,text=True)
        while e.returncode and F:
            at={}; ln=HEAD.count('\n')+1
            for k,f in F:
                for j in range(f.count('\n')+1): at[ln]=k; ln+=1
            ks={at.get(int(m)) for m in re.findall(r't\.c:(\d+):\d+: error',e.stderr)}; n0=len(F); F=[x for x in F if x[0] not in ks]; bad[cc]+=n0-len(F)
            if n0==len(F): return sd,collections.Counter({'broken':1}),[(sd,cc,e.stderr[:300])]
            write(F); e=subprocess.run(cmd,capture_output=True,text=True)
    ARGS=['0, 0, 0, 0.0','1, 2, 3, 1.25','-3, 5, 9, -2.5','4, -7, 1, 100.0']
    open(d+'/m.c','w').write('#include <stdio.h>\nint gi = 11, gn; char buf[8]; int id(int x) { gn++; return x; } double dd(int x) { return x / 2.0; }\n'+'\n'.join('unsigned long f%d(int, int, int, double);'%k for k,f in F)+'\nint main(void) {\n'+'\n'.join('printf("%d %%lx %%lx %%lx %%lx\\n", %s);'%(k,', '.join('f%d(%s)'%(k,a) for a in ARGS)) for k,f in F)+'\nreturn 0; }\n')
    subprocess.run(['clang','-w','-O1','-c',d+'/m.c','-o',d+'/m.o'],check=True)
    def run(o):
        x=subprocess.run(['clang',d+'/m.o',o,'-o',d+'/x'],capture_output=True,text=True)
        if x.returncode: return None,x.stderr
        y=subprocess.run(['timeout','-s','KILL','5',d+'/x'],capture_output=True,text=True); return dict(l.split(' ',1) for l in y.stdout.split('\n') if ' ' in l),''
    ref,_=run(d+'/ref.o'); two=run(d+'/gcc.o')[0]; c=collections.Counter(valid=len(F)); [c.update({'refused by '+x:n}) for x,n in bad.items()]; W=[]; src=dict((str(k),f) for k,f in F)
    for dr in dirs:
        nm=os.path.basename(dr.rstrip('/'))
        for lv in ('cc','O1','O2'):
            cmd=[dr+'/buster-cc'] if lv=='cc' else [dr+'/buster-opt','--wf-opt','-'+lv,'--opt-report']
            x=subprocess.run([*cmd,'-c',d+'/t.c','-o',d+'/o.o'],capture_output=True,text=True)
            if x.returncode:
                m=re.search(r't\.c:(\d+): error: (.*)',x.stderr); c[nm+' '+lv+' refused a file']+=1; W.append((sd,nm+' '+lv+' refused',(m[2]+'\n'+(HEAD+'\n'.join(f for k,f in F)).split('\n')[int(m[1])-1]) if m else x.stderr[:300])); continue
            left={m for m in re.findall(r"'f(\d+)' takes -O0's code",x.stderr)}
            why=collections.Counter(re.findall(r"takes -O0's code: (.*)",x.stderr))
            for w,n in why.items(): c[nm+' '+lv+' left: '+w]+=n
            got,err=run(d+'/o.o')
            if got is None: c['link']+=1; W.append((sd,'link',err[:300])); continue
            for k in src:
                ok=got.get(k)==ref.get(k); by=two is not None and got.get(k)==two.get(k)
                if not ok and by: c[nm+' '+lv+' as gcc, not as clang']+=1; continue
                if ok and two is not None and not by: c[nm+' '+lv+' as clang, not as gcc']+=1; continue
                c[nm+' '+lv+(' right' if ok else ' WRONG')+(' (left)' if k in left else '')]+=1
                if not ok: W.append((sd,nm+' '+lv+' WRONG clang %s got %s'%(ref.get(k),got.get(k)),src[k]))
    subprocess.run(['rm','-rf',d]); return sd,c,W
os.makedirs('/dev/shm/ag',exist_ok=True); C=collections.Counter(); W=[]; t0=time.time(); n=0
with ThreadPoolExecutor(int(os.environ.get('JOBS','4'))) as ex:
    while time.time()-t0<secs:
        for sd,c,w in ex.map(one,[seed*100000+n+i for i in range(8)]): C+=c; W+=w
        n+=8
for w in W[:int(os.environ.get('SHOW','8'))]: print(*w,sep=' | '); print()
print('seed',seed,n,'files'); [print('%8d %s'%(v,k)) for k,v in sorted(C.items())]
