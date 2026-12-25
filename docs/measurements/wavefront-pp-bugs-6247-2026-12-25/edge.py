import subprocess,sys,itertools,random
cc=sys.argv[1]
def run(c,u):
    open('ed.c','w').write(u); p=subprocess.run([c,'-w','-c','ed.c','-o','ed.o'],capture_output=True)
    return 'R' if p.returncode else 'Y' if b'taken_yes' in open('ed.o','rb').read() else 'N'
def u(cond,defs=''): return defs+'#define N 1\n#define T(x) x\n#if T(%s)\nint taken_yes;\n#else\nint taken_no;\n#endif\n'%cond
r=random.Random(5); bad=n=0
def expr(k):
    # k tokens exactly, valid
    if k==1: return ['1']
    if k==2: return ['!','1']
    c=r.random()
    if c<.35 and k>=3: return ['(']+expr(k-2)+[')']
    if c<.45: return ['!']+expr(k-1)
    if c<.6 and k>=5:
        a=r.randint(1,k-4); b=r.randint(1,k-2-a-1); return expr1(a)+['?']+expr(b)+[':']+expr(k-2-a-b)
    a=r.randint(1,k-2); return expr1(a)+[r.choice(['+','&&','||','==','&','<'])]+expr1(k-1-a)
def expr1(k):
    return expr(k) if k<3 or r.random()<.5 else ['(']+expr(k-2)+[')']
T=[]
for k in (1,2,3,7,8,15,16,17,31,32,33,47,48,49,62,63,64,65,66,80):
    for _ in range(12):
        e=expr(k); assert len(e)==k; T.append(e)
        for _ in range(6):
            f=list(e); q=r.choice([0,k-1,15,16,31,32,47,48,63]+[r.randrange(k)]*4)%k; m=r.random()
            if m<.35: del f[q]
            elif m<.6: f.insert(q,r.choice(['(',')','1','?',':','+','!']))
            else: f[q]=r.choice(['(',')','1','?',':','+','!'])
            T.append(f)
for e in T:
    if not e: continue
    x=u(' '.join(e)); a=run('clang',x); b=run(cc,x); n+=1
    if a!=b and run('gcc',x)!=b: bad+=1; print(len(e),a,b,' '.join(e)[:150]) if bad<9 else None
    # the same tokens as a macro's body behind 0 && and 1 ||
    y='#define F(a) %s\n#if %s\nint taken_yes;\n#else\nint taken_no;\n#endif\n'
    if n%3==0:
        for l in ('0 && F(1)','1 || F(0)','(0 && F(1)) || 0','0 && F(1) && 1'):
            z=y%(' '.join(e).replace('1','a',1),l); a=run('clang',z); b=run(cc,z); n+=1
            if a!=b and run('gcc',z)!=b: bad+=1; print('body',len(e),a,b,l,' '.join(e)[:130]) if bad<9 else None
print('conditions',n,'bad',bad)
