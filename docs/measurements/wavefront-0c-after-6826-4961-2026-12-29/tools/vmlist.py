#!/usr/bin/env python3
# vmlist.py NEW BASE CLANG SEED COUNT: functions whose parameters have sizes and types that are made of the ones in front of them. The programs run, and print what
# clang's print; objects and messages have to be BASE's.
import sys,random,subprocess,os,re
from concurrent.futures import ThreadPoolExecutor
NEW,BASE,CLANG,SEED,COUNT=sys.argv[1:6]; SEED=int(SEED); COUNT=int(COUNT); D=os.environ.get('DIR','/dev/shm/vmlist'); os.makedirs(D,exist_ok=True)
T=['int','char','short','long','double','unsigned char','float','void*','struct G','int*']
def fn(r,no):
    P=[]; names=[]; ints=[]; ptrs=[]; tags=[]
    for q in range(r.randrange(1,8)):
        n=f'p{q}'; k=r.randrange(16); size=r.choice([f'{r.choice(ints)}' if ints else '3',f'{r.choice(ints)} + 1' if ints else '2',f'sizeof *{r.choice(ptrs)}' if ptrs else '4',f'{r.choice(ints)}++ + 2' if ints and r.random()<.3 else '5'])
        t=r.choice(T)
        if k<3 or not ints and k<6: P.append((n,f'{r.choice(["int","long","char","unsigned"])} {n}','2')); ints.append(n)
        elif k<6: P.append((n,f'{t} (*{n})[{size}]','0')); ptrs.append(n)
        elif k==6: P.append((n,f'{t} (*{n})[{size}][{r.randrange(1,5)}]','0')); ptrs.append(n)
        elif k<9 and ptrs: b=r.choice(ptrs); P.append((n,f'__typeof__({r.choice(["*"+b,"**"+b if r.random()<.3 else "*"+b])}) *{n}','0')); ptrs.append(n)
        elif k==9 and ptrs: P.append((n,f'__typeof__({r.choice(ptrs)}) {n}','0')); ptrs.append(n)
        elif k==10: g=f't{no}_{q}'; P.append((n,f'struct {g} {{ char c[{r.randrange(1,9)}]; }} {r.choice([f"*{n}",f"(*{n})[{size}]"])}','0')); ptrs.append(n); tags.append(g)
        elif k==11 and tags: P.append((n,f'struct {r.choice(tags)} {r.choice([f"*{n}",f"(*{n})[{size}]"])}','0')); ptrs.append(n)
        elif k==12: P.append((n,f'{r.choice(["int","char","long"])} {n}[{r.choice(["",size,"static "+size])}]','0')); names.append(n)
        elif k==13: P.append((n,f'int (*{n})(int p0, char (*p1)[p0])','0'))
        elif k==14: P.append((n,f'double {n}','1.5'))
        else: P.append((n,f'struct G {n}','(struct G){ 1 }')); 
        names.append(n)
    kind=r.choice(['','static ','static inline ','static inline __attribute__((always_inline)) ','static __attribute__((noinline)) '])
    body=' '.join(f's = s * 7 + (long)sizeof *{x};' for x in ptrs)+' '.join(f's = s * 7 + (long)sizeof {x};' for x in dict.fromkeys(names))+' '.join(f's = s * 7 + (long){x};' for x in ints)
    body+=''.join(f' {{ __typeof__(*{x}) *y = 0; s = s * 3 + (long)sizeof *y + ((char*)({x} + 1) - (char*){x}); }}' for x in ptrs if r.random()<.5)+''.join(f' s = s * 5 + (long)sizeof(struct {g});' for g in tags)
    if r.random()<.12: body+=' '+r.choice(['s = p0;;','return (long)*p1;','p9 = 1;','s += sizeof(struct none);','(*p1)++;'])
    old=r.random()<.15 and not any(' {' in p[1] for p in P)
    head=f'{kind}long f{no}('+(', '.join(p[0] for p in P)+') '+' '.join(p[1]+';' for p in P) if old else ', '.join(p[1] for p in P)+(', ...' if r.random()<.1 else '')+')')
    return head+' { long s = 1; '+body+' return s; }', f'f{no}('+', '.join(p[2] for p in P)+')'
def run(c,cwd,t=60): 
    try: p=subprocess.run(c,cwd=cwd,capture_output=True,timeout=t); return p.returncode,p.stdout.decode(errors='replace')+p.stderr.decode(errors='replace')
    except subprocess.TimeoutExpired: return 'time',''
def one(no):
    r=random.Random(SEED*1000003+no); d=f'{D}/{SEED}.{no}'; os.makedirs(d,exist_ok=True); bad=[]
    F=[fn(r,q) for q in range(12)]; late=r.random()<.3; H='struct G { short m[3]; };\nint printf(const char*, ...);\n'
    def text(ok): return H+'\n'.join(f if ok[q] else '' for q,(f,c) in enumerate(F))+'\nint main(void) { '+' '.join(f'printf("%ld\\n", {c});' for q,(f,c) in enumerate(F) if ok[q])+' return 0; }\n'
    open(d+'/a.c','w').write(text([True]*12)); rc,out=run([CLANG,'-std=gnu17','-w','-fsyntax-only','-ferror-limit=0','a.c'],d)
    wrong=set(int(m.group(1))-3 for m in re.finditer(r'^a\.c:(\d+):\d+: error',out,re.M)); ok=[q not in wrong for q in range(12)]; open(d+'/v.c','w').write(text(ok)); res={}
    for f in 'av':
        for tag,cc in (('n',NEW),('b',BASE)):
            o=f'{d}/{f}.{tag}.o'
            if os.path.exists(o): os.unlink(o)
            c,t=run([cc,'-c',f+'.c','-o',o],d); res[f,tag]=(c,t,open(o,'rb').read() if os.path.exists(o) else None)
    fst=lambda x:(x[0],x[1].split('\n')[0],x[2])
    if fst(res['a','n'])!=fst(res['a','b']): bad.append(f'a.c: {res["a","n"][:2]} / {res["a","b"][:2]}'[:700])
    same=res['v','n']==res['v','b']
    if not same: bad.append(f'v.c differs: {res["v","n"][:2]} / {res["v","b"][:2]}'[:500])
    both=res['v','n'][0]!=0 or res['v','b'][0]!=0
    if not both:
        run([CLANG,'-std=gnu17','-w','v.c','-o','c.x'],d); run([CLANG,'v.n.o','-o','n.x'],d); want=run(['./c.x'],d,5); got=run(['./n.x'],d,5)
        if want!=got: bad.append('WRONG VALUES (BASE has the same object)' if same else 'WRONG VALUES')
    if not bad: subprocess.run(['rm','-rf',d])
    return no,bad,sum(ok),both
tot=val=diff=bo=0
with ThreadPoolExecutor(int(os.environ.get('JOBS','4'))) as ex:
    for no,bad,v,b in ex.map(one,range(COUNT)):
        tot+=1; val+=v; bo+=b
        if bad: diff+=1; print(f'{SEED}.{no}: '+'; '.join(bad),flush=True)
print(f'seed {SEED}: {tot} files, {val} valid functions, {bo} files whose valid part one refuses, {diff} reported')
