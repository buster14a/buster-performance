# random orders of open declarations, prototypes, definitions and callers (kept back, queued, expanded): what is accepted, and what valid programs return
import sys,random,subprocess,os,glob,concurrent.futures as F
D=os.environ['S']+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
W=os.environ['S']+'/heldf'; os.makedirs(W,exist_ok=True)
def gen(r,bad):
    n=r.randint(1,4); out=[]; know=[None]*n; types=[]; defd=[False]*n
    for i in range(n): types.append([r.choice(['int','long','int*','double','struct S']) for _ in range(r.randint(0,4))])
    st=[r.random()<.4 for _ in range(n)]
    out.append('struct S { int a, b; }; int v = 7; struct S s = { 3, 4 };')
    first=[True]*n; callers=[]
    val={'int':'5','long':'6L','int*':'&v','double':'2.5','struct S':'s'}
    def ps(i,names): 
        t=types[i]; return ', '.join(f'{x} a{k}' if names else x for k,x in enumerate(t)) or 'void'
    def args(i,wrong):
        t=[val[x] for x in types[i]]
        if wrong:
            m=r.random()
            if m<.35: t.append('1')
            elif m<.6 and t: t.pop()
            elif t:
                k=r.randrange(len(t)); t[k]=r.choice([x for x in val.values() if x!=t[k]])
            else: t.append('2')
        return ', '.join(t)
    def body(i):
        e=[]
        for k,x in enumerate(types[i]): e.append({'int':f'a{k}','long':f'(int)a{k}','int*':f'*a{k}','double':f'(int)(a{k} * 2)','struct S':f'a{k}.a * a{k}.b'}[x]+f' * {k+2}')
        return ' + '.join(e) or '9'
    for step in range(r.randint(4,14)):
        i=r.randrange(n); k=r.random(); q='static ' if st[i] else ''
        if k<.22: out.append(f'{q}int h{i}();'); know[i]=know[i] or 'open'
        elif k<.4: out.append(r.choice([f'{q}int h{i}({ps(i,r.random()<.5)});', f'{q}int (h{i})({ps(i,False)});' , f'typedef int T{step}({ps(i,False)}); {q}T{step} h{i};', f'{q}int h{i}({ps(i,False)}), z{step}();' ])); know[i]='proto'
        elif k<.5 and not defd[i]:
            out.append(f'{q}{r.choice(["","","inline "]) if st[i] else ""}int h{i}({ps(i,True)}) {{ return {body(i)}; }}'); know[i]='proto'; defd[i]=True
        elif any(know):
            known=[j for j in range(n) if know[j]]; c=len(callers); kind=r.choice(['static inline','static inline','static','static inline __attribute__((always_inline))','','__attribute__((noinline))'])
            e=[]
            for j in r.sample(known,r.randint(1,len(known))):
                wrong=bad and (r.random()<.12 if know[j]=='proto' else r.random()<.5)
                e.append(f'h{j}({args(j,wrong)})')
            for d in r.sample(callers,min(len(callers),r.randint(0,2))): e.append(d+'()')
            out.append(f'{kind} int c{c}(void) {{ return {" + ".join(e)}; }}'); callers.append(f'c{c}')
    for i in range(n):
        if not defd[i]:
            if not know[i]: st[i]=False
            out.append(f'{"static " if st[i] else ""}int h{i}({ps(i,True)}) {{ return {body(i)}; }}')
    out.append('int printf(const char*, ...); int main(void) { printf("%d\\n", '+(' + 3 * '.join(c+'()' for c in callers) or '1')+'); return 0; }')
    return '\n'.join(out)+'\n'
def run(k):
    r=random.Random(seed*1000003+k); bad=k%2==1; src=gen(r,bad); f=f'{W}/{seed}_{k}'; open(f+'.c','w').write(src)
    res=[]
    for name,cmd in (('clang',[CL,'-O1']),('cc',[D+'/buster-cc']),('opt',[D+'/buster-opt','-O2'])):
        q=subprocess.run(cmd+['-w','-c',f+'.c','-o',f'{f}.{name}.o'],capture_output=True,text=True); res.append((q.returncode!=0,q.stderr))
    note=None
    if len({x[0] for x in res})>1: note='verdict '+str([int(x[0]) for x in res])+' '+' | '.join(x[1].strip().split('\n')[0][-110:] for x in res)
    elif res[0][0] and not res[1][0]: pass
    elif not res[0][0] and not bad:
        o=[]
        for name in ('clang','cc','opt'):
            subprocess.run([CL,f'{f}.{name}.o','-o',f'{f}.{name}'],capture_output=True); q=subprocess.run([f'{f}.{name}'],capture_output=True,text=True); o.append((q.returncode,q.stdout))
        if len(set(o))>1: note='runs '+str(o)
    if note is None:
        for x in glob.glob(f+'.*'): os.remove(x)
        for x in glob.glob(f): os.remove(x)
    return k,note,res[0][0]
with F.ThreadPoolExecutor(4) as ex: R=list(ex.map(run,range(N)))
b=[x for x in R if x[1]]
print(N,'units,',sum(x[2] for x in R),'refused by clang,',len(b),'differ')
for x in b[:8]: print(x[0],x[1])
