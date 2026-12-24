#!/usr/bin/env python3
# orderfuzz.py OPT SECONDS SEED [-run]: units whose file-scope declarations and functions stand in random order. buster-wf-opt has to refuse what clang refuses, and only that.
# Valid programs also have to print the same.
import random,subprocess,sys,time,os,re,multiprocessing as mp,collections
S='/tmp/claude-0/s/895168080754/scratchpad'; opt,secs,seed=sys.argv[1],float(sys.argv[2]),int(sys.argv[3]); D=S+'/of'; os.makedirs(D,exist_ok=True)
DECL={ # groups of declarations: each group is a list of alternatives that may appear in any order and number
 'T':['typedef int T;','typedef int T;'],'V':['typedef struct S V;'],'A':['enum { A = 3 };'],'E':['enum E { E0, E1 = 5 };'],
 'S':['struct S;','struct S { int a; int b; };'],'R':['struct R { int k; struct S* link; };'],'Q':['struct Q { int k; struct P* link; };','struct P { int z; };'],
 'x':['extern int x;','int x;','int x = 4;'],'a':['extern int a[];','extern int a[4];','int a[4] = { 1, 2, 3, 4 };'],'p':['extern struct S* p;','struct S* p;'],
 'g':['int g();','int g(int);','int g(int n) { return n * 2; }'],'h':['static int h(int);','static int h(int n) { return n + 1; }'],'k':['int k(struct S*);','int k(struct S* s) { return s != 0; }'],
 'r':['extern struct R r;','struct R r = { 6, 0 };'],'q':['extern struct Q q;','struct Q q = { 8, 0 };'],'c':['extern const int c;','const int c = 9;'],
 'w':['static inline int w(int n) { return n + 10; }'],'fp':['extern int (*fp)(int);','int (*fp)(int);'],
}
USE=['A','sizeof(T)','(T)7','x','x++','a[1]','(int)sizeof a','(int)(sizeof(a) / sizeof(a[0]))','g(1)','h(2)','k(0)','(p ? p->a : 1)','(int)sizeof(struct S)','(p + 1 != p)','(int)sizeof(*p)','E1','(int)sizeof(enum E)','r.k','(r.link ? r.link->b : 2)','q.k','(q.link ? q.link->z : 3)','(int)sizeof(struct P)',
     'c','w(3)','(fp ? fp(1) : 5)','(int)sizeof(V)','(int)sizeof(__typeof__(x))','(g == 0)','(int)sizeof(r)','(&x == 0)','(int)sizeof(struct R)','(&a[2] - a)','(int)sizeof(h(1))']
STM=['struct S s = { 1, 2 }; n += s.a + s.b;','T t = 5; n += t;','struct S* s = p; n += s ? s->a : 1;','enum { A = 8 }; n += A;','int x = 2; n += x;','enum E e = E0; n += e;','V v = { 3, 4 }; n += v.b;','__typeof__(a[0]) y = 6; n += y;','struct S { char m[3]; }; n += sizeof(struct S);',
     'extern int x; n += x;','int g(int); n += g(5);','struct R l = r; n += l.k;','static int* sp = &x; n += *sp;','static int z = A + 1; n += z;','typedef char T; n += sizeof(T);','n += _Alignof(struct S);','n += __builtin_offsetof(struct S, b);','int A = 1; n += A;','goto A; A: n += 1;','extern struct S* p; n += p != 0;','struct P* o = q.link; n += o != 0;']
def unit(rnd):
    groups=rnd.sample(list(DECL),rnd.randrange(3,9)); items=[]
    for g in groups:
        for d in DECL[g]:
            if rnd.random()<.9: items.append(d)
    # mostly in a sensible order
    if rnd.random()<.6: pass
    else: rnd.shuffle(items)
    n=rnd.randrange(1,5); fns=[]
    uses=[u for u in USE if any(re.search(r'\b'+re.escape(re.sub(r'^fp$','fp',g))+r'\b',u) for g in groups)] or ['1']
    stms=[s for s in STM if any(re.search(r'\b'+g+r'\b',s) for g in groups)] or ['n += 1;']
    for i in range(n):
        kind=rnd.choice(['int','static int','static inline int','int','static inline int','inline __attribute__((always_inline)) static int'])
        cx=' double _Complex z = 1; n += (int)__real__ z;' if rnd.random()<.2 else ''
        body='int n = 0;'+cx+' '.join(' '+rnd.choice(stms) for _ in range(rnd.randrange(0,3)))+' return n + '+' + '.join(rnd.choice(uses) for _ in range(rnd.randrange(1,3)))+(f' + F{rnd.randrange(i)}()' if i and rnd.random()<.6 else '')+';'
        if rnd.random()<.15: body='{ '+body.replace('return','{ n += 0; } return')+' }'
        fns.append((i,f'{kind} F{i}(void) {{ {body} }}'))
    out=items[:]; pos=0
    for i,f in fns:
        pos=rnd.randrange(max(pos,int(len(out)*.6)) if rnd.random()<.5 else pos,len(out)+1); out.insert(pos,f); pos+=1
    text=' '.join(out)
    for g,d,w in (('x','int x;',r'\bint x( = 4)?;'),('a','int a[4];',r'\bint a\[4\] ='),('p','struct S* p;',r'(?<!extern )struct S\* p;'),('r','struct R r;',r'(?<!extern )struct R r ='),('q','struct Q q;',r'(?<!extern )struct Q q ='),('c','const int c = 9;',r'(?<!extern )const int c ='),('fp','int (*fp)(int);',r'(?<!extern )int \(\*fp\)\(int\);'),('g','int g(int n) { return n * 2; }',r'g\(int n\)'),('k','int k(struct S* s) { return s != 0; }',r'k\(struct S\* s\)'),('h','static int h(int n) { return n + 1; }',r'h\(int n\)')):
        if any(re.search(r'\b'+g+r'\b',x) for x in out) and not re.search(w,text.replace('extern struct S* p; n','').replace('extern int x; n','')): out.append(d)
    calls=' + '.join(f'F{i}()' for i in range(n)); out.append('int printf(const char*, ...);\nint main(void) { printf("%d\\n", '+calls+'); return 0; }')
    return '\n'.join(out)+'\n'
def run(c,**k): return subprocess.run(c,capture_output=True,text=True,timeout=20,**k)
def work(j):
    rnd=random.Random(seed*997+j); end=time.time()+secs; n=valid=ran=0; bad=[]; p=f'{D}/w{j}.c'
    while time.time()<end:
        t=unit(rnd); open(p,'w').write(t); n+=1
        a=run(['clang','-std=gnu17','-w','-O0','-c',p,'-o',p+'.a.o']); b=run([opt,'-O2','-w','-c',p,'-o',p+'.b.o'])
        ea=next((l for l in a.stderr.split('\n') if ' error: ' in l),''); eb=re.sub(r'^.*compile failed \([^)]*\): ','',b.stderr.split('\n')[0])
        if a.returncode and re.search(r'redefin|redeclar|conflicting|follows|previous|different kind',a.stderr): continue
        if a.returncode and b.returncode==0 and any(not re.search(r'F\d\(void\)|printf',t.split('\n')[int(x)-1]) for x in re.findall(r'\.c:(\d+):\d+: error',a.stderr)): continue
        if (a.returncode==0)!=(b.returncode==0) or b.returncode not in(0,1):
            q=f'{D}/{seed}-{j}-{n}.c'; open(q,'w').write(t); bad.append(('accepts' if b.returncode==0 else 'refuses' if b.returncode==1 else 'crashes',re.sub(r"'[^']*'",'..',ea.split(' error: ')[-1]) if b.returncode==0 else re.sub(r"'[^']*'",'..',eb),q)); continue
        if a.returncode==0:
            valid+=1
            la=run(['clang',p+'.a.o','-o',p+'.a']); lb=run(['clang',p+'.b.o','-o',p+'.b'])
            if la.returncode!=0 and lb.returncode!=0: continue
            if la.returncode!=lb.returncode: q=f'{D}/{seed}-{j}-{n}.c'; open(q,'w').write(t); bad.append(('links','other',q)); continue
            ra=run([p+'.a']); rb=run([p+'.b']); ran+=1
            if (ra.returncode,ra.stdout)!=(rb.returncode,rb.stdout): q=f'{D}/{seed}-{j}-{n}.c'; open(q,'w').write(t); bad.append(('runs',f'other output',q))
    return n,valid,ran,bad
if __name__=='__main__':
    with mp.Pool(4) as pool: res=pool.map(work,range(4))
    print(sum(r[0] for r in res),'units,',sum(r[1] for r in res),'valid,',sum(r[2] for r in res),'run,',sum(len(r[3]) for r in res),'differ')
    g=collections.defaultdict(list)
    for r in res:
        for k,m,q in r[3]: g[k,m].append(q)
    for (k,m),v in sorted(g.items(),key=lambda x:-len(x[1])): print(f'{len(v):5} opt {k}: {m[:120]} | {v[0]}')
