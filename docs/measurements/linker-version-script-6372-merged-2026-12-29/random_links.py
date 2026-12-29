import random,subprocess,os,sys,hashlib,collections
from concurrent.futures import ThreadPoolExecutor
S,seed0,N=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
W=f'{S}/fz{seed0}'; os.makedirs(W,exist_ok=True)
H='/home/user/buster/build/buster-ld'; M='/home/user/buster-main/build/buster-ld'
frag=['foo','bar','tensor','flow','x','_','ab','perf','tools','Z9','longerliteralpart'*5]
def name(r): return 'n'+''.join(r.choice(frag) for _ in range(r.randint(1,4)))
objs=[]
def mk(i):
    r=random.Random(seed0*1000+i); names=sorted({name(r) for _ in range(14)}); src=[];al=[]
    for k,n in enumerate(names):
        t=r.random()
        if t<.45: src.append(f'int {n}(void){{return {k};}}')
        else:
            vs=r.sample(['V1','V2','V3'],r.randint(1,3)); d=r.random()<.6
            for j,v in enumerate(vs):
                at='@@' if d and j==0 else '@'
                own=n if r.random()<.25 and j==0 else f'{n}_i{j}'
                src.append(f'int {own}(void){{return {k*10+j};}}\n__asm__(".symver {own},{n}{at}{v}");')
    src.append(f'int caller(void){{return {"+".join(names[i]+"()" for i in range(0))or 0};}} int _start(void){{return caller();}}')
    p=f'{W}/o{i}'; open(p+'.c','w').write('\n'.join(src))
    q=subprocess.run(['clang','-w','-O1','-fPIC','-c',p+'.c','-o',p+'.o'],capture_output=True)
    return (p+'.o',names) if q.returncode==0 else None
def pat(r,names):
    n=r.choice(names); t=r.random(); a=r.randrange(len(n)); b=r.randint(a+1,len(n)); m=n[a:b]
    if t<.3: return n
    if t<.38: return '*'
    if t<.5: return n[:b]+'*'
    if t<.62: return '*'+n[a:]
    if t<.78: return '*'+m+'*'
    if t<.88: return '*'+n[:2]+'*'+m+'*'
    if t<.94: return n[:a]+'?'+n[a+1:]
    return n[:a]+'['+n[a]+'q]'+n[a+1:]
def one(i):
    r=random.Random(seed0*77777+i); o=r.choice(objs); s=''
    if r.random()<.12: vs=['']
    else: vs=['V1','V2','V3']
    for v in vs:
        s+=v+' {\n'
        for kw in ('global','local'):
            if r.random()<.75: s+=f' {kw}:\n'+''.join(f'  {pat(r,o[1])};\n' for _ in range(r.randint(1,5)))
        s+='};\n'
    p=f'{W}/s{i}'; open(p+'.map','w').write(s)
    kind=r.choice([['-shared'],['-shared'],['-pie','-E'],['-static','-pie','--no-dynamic-linker','-E'],['-pie']])
    res=[]
    for ld,tag,lanes in ((M,'m','1'),(H,'h','1'),(H,'h3','3')):
        e=dict(os.environ); out=p+'.out'  # same path: outputs can't differ by name
        if os.path.exists(out): os.unlink(out)
        q=subprocess.run([ld,*kind,'--lanes',lanes,'--version-script',p+'.map',o[0],'-o',out],capture_output=True,env=e)
        res.append((q.returncode,q.stderr.replace(b'x',b'x'),hashlib.sha256(open(out,'rb').read()).hexdigest() if os.path.exists(out) else None))
    same=res[0]==res[1]==res[2]
    return same,res[0][0],kind[0],i,res
with ThreadPoolExecutor(3) as ex:
    objs=[x for x in ex.map(mk,range(60)) if x]
    out=list(ex.map(one,range(N)))
print('objects',len(objs)); print(collections.Counter((s,rc,k) for s,rc,k,_,_ in out)); print('distinct outputs',len({x[4][0][2] for x in out}))
for x in [x for x in out if not x[0]][:3]: print(x)
print([x[4][0][1][:200] for x in out if x[1]][:3])
