import random,subprocess,re,sys
names=[l.strip() for l in open('names')]
cpus=[n for n in names if n in subprocess.run(['clang','--target=x86_64-linux-gnu','-mcpu=help'],capture_output=True,text=True).stderr+subprocess.run(['clang','--print-supported-cpus','--target=x86_64-linux-gnu'],capture_output=True,text=True).stderr.split() ] if 0 else None
sup=subprocess.run(['clang','--print-supported-cpus','--target=x86_64-linux-gnu'],capture_output=True,text=True); cp=[l.strip() for l in (sup.stderr+sup.stdout).split('\n') if l.startswith('\t')]
T=[]
for n in names: T+=[[n],['no-'+n]]
for n in cp: T.append(['arch='+n])
T+=[['avx512bogus'],['avx10.9'],['arch=bogus'],['avx512'],['avx10.1-256'],['avx10.1-512'],['evex512'],['no-evex512,avx512f'],['avx512f,no-evex512'],[' avx2'],['avx2 '],['tune=znver5'],['default'],['avx2,'],[''],['fpmath=sse'],['branch-protection=none'],['sse4.2'],['general-regs-only'],['prefer-vector-width=256']]
R=random.Random(5); hot=['avx','avx2','fma','f16c','avx512f','avx512vl','avx512bw','no-avx','no-avx2','no-avx512f','no-fma','no-sse4.2','no-avx512vl','arch=haswell','arch=x86-64-v4','arch=x86-64','vaes','gfni','avxvnni','avx10.1','sse3','no-xsave','xop','no-f16c','vpclmulqdq','amx-tile']
for _ in range(420): T.append([','.join(R.sample(hot,R.randint(2,4)))])
for _ in range(300): T.append(R.sample(hot,2)+['two'])           # two attributes on one declaration
for _ in range(300): T.append(R.sample(hot,2)+['redecl'])
for _ in range(120): T.append([R.choice(hot),'proto'])
def unit(vs):
    o=['typedef int V8 __attribute__((vector_size(32)));typedef int V16 __attribute__((vector_size(64)));V8 g8;V16 g16;']
    for i,t in vs:
        for v,k in(('V8','8'),('V16','16')):
            n=f'f{i}_{k}'; a=[f'__attribute__((target("{x}")))' for x in t if x not in('two','redecl','proto')]
            if t[-1]=='two': o.append(f'{a[0]} {a[1]} {v} {n}(void){{return g{k};}}')
            elif t[-1]=='redecl': o.append(f'{a[0]} {v} {n}(void);\n{a[1]} {v} {n}(void){{return g{k};}}')
            elif t[-1]=='proto': o.append(f'{a[0]} {v} {n}(void);\n{v} {n}(void){{return g{k};}}')
            else: o.append(f'{a[0]} {v} {n}(void){{return g{k};}}')
    return '\n'.join(o)+'\n'
def abi(cmd,src):
    open('a.c','w').write(src); p=subprocess.run(cmd+['-w','-c','a.c','-o','a.o'],capture_output=True,text=True)
    if p.returncode: return None,p.stderr
    d=subprocess.run(['objdump','-d','--no-show-raw-insn','a.o'],capture_output=True,text=True).stdout; r={}
    for b in re.split(r'\n(?=[0-9a-f]+ <)',d):
        m=re.match(r'[0-9a-f]+ <(f\d+_\d+)>:',b)
        if m: r[m[1]]='wide' if re.search('%ymm0' if m[1].endswith('_8') else '%zmm0',b) else 'other'
    return r,''
V=list(enumerate(T)); good=[]
# clang refuses some: find them by halves
def ok(vs):
    r,e=abi(CL,unit(vs))
    if r is not None: return vs
    if len(vs)==1: rej.append(vs[0]); return []
    h=len(vs)//2; return ok(vs[:h])+ok(vs[h:])
for march in ['x86-64','x86-64-v3','x86-64-v4']:
    CL=['clang','-O1','-march='+march]; rej=[]; good=ok(V); c,_=abi(CL,unit(good)); print(march,'tried',len(V),'clang refuses',len(rej),[t for _,t in rej][:6])
    for drv in(['/tmp/y6928/buster-cc'],['/tmp/y6928/buster-opt','-O2','-march='+march]):
        if 'buster-cc' in drv[0] and march!='x86-64': continue
        h,e=abi(drv,unit(good))
        if h is None: print(drv,'REFUSED',e[:200]); continue
        bad=[(k,c[k],h.get(k)) for k in c if c[k]!=h.get(k)]
        print(drv[0][12:],'functions',len(c),'registers in clang',sum(x=='wide' for x in c.values()),'differ',len(bad))
        D=dict(V); seen={}
        for k,x,y in bad: seen.setdefault(tuple(D[int(k[1:].split('_')[0])]),[]).append((k.split('_')[1],x,y))
        for t,z in list(seen.items())[:14]: print('   ',t,z)
    if march=='x86-64':
        import collections
        h,_=abi(['/tmp/y6928/buster-cc'],unit(good)); D=dict(V); C=collections.Counter(); ex={}
        for k in c:
            t=D[int(k[1:].split('_')[0])]; kind=t[-1] if t[-1] in('two','redecl','proto') else ('combo' if ',' in t[0] else 'single'); C[(kind,'all')]+=1
            if c[k]!=h.get(k): C[(kind,'differ')]+=1; ex.setdefault((kind,c[k],h[k]),[]).append((t,k.split('_')[1]))
        print(sorted(C.items()))
        for q,z in ex.items():
            if q[0]!='single': print(q,z[:7])
        print('SINGLE',[t[0]+':'+k for q,z in ex.items() if q[0]=='single' for t,k in z])
        break
