# desfuzz.py DRVDIR SEED N: N files of 24 random objects of ints with random designated initializers; both drivers accept what clang does and the valid ones hold the same
import sys,os,random,subprocess,multiprocessing as mp,glob,re
S=os.environ['S']; D,SEED,N=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]; W=S+'/df'; os.makedirs(W,exist_ok=True)
class T: pass
def mk(r,d,tags,top=False):
    t=T(); k=r.random()
    if d==0 or (k<0.2 and not top): t.k='i'; t.decl='int'; return t
    if k<0.6:
        t.k='a'; t.n=r.randint(1,5); t.e=mk(r,d-1,tags); return t
    t.k='s'; t.m=[]; n=r.randint(1,4); t.anon=[]
    for i in range(n):
        m=mk(r,d-1,tags); t.m.append((f'm{len(tags)}_{i}',m, m.k=='s' and r.random()<0.3))
    t.union=False; t.tag=f'T{len(tags)}'; tags.append(t); return t
def body(t): return ' '.join(('struct { '+body(m)+' };' if an else decl(m,n)+';') for n,m,an in t.m)
def decl(t,n):
    s=n
    while t.k=='a': s+=f'[{t.n}]'; t=t.e
    return ('int ' if t.k=='i' else f'struct {t.tag} ')+s
def fields(t):
    out=[]
    for n,m,an in t.m: out+= fields(m) if an else [(n,m)]
    return out
bad=[0]
def val(r): return str(r.randint(1,999))
def idx(r,n,open_=False):
    if r.random()<BADP: bad[0]=1; return r.choice([str(n),str(n+r.randint(1,9)),'-1','4294967296','-2147483649',f'0 ... {n}','2 ... 1'] if not open_ else ['-1','2 ... 1','-1 ... 0'])
    if n>1 and r.random()<0.2: a=r.randint(0,n-2); return f'{a} ... {r.randint(a,n-1)}'
    return str(r.randint(0,n-1))
def desig(r,t):
    s=''; cur=t; first=True
    while True:
        if cur.k=='a': s+=f'[{idx(r,cur.n)}]'; cur=cur.e
        elif cur.k=='s': n,m=r.choice(fields(cur)); s+='.'+n; cur=m
        else:
            if r.random()<BADP/2: bad[0]=1; s+='[0]'
            break
        first=False
        if r.random()<0.45: break
    return s,cur
def init(r,t,brace=True):
    if t.k=='i': return val(r) if r.random()<0.9 else '{ '+val(r)+' }'
    items=[]; n=r.randint(1,5)
    for _ in range(n):
        if r.random()<0.6:
            s,c=desig(r,t); items.append(f'{s} = {init(r,c)}')
        else: items.append(val(r))
    return '{ '+', '.join(items)+' }'
def cnt(t):
    return 1 if t.k=='i' else t.n*cnt(t.e) if t.k=='a' else sum(cnt(m) for _,m,_ in t.m)
def unit(seed):
    r=random.Random(seed); global BADP; ok=[]; out=['#include <stdio.h>','static void show(const char* n, const void* p, unsigned long s) { const int* v = p; printf("%s %lu:", n, s); for (unsigned long i = 0; i < s / sizeof(int); i++) printf(" %d", v[i]); printf("\\n"); }']; calls=[]
    objs=[]
    for o in range(24):
        BADP=0.0 if r.random()<0.6 else 0.12; bad[0]=0; tags=[f'x{o}']*0
        class L(list): pass
        tg=L(); base=o*100
        ts=[]; t=mk(r,3,ts,True)
        for i,x in enumerate(ts): x.tag=f'T{o}_{i}'
        # names unique per struct
        defs=[f'struct {x.tag} {{ {body(x)} }};' for x in ts]
        kind=r.choice(['g','sl','l','cl','u'])
        ini=init(r,t); n=f'o{o}'; d=decl(t,n)
        if kind=='u' and t.k=='a':
            open_=decl(t.e,n+'[]') if False else None
            e=t; inner=t.e; items=[]; 
            for _ in range(r.randint(1,4)):
                items.append(f'[{idx(r,6,True)}] = {init(r,inner)}' if r.random()<0.6 else init(r,inner))
            ini='{ '+', '.join(items)+' }'; d=re.sub(r'\[\d+\]','[]',decl(t,n),count=1)
        body_={'g':f'{d} = {ini};\nvoid f{o}(void) {{ show("{n}", &{n}, sizeof {n}); }}','sl':f'void f{o}(void) {{ static {d} = {ini}; show("{n}", &{n}, sizeof {n}); }}','l':f'void f{o}(void) {{ {d} = {ini}; show("{n}", &{n}, sizeof {n}); }}','u':f'void f{o}(void) {{ {d} = {ini}; show("{n}", &{n}, sizeof {n}); }}','cl':f'void f{o}(void) {{ show("{n}", &({decl(t,"")}){ini}, sizeof({decl(t,"")})); }}'}[kind]
        objs.append('\n'.join(defs+[body_]))
    return out[0]+'\n'+out[1],objs
def run(c,**k): return subprocess.run(c,capture_output=True,text=True,**k)
def one(seed):
    pre,objs=unit(seed); w=mp.current_process()._identity[0]; res=[]; good=[]
    p=f'{W}/u{w}.c'
    for o,code in enumerate(objs):
        open(p,'w').write(pre+'\n'+code+'\n'); c=run([CL,'-w','-fsyntax-only',p]).returncode; g=[run([D+'/buster-cc','-w','-c',p,'-o',p+'.o']),run([D+'/buster-opt','-O2','-w','-c',p,'-o',p+'.o'])]
        gc=run(['gcc','-w','-fsyntax-only',p]).returncode
        if (c==0 and gc==0 and any(x.returncode for x in g)) or (c and gc and any(x.returncode==0 for x in g)) or (c and g[0].stderr!=g[1].stderr): res.append((seed,o,c,[x.returncode for x in g],[x.stderr.split('error: ')[-1].strip()[:90] for x in g],code))
        if c==0 and all(x.returncode==0 for x in g): good.append((o,code))
    if good:
        open(p,'w').write(pre+'\n'+'\n'.join(c for _,c in good)+'\nint main(void) { '+' '.join(f'f{o}();' for o,_ in good)+' return 0; }\n'); outs=[]
        for d in ([CL],['gcc'],[D+'/buster-cc'],[D+'/buster-opt','-O2']):
            e=run(d+['-w','-c',p,'-o',p+'.o']); run([CL,p+'.o','-o',p+'.x']); outs.append(run([p+'.x']).stdout if e.returncode==0 else e.stderr)
        for k in (2,3):
            for a,g,b in zip(outs[0].split('\n'),outs[1].split('\n')+['']*99,outs[k].split('\n')):
                if b not in (a,g): res.append((seed,'values',k,a[:200],g[:200],b[:200],dict(good).get(int(re.findall(r'\d+',a)[0]),'') if a else '')); 
    return res,len(good),len(objs)-len(good)
if __name__=='__main__':
    with mp.Pool(3) as pool: rs=pool.map(one,range(SEED,SEED+N),chunksize=4)
    f=[x for r in rs for x in r[0]]; print(N,'files,',sum(r[1] for r in rs),'valid objects,',sum(r[2] for r in rs),'refused;',len(f),'differences')
    for x in sorted(f,key=lambda x:len(str(x)))[:int(sys.argv[4]) if len(sys.argv)>4 else 6]: print(x[:-1]); print(x[-1])
